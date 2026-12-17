// Collectibles drawing: ghosts of remembered coins, the HUD coin row, the overworld
// banner coins and the perfect marks. Everything is drawn over the finished frame at the
// canvas's own pixels (the native scale k), from the game's own tiles in VRAM; nothing
// here changes game or PPU state. The checklist overlay is in smw_collect_list.c.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "smw_collect.h"
#include "smw_collect_draw.h"
#include "collect_layout.h"
#include "config.h"
#include "funcs.h"
#include "motion_ppu.h"
#include "smw_rtl.h"
#include "variables.h"
#include "snes/ppu.h"

// BG3 palettes of the status bar, taken from CGRAM in levels. The values here are RTDL's
// own (measured in Yoshi's Island 1) and stand in until the first level is seen.
uint16 g_collect_pal_coin[4] = { 0, 0x0000, 0x1e9b, 0x3b7f };  // palette 7: the coin icon
uint16 g_collect_pal_star[4] = { 0, 0x0000, 0x0cfb, 0x2feb };  // palette 2: the bonus star
uint16 g_collect_pal_text[4] = { 0, 0x0000, 0x7aab, 0x7fff };  // palette 6: white text

enum {
  kStatusCoinCol = 8,   // the status bar's dragon coin slots: tilemap row 2, columns 8-11
  kStatusCoinRow = 2,
  kTileCoinTop = 0x2d,
  kTileCoinBottom = 0x2e,
};

uint32 Collect_ToRgb(uint16 c, int bright) {
  int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
  r = (r * 255 / 31) * bright / 15;
  g = (g * 255 / 31) * bright / 15;
  b = (b * 255 / 31) * bright / 15;
  return (uint32)(r << 16 | g << 8 | b);
}

void Collect_Put(Canvas *c, int x, int y, uint32 rgb, int alpha) {
  if (x < 0 || y < 0 || x >= c->w || y >= c->h)
    return;
  uint32 *p = (uint32 *)(c->p + (ptrdiff_t)y * c->pitch + (ptrdiff_t)x * 4);
  // Drawn over the picture: with motion interpolation it stays still on in-between
  // pictures, whatever moved under it (a caller that moves it marks it again after).
  MotionPpu_MarkCanvasPixel(MotionPpu_OverlayFollowing(), x, y);
  if (alpha >= 256) {
    *p = rgb;
    return;
  }
  uint32 d = *p;
  uint32 r = (((rgb >> 16) & 255) * alpha + ((d >> 16) & 255) * (256 - alpha)) >> 8;
  uint32 g = (((rgb >> 8) & 255) * alpha + ((d >> 8) & 255) * (256 - alpha)) >> 8;
  uint32 b = ((rgb & 255) * alpha + (d & 255) * (256 - alpha)) >> 8;
  *p = r << 16 | g << 8 | b;
}

void Collect_DimRect(Canvas *c, int x0, int y0, int x1, int y1, int mul) {
  for (int y = y0 < 0 ? 0 : y0; y < y1 && y < c->h; y++) {
    uint32 *p = (uint32 *)(c->p + (ptrdiff_t)y * c->pitch);
    for (int x = x0 < 0 ? 0 : x0; x < x1 && x < c->w; x++) {
      uint32 d = p[x];
      p[x] = ((((d >> 16) & 255) * mul) >> 8) << 16 | ((((d >> 8) & 255) * mul) >> 8) << 8 | (((d & 255) * mul) >> 8);
    }
  }
}

void Collect_FillRect(Canvas *c, int x0, int y0, int x1, int y1, uint16 color, int alpha) {
  uint32 rgb = Collect_ToRgb(color, 15);
  for (int y = y0; y < y1; y++)
    for (int x = x0; x < x1; x++)
      Collect_Put(c, x, y, rgb, alpha);
}

// One 8x8 BG3 tile (2 bpp) of the game's font. kGlyph_Dim keeps the outline (colour 1)
// and fills the body grey: an empty slot with the glyph's own shape, opaque, so it also
// covers a glyph the game drew there.
void Collect_DrawGlyph(Canvas *c, Ppu *ppu, int x, int y, int tile, const uint16 pal[4], int style, int bright) {
  Collect_DrawGlyphAlpha(c, ppu, x, y, tile, pal, style, bright, 256);
}

