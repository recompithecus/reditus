// Found coins (spike, Coins = Found): a dragon coin taken on an earlier visit stays in the
// level as the game's own coin (its two Map16 tiles: the game's collision, chime, count
// and 5-in-a-run 1-up all as usual) and only looks "found". The look is a recolour of the
// finished frame's own coin pixels, no transparency:
//   A  silver: each pixel the PPU drew from the coin's tiles takes the same colour index
//      of SMW's silver-coin palette (sprite palette 1, the P-switch silver coin's),
//   B  hollow: the coin's face colour becomes the backdrop colour; outline and emblem stay,
//      and every 64 frames the game's own glitter (minor extended sprite 2) spawns on it,
//   C  silver, and a grab of a found coin also plays the game's coin sound and shows
//      "FOUND" in the status font above it for a second.
// SMW_COLLECT_FOUND_STYLE=A|B|C picks the style while this is a spike (default A).
// A pixel is recoloured only where the frame shows exactly the colour the coin's tile
// gives it, so sprites, the status bar and anything else in front keep their pixels.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "smw_collect.h"
#include "motion_ppu.h"
#include "smw_collect_draw.h"
#include "config.h"
#include "funcs.h"
#include "smw_rtl.h"
#include "variables.h"
#include "common_rtl.h"
#include "snes/ppu.h"

enum { kTileCoinTop = 0x2d, kTileCoinBottom = 0x2e, kSilverPalette = 0x90, kToastFrames = 60 };

static char Style(void) {
  static char style;
  if (!style) {
    const char *e = getenv("SMW_COLLECT_FOUND_STYLE");
    style = e && (*e == 'B' || *e == 'b') ? 'B' : e && (*e == 'C' || *e == 'c') ? 'C' : 'A';
  }
  return style;
}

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

