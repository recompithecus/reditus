// The overworld banner, centred and always whole. The game draws its banner (Mario's
// icon in a box of blank BG3 tiles, his lives, the level name) at fixed columns of the
// native view: it starts at column 3 and ends where the name ends, so it sits left of
// centre, and with the coin marks after it the line outgrows a 256 px picture.
// With Banner or Marks on, the finished frame's banner block is lifted out, its place
// is refilled with the border's own tile, and the block goes back centred on the picture
// (which is centred on the map) with the marks beside it, or on the row above the name
// when the line does not fit (Collect_PlanBanner). Only canvas pixels change.
#include <string.h>

#include "smw_collect.h"
#include "smw_collect_draw.h"
#include "collect_layout.h"
#include "config.h"
#include "smw_rtl.h"
#include "variables.h"
#include "snes/ppu.h"

enum {
  kBannerNameCol = 11,  // the name: BG3 row 4, columns 11-29
  kBannerFirstCol = 3,  // the icon box: rows 1-4, columns 3-6
  kBannerTopRow = 1,
  kBorderTile = 0xfe,   // the border's plain tile (BG3 palette 6)
  kBorderPal = 6,
  kMaxBlockW = 256,
};

int g_collect_banner_level = -1;

// The overworld level whose name the banner shows, by its tiles in BG3, or -1.
static int BannerLevel(Ppu *ppu, int *name_end_col) {
  int tm = PPU_bgTilemapAdr(ppu, 2) + kCollectBannerRow * 32 + kBannerNameCol;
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

// One BG3 tile, opaque: colour 0 is the backdrop, as the PPU shows it there.
static void DrawTileOpaque(Canvas *c, Ppu *ppu, int x, int y, int tile, int pal, int bright) {
  int base = PPU_bgTileAdr(ppu, 2);
  for (int r = 0; r < 8; r++) {
    uint16 w = ppu->vram[(base + tile * 8 + r) & 0x7fff];
    for (int i = 0; i < 8; i++) {
      int b = 7 - i, ci = ((w >> b) & 1) | ((w >> (8 + b)) & 1) << 1;
      Collect_Put(c, x + i, y + r, Collect_ToRgb(ppu->cgram[ci ? pal * 4 + ci : 0], bright), 256);
    }
  }
}

// The banner's own tiles (the icon box and row 4's text) become the border tile; the
// border's stars around them stay.
static void EraseBanner(Canvas *c, Ppu *ppu, int vx, int vy, int end_col, int bright) {
  int tm = PPU_bgTilemapAdr(ppu, 2);
  for (int row = kBannerTopRow; row <= kCollectBannerRow; row++) {
    for (int col = kBannerFirstCol; col < (row == kCollectBannerRow ? end_col : kBannerFirstCol + 4); col++) {
      uint16 w = ppu->vram[(tm + row * 32 + col) & 0x7fff];
      bool border = (w & 0x3ff) == kBorderTile || ((w & 0x3ff) >= 0x95 && (w & 0x3ff) <= 0x97);
      if (!border || col < kBannerFirstCol + 4)
        DrawTileOpaque(c, ppu, vx + col * 8, vy + row * 8 - ppu->vScroll[2] - 1, kBorderTile, kBorderPal, bright);
    }
  }
}

void SmwCollect_DrawBanner(Canvas *c, Ppu *ppu, int view_x, int view_y) {
  int end_col, t = BannerLevel(ppu, &end_col);
  g_collect_banner_level = t;
  if ((!g_config.collect_banner && !g_config.collect_marks) || t < 0)
    return;
  CollectMarks m = SmwCollect_MarksFor(t);
  // The marks: "[coin]have/total" (coins over all visits), then the perfect star.
  const CollectLevelInfo *info = &g_collect_info[t];
  int count_w = g_config.collect_banner && (info->coin_count || !info->total_known) ? Collect_CountWidth(&m) : 0;
  bool star = g_config.collect_marks && m.perfect;
  int marks_w = count_w + (star ? (count_w ? 2 : 1) * kCollectGlyph : 0);
  int bright = PPU_forcedBlank(ppu) ? 0 : PPU_brightness(ppu);

  // Lift the block (rows 1-4, from the icon box to the name's end) out of the frame.
  static uint32 block[4 * 8][kMaxBlockW];
  int bx0 = kBannerFirstCol * 8, bw = end_col * 8 - bx0, bh = (kCollectBannerRow + 1 - kBannerTopRow) * 8;
  // BG line L (1-based) shows layer row vScroll + L; canvas row 0 is line 1.
  int sy = view_y + kBannerTopRow * 8 - ppu->vScroll[2] - 1;
  if (bw <= 0 || bw > kMaxBlockW || sy < 0 || sy + bh > c->h || view_x + bx0 < 0 || view_x + bx0 + bw > c->w)
    return;
  for (int y = 0; y < bh; y++)
    memcpy(block[y], c->p + (ptrdiff_t)(sy + y) * c->pitch + (ptrdiff_t)(view_x + bx0) * 4, (size_t)bw * 4);
  EraseBanner(c, ppu, view_x, view_y, end_col, bright);

  BannerPlan bp = Collect_PlanBanner(c->w, bw, marks_w);
  int dx = bp.block_x < 0 ? 0 : bp.block_x;
  // Above the text row the block is only the icon box; the border's stars there stay put.
  for (int y = 0; y < bh; y++) {
    int w = y < bh - 8 ? 32 : bw;
    memcpy(c->p + (ptrdiff_t)(sy + y) * c->pitch + (ptrdiff_t)dx * 4, block[y], (size_t)w * 4);
  }
  if (!marks_w)
    return;
  int my = view_y + bp.marks_row * kCollectGlyph - ppu->vScroll[2] - 1;
  if (count_w)
    Collect_DrawCount(c, ppu, bp.marks_x, my, &m, bright);
  if (star)
    Collect_DrawGlyph(c, ppu, bp.marks_x + marks_w - kCollectGlyph, my, kCollectTileStar, g_collect_pal_star,
                      kGlyph_Normal, bright);
}