void Collect_DrawGlyphAlpha(Canvas *c, Ppu *ppu, int x, int y, int tile, const uint16 pal[4], int style, int bright,
                            int alpha) {
  int base = PPU_bgTileAdr(ppu, 2);
  for (int r = 0; r < 8; r++) {
    uint16 w = ppu->vram[(base + tile * 8 + r) & 0x7fff];
    for (int i = 0; i < 8; i++) {
      int b = 7 - i;
      int ci = ((w >> b) & 1) | ((w >> (8 + b)) & 1) << 1;
      if (!ci)
        continue;
      uint16 col = pal[ci];
      if (style == kGlyph_Dim)
        col = ci == 1 ? pal[1] : ci == 2 ? 0x1084 : 0x2529;
      Collect_Put(c, x + i, y + r, Collect_ToRgb(col, bright), alpha);
    }
  }
}

// One 8x8 BG1 tile (4 bpp) from a tilemap word, blended at alpha/256.
// Canvas rows the status bar takes this frame (layer 1 is under it, so ghosts are too).
static int g_hud_bottom;
static long g_ghost_rows_clipped;

static int FullScroll(int reg, int camera) {
  int v = (camera & ~1023) | (reg & 1023);
  if (v - camera > 512)
    v -= 1024;
  else if (camera - v > 512)
    v += 1024;
  return v;
}

// Layer 1's scroll as this picture draws it: with motion interpolation the layer may be
// drawn a few whole pixels off its registers (the rest of its shift moves the pixels
// marked with MotionPpu_MarkLayerBox, or left as layer 1 drew them).
int Collect_Layer1X(Ppu *ppu) {
  int lx, ly;
  MotionPpu_LayerScrollShift(0, &lx, &ly);
  return FullScroll(ppu->hScroll[0] + lx, mirror_current_layer1_xpos);
}

int Collect_Layer1Y(Ppu *ppu) {
  int lx, ly;
  MotionPpu_LayerScrollShift(0, &lx, &ly);
  return FullScroll(ppu->vScroll[0] + ly, mirror_current_layer1_ypos);
}

int SmwCollect_HudBottom(void) {
  return g_hud_bottom;
}

void SmwCollect_SetHudBottom(int row) {
  static int noclip = -1;  // SMW_COLLECT_NO_HUD_CLIP=1: the old behaviour, for before/after shots
  if (noclip < 0)
    noclip = getenv("SMW_COLLECT_NO_HUD_CLIP") != NULL;
  g_hud_bottom = noclip ? 0 : row;
}

static void DrawBg1Tile(Canvas *c, Ppu *ppu, int x, int y, uint16 tw, int alpha, int bright) {
  int base = PPU_bgTileAdr(ppu, 0), tile = tw & 0x3ff, pal = (tw >> 10) & 7;
  for (int r = 0; r < 8; r++) {
    if (y + r < g_hud_bottom) {
      g_ghost_rows_clipped++;
      continue;
    }
    int row = (tw & 0x8000) ? 7 - r : r;
    uint16 w0 = ppu->vram[(base + tile * 16 + row) & 0x7fff];
    uint16 w1 = ppu->vram[(base + tile * 16 + row + 8) & 0x7fff];
    for (int i = 0; i < 8; i++) {
      int b = (tw & 0x4000) ? i : 7 - i;
      int ci = ((w0 >> b) & 1) | ((w0 >> (8 + b)) & 1) << 1 | ((w1 >> b) & 1) << 2 | ((w1 >> (8 + b)) & 1) << 3;
      if (ci)
        Collect_Put(c, x + i, y + r, Collect_ToRgb(ppu->cgram[pal * 16 + ci], bright), alpha);
    }
  }
}

static const uint16 *Map16Tiles(uint16 id) {
  if (g_lunar_magic)
    return Lm_GetMap16RomAddr(id);
  return GetMap16RomAddr(13, pointer_map16_tiles[id]);
}

