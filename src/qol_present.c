// Enhancement picture options: the CRT look (qol_crt.c) and the native frame toggle.
//
// When either needs it, a refresh draws into an offscreen texture of the window's size
// (Before), which After then puts on the window: the whole of it, or only the native view
// (the 256x224 game view at the picture's integer scale k, taken from where the screen
// shape placed it in the picture, so near a level's edge it is the view the game shows,
// not the picture's middle), centred in the window. The CRT scanlines and grille go on the
// texture first, and Crt draws the result as a curved screen. Nothing here touches the
// game or the picture's size or scale.
#include "qol_present.h"
#include "motion_ppu.h"
#include "qol.h"

enum { kNativeWidth = 256, kNativeHeight = 224 };

static SDL_Texture *g_target;
static int g_target_w, g_target_h;
static bool g_redirected;
static int g_view_x, g_view_y;
static bool g_native;

void QolPresent_SetNativeView(int view_x, int view_y) {
  g_view_x = view_x;
  g_view_y = view_y;
}

void QolPresent_ToggleNative(void) {
  if (g_qol.native_toggle)
    g_native = !g_native;
}

bool QolPresent_NativeShown(void) {
  return g_native && g_qol.native_toggle;
}

static bool EnsureTarget(SDL_Renderer *r, int w, int h) {
  if (g_target && w == g_target_w && h == g_target_h)
    return true;
  if (g_target)
    SDL_DestroyTexture(g_target);
  g_target = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, w, h);
  g_target_w = w, g_target_h = h;
  return g_target != NULL;
}

void QolPresent_Before(SDL_Renderer *r, const MotionPicture *pic) {
  g_redirected = false;
  if (!(g_qol.crt == kQolCrt_Crt || QolPresent_NativeShown()) || !SDL_RenderTargetSupported(r))
    return;
  int w, h;
  if (SDL_GetRendererOutputSize(r, &w, &h) != 0 || w <= 0 || h <= 0 || !EnsureTarget(r, w, h))
    return;
  g_redirected = SDL_SetRenderTarget(r, g_target) == 0;
}

// The native view in window pixels (inside the picture), and where it goes: centred.
static void NativeRects(const MotionPicture *pic, int win_w, int win_h, SDL_Rect *src, SDL_Rect *dst) {
  int k = pic->scale;
  // On a blended refresh the view sits where layer 1's blend puts it (motion_ppu.h).
  int shift = (int)(MotionPpu_NativeViewShift() * k + (MotionPpu_NativeViewShift() < 0 ? -0.5 : 0.5));
  *src = (SDL_Rect){ pic->dst.x + g_view_x * k + shift, pic->dst.y + g_view_y * k, kNativeWidth * k, kNativeHeight * k };
  SDL_Rect pic_rect = pic->dst;
  SDL_IntersectRect(src, &pic_rect, src);
  *dst = (SDL_Rect){ (win_w - src->w) / 2, (win_h - src->h) / 2, src->w, src->h };
}

void QolPresent_After(SDL_Renderer *r, const MotionPicture *pic) {
  QolCrt_DrawScanlines(r, pic);
  if (!g_redirected)
    return;
  if (g_qol.crt == kQolCrt_Crt)
    QolCrt_DrawMask(r, g_target_w);
  SDL_SetRenderTarget(r, NULL);
  g_redirected = false;
  SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
  SDL_RenderClear(r);
  SDL_Rect src = { 0, 0, g_target_w, g_target_h }, dst = src;
  if (QolPresent_NativeShown())
    NativeRects(pic, g_target_w, g_target_h, &src, &dst);
  if (g_qol.crt == kQolCrt_Crt)
    QolCrt_DrawCurved(r, g_target, g_target_w, g_target_h, src, dst);
  else
    SDL_RenderCopy(r, g_target, &src, &dst);
}
