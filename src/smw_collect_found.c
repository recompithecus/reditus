// Found coins (Coins = Found): a dragon coin taken on an earlier visit stays in the level
// as the game's own coin (its two Map16 tiles: the game's collision, chime, count and
// 5-in-a-run 1-up all as usual) and only looks "found": silver. The look is a recolour of
// the finished frame's own coin pixels, no transparency: each pixel the PPU drew from the
// coin's tiles takes the grey of SMW's silver-coin palette (sprite palette 1, the P-switch
// silver coin's) nearest in brightness.
// A pixel is recoloured only where the frame shows exactly the colour the coin's tile
// gives it, so sprites, the status bar and anything else in front keep their pixels.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "smw_collect.h"
#include "smw_collect_draw.h"
#include "config.h"
#include "funcs.h"
#include "smw_rtl.h"
#include "variables.h"
#include "common_rtl.h"
#include "snes/ppu.h"

enum { kTileCoinTop = 0x2d, kTileCoinBottom = 0x2e, kSilverPalette = 0x90 };

static bool FoundOn(void) {
  return g_config.collect_coins == kCollectCoins_Found;
}

static const uint16 *CoinTiles(uint16 id) {
  if (g_lunar_magic)
    return Lm_GetMap16RomAddr(id);
  return GetMap16RomAddr(13, pointer_map16_tiles[id]);
}

static uint32 PpuRgb(Ppu *ppu, uint16 c) {
  const uint8 *bm = ppu->brightnessMult;
  return (uint32)bm[c & 31] << 16 | (uint32)bm[(c >> 5) & 31] << 8 | bm[(c >> 10) & 31];
}

static int Luma(uint16 c) {
  return 2 * (c & 31) + 4 * ((c >> 5) & 31) + ((c >> 10) & 31);
}

// The silver of a coin colour: the grey of SMW's silver-coin palette (sprite palette 1,
// CGRAM 0x90-0x9F: the P-switch silver coin's) nearest in brightness. Only that
// palette's greys count (its other colours belong to other sprites).
static uint16 Silver(Ppu *ppu, uint16 from) {
  int best = -1, best_d = 1 << 30, l = Luma(from);
  for (int i = 1; i < 16; i++) {
    uint16 c = ppu->cgram[kSilverPalette + i];
    int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
    if (abs(r - g) > 3 || abs(g - b) > 3)
      continue;  // not a grey
    int d = abs(Luma(c) - l);
    if (d < best_d)
      best_d = d, best = i;
  }
  return best < 0 ? from : ppu->cgram[kSilverPalette + best];
}

// SMW_MOTION_PROBE_DRAWN: the coin pixels in view and how many were recoloured, per picture.
static int g_found_seen, g_found_recoloured;

// One 8x8 BG1 tile of the coin at canvas (x, y): recolour the pixels the frame shows
// from it. Rows above the status bar's bottom stay as they are.
static void RecolorTile(Canvas *c, Ppu *ppu, int x, int y, uint16 tw, int hud_bottom) {
  int base = PPU_bgTileAdr(ppu, 0), tile = tw & 0x3ff, pal = (tw >> 10) & 7;
  for (int r = 0; r < 8; r++) {
    int yy = y + r;
    if (yy < hud_bottom || yy < 0 || yy >= c->h)
      continue;
    int row = (tw & 0x8000) ? 7 - r : r;
    uint16 w0 = ppu->vram[(base + tile * 16 + row) & 0x7fff], w1 = ppu->vram[(base + tile * 16 + row + 8) & 0x7fff];
    uint32 *line = (uint32 *)(c->p + (ptrdiff_t)yy * c->pitch);
    for (int i = 0; i < 8; i++) {
      int xx = x + i;
      if (xx < 0 || xx >= c->w)
        continue;
      int b = (tw & 0x4000) ? i : 7 - i;
      int ci = ((w0 >> b) & 1) | ((w0 >> (8 + b)) & 1) << 1 | ((w1 >> b) & 1) << 2 | ((w1 >> (8 + b)) & 1) << 3;
      g_found_seen += ci != 0;
      if (!ci || (line[xx] & 0xffffff) != PpuRgb(ppu, ppu->cgram[pal * 16 + ci]))
        continue;
      line[xx] = PpuRgb(ppu, Silver(ppu, ppu->cgram[pal * 16 + ci]));
      g_found_recoloured++;
    }
  }
}

void SmwCollect_DrawFound(Canvas *c, Ppu *ppu, int view_x, int view_y) {
  const SmwCollectRoom *r = &g_collect_room;
  if (!FoundOn() || !r->known)
    return;
  const uint16 *top = CoinTiles(kTileCoinTop), *bottom = CoinTiles(kTileCoinBottom);
  int hud_rows = SmwCollect_HudBottom();
  g_found_seen = g_found_recoloured = 0;
  for (int i = 0; i < r->count; i++) {
    if (r->state[i] != kRoomCoin_Remembered || g_ram[r->addr[i]] != kTileCoinTop)
      continue;
    // BG line L (1-based) shows layer row vScroll + L; canvas row 0 is line 1.
    int sx = view_x + r->x[i] - Collect_Layer1X(ppu), sy = view_y + r->y[i] - Collect_Layer1Y(ppu) - 1;
    if (sx < -16 || sy < -32 || sx >= c->w || sy >= c->h)
      continue;
    for (int half = 0; half < 2; half++) {
      const uint16 *m = half ? bottom : top;
      int y = sy + half * 16;
      RecolorTile(c, ppu, sx, y, m[0], hud_rows);
      RecolorTile(c, ppu, sx, y + 8, m[1], hud_rows);
      RecolorTile(c, ppu, sx + 8, y, m[2], hud_rows);
      RecolorTile(c, ppu, sx + 8, y + 8, m[3], hud_rows);
    }
  }
  static int probe = -1;
  if (probe < 0)
    probe = getenv("SMW_MOTION_PROBE_DRAWN") != NULL;
  if (probe && g_found_seen)
    fprintf(stderr, "found-probe f=%d seen=%d recoloured=%d layer1=%d\n", snes_frame_counter, g_found_seen, g_found_recoloured,
            Collect_Layer1X(ppu));
}

static void Patch(uint8 *p, uint8 v) {
  *p = v;
  RtlRecordPatchByte(p, 1);
}

// Before a frame. Found itself needs nothing here (respawns go through the room scan).
void SmwCollect_FoundBeforeFrame(void) {
  // Test aid, off unless set: SMW_TEST_ALL_COINS_FLAG=LL (hex level) sets the game's
  // all-coins flag ($1F2F) for that level on the overworld, as five coins in a run do.
  const char *e = getenv("SMW_TEST_ALL_COINS_FLAG");
  if (e && misc_game_mode == 0x0e) {
    int t = (int)strtol(e, NULL, 16) & 0x7f;
    uint8 *p = &flag_collected5_yoshi_coins[t >> 3], v = *p | (uint8)(0x80 >> (t & 7));
    if (*p != v)
      Patch(p, v);
  }
}