// A remembered coin the room no longer holds: the coin's own Map16 tiles, translucent.
static void DrawGhosts(Canvas *c, Ppu *ppu, int view_x, int view_y) {
  const SmwCollectRoom *r = &g_collect_room;
  if (!r->known || g_config.collect_coins != kCollectCoins_Ghost)
    return;
  int bright = PPU_forcedBlank(ppu) ? 0 : PPU_brightness(ppu);
  // SMW_COLLECT_PROBE_GHOST=1 also draws a ghost over coins still in the room: aligned,
  // it only tints them (placement check).
  static int probe = -1;
  if (probe < 0)
    probe = getenv("SMW_COLLECT_PROBE_GHOST") != NULL;
  for (int i = 0; i < r->count; i++) {
    if (r->state[i] != kRoomCoin_Removed && !(probe && r->state[i] == kRoomCoin_Present))
      continue;
    // BG line L (1-based) shows layer row vScroll + L; canvas row 0 is line 1.
    int sx = view_x + r->x[i] - Collect_Layer1X(ppu);
    int sy = view_y + r->y[i] - Collect_Layer1Y(ppu) - 1;
    if (sx < -16 || sy < -32 || sx >= c->w || sy >= c->h)
      continue;
    for (int half = 0; half < 2; half++) {
      const uint16 *m = Map16Tiles(half ? kTileCoinBottom : kTileCoinTop);
      int y = sy + half * 16;
      DrawBg1Tile(c, ppu, sx, y, m[0], 110, bright);
      DrawBg1Tile(c, ppu, sx, y + 8, m[1], 110, bright);
      DrawBg1Tile(c, ppu, sx + 8, y, m[2], 110, bright);
      DrawBg1Tile(c, ppu, sx + 8, y + 8, m[3], 110, bright);
    }
    MotionPpu_MarkLayerBox(0, sx, sy, sx + 16, sy + 32);
  }
}

// The room the ghosts belong to is the one in RAM: the same level mode, screens, layout
// and height as when it loaded (a room change the loader hook missed draws nothing).
static bool RoomStillLoaded(void) {
  const SmwCollectRoom *r = &g_collect_room;
  return r->known && r->layout[0] == misc_level_mode_setting && r->layout[1] == misc_screens_in_lvl &&
         r->layout[2] == misc_level_layout_flags && r->layout[3] == (uint8)(lm_level_height >> 4);
}

// SMW_COLLECT_PROBE_GHOST_HUD=1 draws a test ghost at the canvas's top-left, over the
// status bar's rows, through the ghosts' own path: with the clip it shows only below the
// status bar. SMW_COLLECT_NO_HUD_CLIP=1 turns the clip off (the old behaviour). With
// SMW_COLLECT_LOG, the rows clipped are logged every 600 frames.
static void ProbeGhostClip(Canvas *c, Ppu *ppu, int view_x) {
  static int probe = -1;
  if (probe < 0)
    probe = getenv("SMW_COLLECT_PROBE_GHOST_HUD") != NULL;
  if (probe) {
    int bright = PPU_forcedBlank(ppu) ? 0 : PPU_brightness(ppu);
    for (int half = 0; half < 2; half++) {
      const uint16 *m = Map16Tiles(half ? kTileCoinBottom : kTileCoinTop);
      int x = view_x + 8, y = 4 + half * 16;
      DrawBg1Tile(c, ppu, x, y, m[0], 110, bright);
      DrawBg1Tile(c, ppu, x, y + 8, m[1], 110, bright);
      DrawBg1Tile(c, ppu, x + 8, y, m[2], 110, bright);
      DrawBg1Tile(c, ppu, x + 8, y + 8, m[3], 110, bright);
    }
  }
  if (getenv("SMW_COLLECT_LOG") && snes_frame_counter % 600 == 0)
    fprintf(stderr, "collect: f=%d hud bottom %d, ghost rows clipped so far %ld\n", snes_frame_counter, g_hud_bottom,
            g_ghost_rows_clipped);
}

// Coin pips for one level: lit coins for collected ones, dim coins for missing ones.
void Collect_DrawPips(Canvas *c, Ppu *ppu, int x, int y, const CollectMarks *m, int slots, int bright) {
  for (int i = 0; i < slots; i++) {
    bool have = m->coins_done || (m->coin_mask >> i & 1);
    Collect_DrawGlyph(c, ppu, x + i * kCollectGlyph, y, kCollectTileCoin, g_collect_pal_coin,
                      have ? kGlyph_Normal : kGlyph_Dim, bright);
  }
}

// The game's fonts have no slash; this one is drawn in the status digits' own style
// (white body, black outline, BG3 palette 6), the one glyph not taken from the game.
static const char *const kSlash[8] = {
  "      11", "     131", "    131 ", "   131  ", "  131   ", " 131    ", "131     ", "11      ",
};

static int DrawNumber(Canvas *c, Ppu *ppu, int x, int y, int v, int bright) {
  char s[8];
  int n = snprintf(s, sizeof(s), "%d", v);
  for (int i = 0; i < n; i++, x += kCollectGlyph)
    Collect_DrawGlyph(c, ppu, x, y, s[i] - '0', g_collect_pal_text, kGlyph_Normal, bright);  // status digits 0x00-0x09
  return x;
}

