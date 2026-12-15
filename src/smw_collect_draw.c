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
  kBannerNameCol = 11,  // the overworld banner's name: BG3 row 4, columns 11-29
  kBannerRow = 4,
  kTileCoinTop = 0x2d,
  kTileCoinBottom = 0x2e,
};

static uint32 ToRgb(uint16 c, int bright) {
  int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
  r = (r * 255 / 31) * bright / 15;
  g = (g * 255 / 31) * bright / 15;
  b = (b * 255 / 31) * bright / 15;
  return (uint32)(r << 16 | g << 8 | b);
}

static void Put(Canvas *c, int x, int y, uint32 rgb, int alpha) {
  if (x < 0 || y < 0 || x >= c->w || y >= c->h)
    return;
  uint32 *p = (uint32 *)(c->p + (ptrdiff_t)y * c->pitch + (ptrdiff_t)x * 4);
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
  uint32 rgb = ToRgb(color, 15);
  for (int y = y0; y < y1; y++)
    for (int x = x0; x < x1; x++)
      Put(c, x, y, rgb, alpha);
}

// One 8x8 BG3 tile (2 bpp) of the game's font. kGlyph_Dim keeps the outline (colour 1)
// and fills the body grey: an empty slot with the glyph's own shape, opaque, so it also
// covers a glyph the game drew there.
void Collect_DrawGlyph(Canvas *c, Ppu *ppu, int x, int y, int tile, const uint16 pal[4], int style, int bright) {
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
      Put(c, x + i, y + r, ToRgb(col, bright), 256);
    }
  }
}

// One 8x8 BG1 tile (4 bpp) from a tilemap word, blended at alpha/256.
static void DrawBg1Tile(Canvas *c, Ppu *ppu, int x, int y, uint16 tw, int alpha, int bright) {
  int base = PPU_bgTileAdr(ppu, 0), tile = tw & 0x3ff, pal = (tw >> 10) & 7;
  for (int r = 0; r < 8; r++) {
    int row = (tw & 0x8000) ? 7 - r : r;
    uint16 w0 = ppu->vram[(base + tile * 16 + row) & 0x7fff];
    uint16 w1 = ppu->vram[(base + tile * 16 + row + 8) & 0x7fff];
    for (int i = 0; i < 8; i++) {
      int b = (tw & 0x4000) ? i : 7 - i;
      int ci = ((w0 >> b) & 1) | ((w0 >> (8 + b)) & 1) << 1 | ((w1 >> b) & 1) << 2 | ((w1 >> (8 + b)) & 1) << 3;
      if (ci)
        Put(c, x + i, y + r, ToRgb(ppu->cgram[pal * 16 + ci], bright), alpha);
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
    int sx = view_x + r->x[i] - ppu->hScroll[0];
    int sy = view_y + r->y[i] - ppu->vScroll[0] - 1;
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
  }
}

// Coin pips for one level: lit coins for collected ones, dim coins for missing ones.
void Collect_DrawPips(Canvas *c, Ppu *ppu, int x, int y, const CollectMarks *m, int slots, int bright) {
  for (int i = 0; i < slots; i++) {
    bool have = m->coins_done || (m->coin_mask >> i & 1);
    Collect_DrawGlyph(c, ppu, x + i * kCollectGlyph, y, kCollectTileCoin, g_collect_pal_coin,
                      have ? kGlyph_Normal : kGlyph_Dim, bright);
  }
}

static int LevelForHud(void) {
  if (g_collect_room.known)
    return g_collect_room.translevel;
  return ow_level_number_lo < kCollectTranslevels ? ow_level_number_lo : -1;
}

// The status bar's dragon coin slots show this level's coins by identity.
static void DrawHud(Canvas *c, Ppu *ppu, int view_x, int view_y) {
  if (!g_config.collect_hud || (misc_nmito_use_flag & 0x80))
    return;
  int t = LevelForHud();
  if (t < 0 || !g_collect_info[t].coin_count)
    return;
  CollectMarks m = SmwCollect_MarksFor(t);
  int slots = m.coins_total < kCollectPips ? m.coins_total : kCollectPips;
  int nx = kStatusCoinCol * kCollectGlyph, ny = kStatusCoinRow * kCollectGlyph;
  int shift = ppu->hudGroupCount ? ppu->hudGroups[0].shift : 0;
  // With margins the status bar sits at the top of the canvas (screen shape moves it up).
  int x = view_x + nx + shift, y = ppu->extended ? ny : view_y + ny;
  int bright = PPU_forcedBlank(ppu) ? 0 : PPU_brightness(ppu);
  Collect_DrawPips(c, ppu, x, y, &m, slots, bright);
}

// The overworld level whose name the banner shows, by its tiles in BG3, or -1.
static int BannerLevel(Ppu *ppu, int *name_end_col) {
  int tm = PPU_bgTilemapAdr(ppu, 2) + kBannerRow * 32 + kBannerNameCol;
  uint8 shown[kCollectNameTiles];
  for (int i = 0; i < kCollectNameTiles; i++) {
    uint16 w = ppu->vram[(tm + i) & 0x7fff];
    if ((w & 0x300) != 0x100)
      return -1;
    shown[i] = (uint8)w;
  }
  static int last = -1;
  uint8 name[kCollectNameTiles];
  if (!(last >= 0 && SmwCollect_LevelName(last, name) && !memcmp(name, shown, sizeof(name)))) {
    last = -1;
    for (int t = 0; t < kCollectTranslevels && last < 0; t++)
      if (g_collect_on_map[t] && SmwCollect_LevelName(t, name) && !memcmp(name, shown, sizeof(name)))
        last = t;
  }
  int end = kCollectNameTiles;
  while (end > 0 && shown[end - 1] == kCollectTileNameSpace)
    end--;
  *name_end_col = kBannerNameCol + end;
  return last;
}

int g_collect_banner_level = -1;

static void DrawBanner(Canvas *c, Ppu *ppu, int view_x, int view_y) {
  int end_col, t = BannerLevel(ppu, &end_col);
  g_collect_banner_level = t;
  if (!g_config.collect_banner && !g_config.collect_marks)
    return;
  if (t < 0)
    return;
  CollectMarks m = SmwCollect_MarksFor(t);
  int slots = g_config.collect_banner ? (m.coins_total < kCollectPips ? m.coins_total : kCollectPips) : 0;
  bool star = g_config.collect_marks && m.perfect;
  int tiles = slots + (star ? (slots ? 2 : 1) : 0);
  if (!tiles)
    return;
  // Columns of the native view up to the picture's right edge.
  int right_limit = (c->w - view_x) / kCollectGlyph;
  BannerPlace bp = Collect_PlaceBanner(end_col, kBannerRow, tiles, right_limit);
  int x = view_x + bp.col * kCollectGlyph, y = view_y + bp.row * kCollectGlyph - ppu->vScroll[2];
  int bright = PPU_forcedBlank(ppu) ? 0 : PPU_brightness(ppu);
  Collect_DrawPips(c, ppu, x, y, &m, slots, bright);
  if (star)
    Collect_DrawGlyph(c, ppu, x + (tiles - 1) * kCollectGlyph, y, kCollectTileStar, g_collect_pal_star, kGlyph_Normal,
                      bright);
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
    DrawGhosts(&c, ppu, view_x, view_y);
    DrawHud(&c, ppu, view_x, view_y);
  } else if (mode >= 0x0c && mode <= 0x0e) {
    DrawMapStars(&c, ppu, view_x, view_y);
    DrawBanner(&c, ppu, view_x, view_y);
  }
}