// The colour index the coin's face uses most (the hollow style empties it).
static int FaceIndex(Ppu *ppu, const uint16 *tw) {
  int count[16] = { 0 }, base = PPU_bgTileAdr(ppu, 0);
  for (int k = 0; k < 4; k++)
    for (int r = 0; r < 8; r++) {
      int tile = tw[k] & 0x3ff;
      uint16 w0 = ppu->vram[(base + tile * 16 + r) & 0x7fff], w1 = ppu->vram[(base + tile * 16 + r + 8) & 0x7fff];
      for (int b = 0; b < 8; b++)
        count[((w0 >> b) & 1) | ((w0 >> (8 + b)) & 1) << 1 | ((w1 >> b) & 1) << 2 | ((w1 >> (8 + b)) & 1) << 3]++;
    }
  // The face is the commonest colour that is not dark (the outline is the darkest).
  int pal = (tw[0] >> 10) & 7, best = -1;
  for (int i = 1; i < 16; i++) {
    uint16 c = ppu->cgram[pal * 16 + i];
    int luma = 2 * (c & 31) + 4 * ((c >> 5) & 31) + ((c >> 10) & 31);
    if (luma >= 60 && count[i] && (best < 0 || count[i] > count[best]))
      best = i;
  }
  return best < 0 ? 1 : best;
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

// One 8x8 BG1 tile of the coin at canvas (x, y): recolour the pixels the frame shows
// from it. Rows above the status bar's bottom stay as they are.
static void RecolorTile(Canvas *c, Ppu *ppu, int x, int y, uint16 tw, int face, int hud_bottom, int bg_x) {
  int base = PPU_bgTileAdr(ppu, 0), tile = tw & 0x3ff, pal = (tw >> 10) & 7;
  for (int r = 0; r < 8; r++) {
    int yy = y + r;
    if (yy < hud_bottom || yy < 0 || yy >= c->h)
      continue;
    int row = (tw & 0x8000) ? 7 - r : r;
    uint16 w0 = ppu->vram[(base + tile * 16 + row) & 0x7fff], w1 = ppu->vram[(base + tile * 16 + row + 8) & 0x7fff];
    uint32 *line = (uint32 *)(c->p + (ptrdiff_t)yy * c->pitch);
    // Hollow: the face shows what is behind the coin, taken from the frame just left of
    // the coin on this row (the sky or hill the coin stands in front of).
    uint32 behind = line[bg_x < 0 ? 0 : bg_x >= c->w ? c->w - 1 : bg_x] & 0xffffff;
    for (int i = 0; i < 8; i++) {
      int xx = x + i;
      if (xx < 0 || xx >= c->w)
        continue;
      int b = (tw & 0x4000) ? i : 7 - i;
      int ci = ((w0 >> b) & 1) | ((w0 >> (8 + b)) & 1) << 1 | ((w1 >> b) & 1) << 2 | ((w1 >> (8 + b)) & 1) << 3;
      if (getenv("SMW_COLLECT_PROBE_FOUND") && ci && snes_frame_counter % 120 == 0)
        fprintf(stderr, "found: f=%d px %06x want %06x ci %d pal %d\n", snes_frame_counter, line[xx] & 0xffffff,
                PpuRgb(ppu, ppu->cgram[pal * 16 + ci]), ci, pal);
      if (!ci || (line[xx] & 0xffffff) != PpuRgb(ppu, ppu->cgram[pal * 16 + ci]))
        continue;
      uint16 from = ppu->cgram[pal * 16 + ci];
      if (Style() == 'B') {
        if (ci == face)
          line[xx] = behind;
      } else {
        line[xx] = PpuRgb(ppu, Silver(ppu, from));
      }
    }
  }
}

static int g_hud_rows;  // set by SmwCollect_DrawFound's caller through the ghost clip
static struct { int x, y, frames; } g_toast;

void SmwCollect_DrawFound(Canvas *c, Ppu *ppu, int view_x, int view_y) {
  const SmwCollectRoom *r = &g_collect_room;
  if (!FoundOn() || !r->known)
    return;
  const uint16 *top = CoinTiles(kTileCoinTop), *bottom = CoinTiles(kTileCoinBottom);
  int face = FaceIndex(ppu, top);
  g_hud_rows = SmwCollect_HudBottom();
  for (int i = 0; i < r->count; i++) {
    if (r->state[i] != kRoomCoin_Remembered || g_ram[r->addr[i]] != kTileCoinTop)
      continue;
    // BG line L (1-based) shows layer row vScroll + L; canvas row 0 is line 1.
    int sx = view_x + r->x[i] - Collect_Layer1X(ppu), sy = view_y + r->y[i] - Collect_Layer1Y(ppu) - 1;
    if (sx < -16 || sy < -32 || sx >= c->w || sy >= c->h)
      continue;
    if (getenv("SMW_COLLECT_PROBE_FOUND") && snes_frame_counter % 120 == 0)
      fprintf(stderr, "found: f=%d coin %04X world %d,%d canvas %d,%d view %d,%d scroll %d,%d shift %d,%d ext %d cam %d,%d\n",
              snes_frame_counter, r->addr[i], r->x[i], r->y[i], sx, sy, view_x, view_y, ppu->hScroll[0], ppu->vScroll[0],
              ppu->layerShiftX[0], ppu->layerShiftY[0], ppu->extended, mirror_current_layer1_xpos, mirror_current_layer1_ypos);
    for (int half = 0; half < 2; half++) {
      const uint16 *m = half ? bottom : top;
      int y = sy + half * 16;
      int bg = sx > 0 ? sx - 1 : sx + 16;
      RecolorTile(c, ppu, sx, y, m[0], face, g_hud_rows, bg);
      RecolorTile(c, ppu, sx, y + 8, m[1], face, g_hud_rows, bg);
      RecolorTile(c, ppu, sx + 8, y, m[2], face, g_hud_rows, bg);
      RecolorTile(c, ppu, sx + 8, y + 8, m[3], face, g_hud_rows, bg);
    }
  }
  if (g_toast.frames > 0) {
    g_toast.frames--;
    int sx = view_x + g_toast.x - Collect_Layer1X(ppu) - 12, sy = view_y + g_toast.y - Collect_Layer1Y(ppu) - 1 - 12;
    static const uint8 kFound[5] = { 0x0f, 0x18, 0x1e, 0x17, 0x0d };  // F O U N D in the status font
    for (int k = 0; k < 5; k++)
      Collect_DrawGlyph(c, ppu, sx + k * 8, sy, kFound[k], g_collect_pal_text, kGlyph_Normal, 15);
    MotionPpu_MarkLayerBox(0, sx, sy, sx + 40, sy + 8);  // it stands in the level: moves with layer 1
  }
}

static bool g_sound_pending;

void SmwCollect_FoundTaken(int i) {
  if (!FoundOn() || Style() != 'C')
    return;
  g_toast.x = g_collect_room.x[i];
  g_toast.y = g_collect_room.y[i];
  g_toast.frames = kToastFrames;
  g_sound_pending = true;
}

static void Patch(uint8 *p, uint8 v) {
  *p = v;
  RtlRecordPatchByte(p, 1);
}

// Before a frame: the coin sound of a found coin's grab (C), the glitter on found coins (B).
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
  if (!FoundOn() || misc_game_mode != 0x14 || flag_sprites_locked)
    return;
  if (g_sound_pending) {
    g_sound_pending = false;
    Patch(&io_sound_ch3, 1);  // the game's coin sound
  }
  const SmwCollectRoom *r = &g_collect_room;
  if (Style() != 'B' || !r->known || snes_frame_counter % 64)
    return;
  for (int i = 0; i < r->count; i++) {
    if (r->state[i] != kRoomCoin_Remembered || g_ram[r->addr[i]] != kTileCoinTop)
      continue;
    int rel_x = r->x[i] - mirror_current_layer1_xpos, rel_y = r->y[i] - mirror_current_layer1_ypos;
    if (rel_x < -32 || rel_x > 288 || rel_y < -32 || rel_y > 240)
      continue;
    for (int k = 11; k >= 0; k--) {
      if (mextspr_spriteid[k])
        continue;
      int x = r->x[i] + 4 + (snes_frame_counter >> 6 & 1) * 6, y = r->y[i] + 6 + (snes_frame_counter >> 7 & 1) * 12;
      Patch(&mextspr_spriteid[k], 2);  // the glitter a coin leaves
      Patch(&mextspr_xpos_lo[k], (uint8)x);
      Patch(&mextspr_xpos_hi[k], (uint8)(x >> 8));
      Patch(&mextspr_ypos_lo[k], (uint8)y);
      Patch(&mextspr_ypos_hi[k], (uint8)(y >> 8));
      Patch(&mextspr_timer[k], 23);
      break;
    }
  }
}