// The count a level shows: coins of its known total, or every coin remembered for it.
int Collect_CountHave(const CollectMarks *m) {
  return m->total_known ? m->coins_have : m->coins_any;
}

int Collect_CountWidth(const CollectMarks *m) {
  char s[24];
  int n = m->total_known ? snprintf(s, sizeof(s), "%d/%d", m->coins_have, m->coins_total)
                         : snprintf(s, sizeof(s), "%d", m->coins_any);
  return (1 + n) * kCollectGlyph;
}

// The compact count: the coin icon, then "have/total" in the status bar's digits, or
// only "have" when the level's total is not known for sure.
int Collect_DrawCount(Canvas *c, Ppu *ppu, int x, int y, const CollectMarks *m, int bright) {
  int x0 = x;
  Collect_DrawGlyph(c, ppu, x, y, kCollectTileCoin, g_collect_pal_coin, kGlyph_Normal, bright);
  x = DrawNumber(c, ppu, x + kCollectGlyph, y, Collect_CountHave(m), bright);
  if (!m->total_known)
    return x - x0;
  int total = m->coins_total;
  for (int r = 0; r < 8; r++)
    for (int i = 0; i < 8; i++)
      if (kSlash[r][i] != ' ')
        Collect_Put(c, x + i, y + r, Collect_ToRgb(g_collect_pal_text[kSlash[r][i] - '0'], bright), 256);
  x = DrawNumber(c, ppu, x + kCollectGlyph, y, total, bright);
  return x - x0;
}

static int LevelForHud(void) {
  if (g_collect_room.known)
    return g_collect_room.translevel;
  return ow_level_number_lo < kCollectTranslevels ? ow_level_number_lo : -1;
}

// The status bar's dragon coin slots (row 2, columns 8-11) show the compact count of
// this level's coins over all visits. The game's own coin icons there are left out of
// the render: BeforeDraw blanks their four tilemap words in VRAM for the PPU's lines of
// this frame and Draw puts them back, so VRAM after the frame is what the game wrote.
enum { kStatusCoinSlots = 4 };
static uint16 g_hud_saved[kStatusCoinSlots];
static bool g_hud_blanked;

static int HudLevel(Ppu *ppu) {
  if (!g_config.collect_hud || g_collect_live_file < 0 || (misc_nmito_use_flag & 0x80) ||
      misc_game_mode < 0x12 || misc_game_mode > 0x14 || SmwCollect_ChecklistOpen())
    return -1;
  int t = LevelForHud();
  return t >= 0 && (g_collect_info[t].coin_count || !g_collect_info[t].total_known) ? t : -1;
}

void SmwCollect_BeforeDraw(Ppu *ppu) {
  if (!SmwCollect_Active() || HudLevel(ppu) < 0)
    return;
  uint16 *w = &ppu->vram[(PPU_bgTilemapAdr(ppu, 2) + kStatusCoinRow * 32 + kStatusCoinCol) & 0x7fff];
  for (int i = 0; i < kStatusCoinSlots; i++) {
    g_hud_saved[i] = w[i];
    w[i] = (w[i] & ~0x3ff) | kCollectTileBlank;
  }
  g_hud_blanked = true;
}

static void RestoreHudTiles(Ppu *ppu) {
  if (!g_hud_blanked)
    return;
  uint16 *w = &ppu->vram[(PPU_bgTilemapAdr(ppu, 2) + kStatusCoinRow * 32 + kStatusCoinCol) & 0x7fff];
  for (int i = 0; i < kStatusCoinSlots; i++)
    w[i] = g_hud_saved[i];
  g_hud_blanked = false;
}

static void DrawHud(Canvas *c, Ppu *ppu, int view_x, int view_y) {
  int t = HudLevel(ppu);
  if (t < 0)
    return;
  CollectMarks m = SmwCollect_MarksFor(t);
  int nx = kStatusCoinCol * kCollectGlyph, ny = kStatusCoinRow * kCollectGlyph;
  int shift = ppu->hudGroupCount ? ppu->hudGroups[0].shift : 0;
  // With margins the status bar sits at the top of the canvas (screen shape moves it up).
  int x = view_x + nx + shift, y = ppu->extended ? ny : view_y + ny;
  int bright = PPU_forcedBlank(ppu) ? 0 : PPU_brightness(ppu);
  Collect_DrawCount(c, ppu, x, y, &m, bright);
}

