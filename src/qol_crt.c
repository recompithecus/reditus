// CRT look (Crt = Off | Scanlines | Crt): presentation only, on the SDL renderer the game
// presents through (plain and motion-interpolated paths, through the present hooks; the
// offscreen texture and the order are qol_present.c's).
//
// Scanlines: a dark band at the bottom of every game pixel row, on the picture at its
// integer scale k (band height about k / 3 window pixels). Crt: the frame is drawn into an
// offscreen texture of the window's size, the scanlines and an aperture grille (vertical
// red, green and blue stripes, one window pixel each, multiplied in) go on it, and it is
// drawn to the window as a grid of triangles bent into a curved screen, darker toward the
// corners. The canvas solver and the integer scale do not change; nothing here touches the
// game. Without render-target support Crt falls back to Scanlines.
#include <stdlib.h>
#include <SDL.h>

#include "qol_present.h"
#include "qol.h"

enum {
  kGridX = 32, kGridY = 24,
  kScanlineAlpha = 110,
};

static SDL_Texture *g_mask;
static int g_mask_w;
static SDL_Rect *g_rects;
static int g_rects_cap;

// One row of the aperture grille, stretched over the whole height (nearest filtering).
static bool EnsureMask(SDL_Renderer *r, int w) {
  if (g_mask && w == g_mask_w)
    return true;
  if (g_mask)
    SDL_DestroyTexture(g_mask);
  g_mask = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, w, 1);
  g_mask_w = w;
  if (!g_mask)
    return false;
  uint32_t *row = malloc((size_t)w * 4);
  if (!row)
    return false;
  static const uint32_t kStripe[3] = { 0xffffc8c8, 0xffc8ffc8, 0xffc8c8ff };
  for (int x = 0; x < w; x++)
    row[x] = kStripe[x % 3];
  SDL_UpdateTexture(g_mask, NULL, row, w * 4);
  free(row);
  SDL_SetTextureBlendMode(g_mask, SDL_BLENDMODE_MOD);
  SDL_SetTextureScaleMode(g_mask, SDL_ScaleModeNearest);
  return true;
}

void QolCrt_DrawScanlines(SDL_Renderer *r, const MotionPicture *pic) {
  if (g_qol.crt == kQolCrt_Off)
    return;
  int k = pic->scale, band = k >= 3 ? (k + 1) / 3 : 1;
  if (k < 2)
    return;  // at scale 1 a band would hide whole rows
  if (pic->height > g_rects_cap) {
    free(g_rects);
    g_rects_cap = pic->height;
    g_rects = malloc(sizeof(SDL_Rect) * (size_t)g_rects_cap);
    if (!g_rects) {
      g_rects_cap = 0;
      return;
    }
  }
  for (int y = 0; y < pic->height; y++)
    g_rects[y] = (SDL_Rect){ pic->dst.x, pic->dst.y + y * k + k - band, pic->dst.w, band };
  SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
  SDL_SetRenderDrawColor(r, 0, 0, 0, kScanlineAlpha);
  SDL_RenderFillRects(r, g_rects, pic->height);
  SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
}

void QolCrt_DrawMask(SDL_Renderer *r, int w) {
  if (EnsureMask(r, w))
    SDL_RenderCopy(r, g_mask, NULL, NULL);
}

// src (a rect of the texture tex, tex_w x tex_h) drawn into dst as a curved screen: each
// vertex of a grid moves toward the centre by a little more the farther it is along the
// other axis, and darkens toward the corners.
void QolCrt_DrawCurved(SDL_Renderer *r, SDL_Texture *tex, int tex_w, int tex_h, SDL_Rect src, SDL_Rect dst) {
  static SDL_Vertex v[(kGridX + 1) * (kGridY + 1)];
  static int idx[kGridX * kGridY * 6];
  for (int j = 0; j <= kGridY; j++) {
    for (int i = 0; i <= kGridX; i++) {
      float u = (float)i / kGridX, t = (float)j / kGridY;
      float x = 2 * u - 1, y = 2 * t - 1;
      float dx = x * (1 - 0.04f * y * y), dy = y * (1 - 0.06f * x * x);
      float shade = 1 - 0.28f * (x * x * x * x + y * y * y * y) / 2;
      Uint8 c = (Uint8)(255 * shade);
      SDL_FPoint pos = { dst.x + (dx + 1) * 0.5f * dst.w, dst.y + (dy + 1) * 0.5f * dst.h };
      SDL_FPoint tc = { (src.x + u * src.w) / tex_w, (src.y + t * src.h) / tex_h };
      v[j * (kGridX + 1) + i] = (SDL_Vertex){ pos, { c, c, c, 255 }, tc };
    }
  }
  int n = 0;
  for (int j = 0; j < kGridY; j++) {
    for (int i = 0; i < kGridX; i++) {
      int a = j * (kGridX + 1) + i, b = a + 1, c = a + kGridX + 1, d = c + 1;
      idx[n++] = a, idx[n++] = b, idx[n++] = c;
      idx[n++] = b, idx[n++] = d, idx[n++] = c;
    }
  }
  SDL_RenderGeometry(r, tex, v, (kGridX + 1) * (kGridY + 1), idx, n);
}