// A small star on each overworld level tile with everything done.
static void DrawMapStars(Canvas *c, Ppu *ppu, int view_x, int view_y) {
  if (!g_config.collect_marks || misc_game_mode != 0x0e)
    return;
  int bright = PPU_forcedBlank(ppu) ? 0 : PPU_brightness(ppu);
  bool submap = ow_players_map[player_current_character] != 0;
  for (int i = submap ? 0x400 : 0; i < (submap ? 0x800 : 0x400); i++) {
    int t = ow_level_number_of_each_tiletbl[i];
    if (!t || t >= kCollectTranslevels || !SmwCollect_MarksFor(t).perfect)
      continue;
    int tx = (i & 0xf) | ((i >> 8) & 1) << 4, ty = ((i >> 4) & 0xf) | ((i >> 9) & 1) << 4;
    int sx = view_x + tx * 16 - ppu->hScroll[0] + 9, sy = view_y + ty * 16 - ppu->vScroll[0] - 1 - 3;
    if (sx < view_x || sx + 8 > view_x + 256 || sy < view_y + 40 || sy + 8 > view_y + 224)
      continue;  // only over the map itself, not the border
    Collect_DrawGlyph(c, ppu, sx, sy, kCollectTileStar, g_collect_pal_star, kGlyph_Normal, bright);
  }
}

static void CachePalettes(Ppu *ppu) {
  if (misc_game_mode != 0x14 || (misc_nmito_use_flag & 0x80))
    return;
  for (int i = 1; i < 4; i++) {
    g_collect_pal_coin[i] = ppu->cgram[7 * 4 + i];
    g_collect_pal_star[i] = ppu->cgram[2 * 4 + i];
    g_collect_pal_text[i] = ppu->cgram[6 * 4 + i];
  }
}

// SMW_COLLECT_PROBE_VRAM=N: every N frames write the PPU's VRAM, CGRAM, registers and
// RAM to probe-<frame>.bin (layout probe for the glyphs this file draws).
static void ProbeVram(Ppu *ppu) {
  static int every = -1;
  if (every < 0)
    every = getenv("SMW_COLLECT_PROBE_VRAM") ? atoi(getenv("SMW_COLLECT_PROBE_VRAM")) : 0;
  if (every <= 0 || snes_frame_counter % every)
    return;
  char name[64];
  snprintf(name, sizeof(name), "probe-%06d.bin", snes_frame_counter);
  FILE *f = fopen(name, "wb");
  if (!f)
    return;
  fwrite(ppu->vram, 2, 0x8000, f);
  fwrite(ppu->cgram, 2, 0x100, f);
  uint8 regs[16] = { ppu->bgmode, ppu->bgXsc[0], ppu->bgXsc[1], ppu->bgXsc[2], ppu->bgXsc[3],
                     (uint8)ppu->bgTileAdr, (uint8)(ppu->bgTileAdr >> 8), misc_game_mode, ow_level_number_lo };
  fwrite(regs, 1, 16, f);
  fwrite(ppu->hScroll, 2, 4, f);
  fwrite(ppu->vScroll, 2, 4, f);
  fwrite(g_ram, 1, 0x20000, f);
  fclose(f);
}

void SmwCollect_Draw(Ppu *ppu, uint8 *canvas, int pitch, int cw, int ch, int view_x, int view_y) {
  RestoreHudTiles(ppu);
  if (!SmwCollect_Active())
    return;
  ProbeVram(ppu);
  Canvas c = { canvas, pitch, cw, ch };
  if (SmwCollect_ChecklistOpen()) {
    SmwCollect_DrawChecklist(ppu, &c);
    return;
  }
  if (g_collect_live_file < 0)
    return;
  CachePalettes(ppu);
  uint8 mode = misc_game_mode;
  if (mode >= 0x12 && mode <= 0x14) {
    if (RoomStillLoaded()) {
      DrawGhosts(&c, ppu, view_x - ppu->layerShiftX[0], view_y - ppu->layerShiftY[0]);
      SmwCollect_DrawFound(&c, ppu, view_x - ppu->layerShiftX[0], view_y - ppu->layerShiftY[0]);
    }
    ProbeGhostClip(&c, ppu, view_x);
    DrawHud(&c, ppu, view_x, view_y);
  } else if (mode >= 0x0c && mode <= 0x0e) {
    DrawMapStars(&c, ppu, view_x, view_y);
    SmwCollect_DrawBanner(&c, ppu, view_x, view_y);
  }
}
