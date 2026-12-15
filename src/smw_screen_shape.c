// "More world, same pixels" for SMW levels.
//
// The game draws its native 256x224 view from VRAM, unchanged. Margin tiles around it
// come from the level's Map16 layout in RAM, not from VRAM, because VRAM only holds the
// columns and rows the game streamed in around the camera. Past the level's bounds the
// margin is black on every layer.
#include "smw_screen_shape.h"

#include <limits.h>

#include "consts.h"
#include "funcs.h"
#include "smw_rtl.h"
#include "variables.h"
#include "assets/smw_assets.h"
#include "snes/ppu.h"

int g_screen_extra_x, g_screen_extra_y;

enum {
  kLayer2_Vram,        // no Map16 source: margins read VRAM
  kLayer2_Background,  // layer 2 is a repeating background (Map16 BG tiles)
  kLayer2_Level,       // layer 2 is horizontal level data
};

static struct {
  int hi_x[2], hi_y[2];   // world position minus the PPU's 10-bit scroll, per layer
  bool l1_vertical;
  bool l1_known;
  int l1_cols, l1_rows;   // layer 1 size in Map16 tiles
  int l2_kind;
} g_frame;

static int HighBits(int world, int ppu_scroll) {
  int d = world - ppu_scroll;
  return ((d + 512) >> 10) << 10;
}

static int Map16Entry(uint16 id, int pipe_screen, int fx, int fy) {
  if (id >= 0x8000)
    return kPpuMarginTile_Empty;
  const uint16 *tp;
  if (id >= 0x133 && id < 0x13b) {
    // Pipe tiles take their colour from the screen number (Lm_SetupPipeTiles).
    uint16 ptr = kCalculateRowOrColumnOfTilemapToUpdate_PipeMap16Ptrs[pipe_screen & 3] + (id - 0x133) * 8;
    tp = GetMap16RomAddr(misc_level_tileset_setting < 16 ? 13 : 5, ptr);
  } else {
    tp = Lm_GetMap16RomAddr(id);
  }
  // Map16 order: top-left, bottom-left, top-right, bottom-right.
  return tp[((fx >> 3) & 1) * 2 + ((fy >> 3) & 1)];
}

static int LevelTile(int layer, int fx, int fy) {
  const uint16 *screens = GetLayerLayoutPtr(layer, misc_level_mode_setting);
  if (screens == NULL)
    return kPpuMarginTile_Vram;
  if (fx < 0 || fy < 0)
    return kPpuMarginTile_Empty;
  int col = fx >> 4, row = fy >> 4;
  uint32 idx;
  int pipe_screen;
  if (layer == 0 && g_frame.l1_vertical) {
    if (col >= 32 || row >= g_frame.l1_rows)
      return kPpuMarginTile_Empty;
    idx = screens[row >> 4] + ((col & 16) ? 0x100 : 0) + (row & 15) * 16 + (col & 15);
    pipe_screen = row >> 4;
  } else {
    int max_screens = layer == 0 ? 32 : 16;
    if (col >= g_frame.l1_cols || (col >> 4) >= max_screens || row >= g_frame.l1_rows)
      return kPpuMarginTile_Empty;
    idx = screens[col >> 4] + row * 16 + (col & 15);
    pipe_screen = col >> 4;
  }
  if (idx >= 0x10000)
    return kPpuMarginTile_Empty;
  uint16 id = g_ram[idx] | g_ram[idx + 0x10000] << 8;
  int entry = Map16Entry(id, pipe_screen, fx, fy);
  if (layer == 1 && entry >= 0 && misc_level_tileset_setting == 3)
    entry |= 0x1000;
  return entry;
}

static int BackgroundTile(int fx, int fy) {
  // Two 16-column screens that repeat every 512 px (the layout the game streams from).
  int stride = g_lunar_magic ? lm_var18327 : 0x1b0;
  int col = (fx >> 4) & 31, row = (fy >> 4) & 31;
  int idx = ((col & 16) ? stride : 0) + row * 16 + (col & 15);
  if (idx >= 0x400)
    return kPpuMarginTile_Empty;
  const uint8 *plo = g_lunar_magic ? g_ram + 0x1bc00 : blocks_layer2_tiles_lo;
  const uint8 *phi = g_lunar_magic ? g_ram + 0x1c300 : blocks_layer2_tiles_hi;
  uint16 id = plo[idx] | phi[idx] << 8;
  const uint16 *tp = g_lunar_magic ? LmHook_CustomBgMap16() + 4 * id :
      (const uint16 *)((const uint8 *)kMap16Data + 0x1100 + 8 * id);
  return tp[((fx >> 3) & 1) * 2 + ((fy >> 3) & 1)];
}

static int SmwMarginTile(int layer, int wx, int wy) {
  if (layer > 1)
    return kPpuMarginTile_Vram;
  int fx = wx + g_frame.hi_x[layer], fy = wy + g_frame.hi_y[layer];
  if (layer == 0)
    return g_frame.l1_known ? LevelTile(0, fx, fy) : kPpuMarginTile_Vram;
  switch (g_frame.l2_kind) {
  case kLayer2_Background: return BackgroundTile(fx, fy);
  case kLayer2_Level: return LevelTile(1, fx, fy);
  default: return kPpuMarginTile_Vram;
  }
}

static int Layer2Kind(uint8 mode) {
  // Mirrors kLmHook_BufferTilemap_L2: how the game itself streams layer 2.
  switch (mode) {
  case 0: case 10: case 12: case 13: case 14: case 17: case 30:
    return kLayer2_Background;
  case 1: case 2: case 15: case 31:
    return kLayer2_Level;
  default:
    return kLayer2_Vram;
  }
}

static int16 ClampI16(int v) {
  return v < -30000 ? -30000 : v > 30000 ? 30000 : v;
}

bool SmwScreenShape_WantMargins(Ppu *ppu) {
  if (g_screen_extra_x <= 0 && g_screen_extra_y <= 0)
    return false;
  if (misc_game_mode != 0x14)  // levels only; title, overworld and cutscenes stay native
    return false;
  if (PPU_mode(ppu) != 1 || (misc_nmito_use_flag & 0x80))  // Mode 7 bosses stay native
    return false;
  if (PPU_mosaicSize(ppu) > 1 && (ppu->mosaic & 0xf))
    return false;
  return true;
}

int SmwScreenShape_BeginFrame(Ppu *ppu) {
  ppu->extended = false;
  ppu->marginTile = NULL;
  ppu->bg3LineOffset = 0;
  ppu->bg3ClipToView = false;
  if (!SmwScreenShape_WantMargins(ppu))
    return 0;
  int ex = g_screen_extra_x, ey = g_screen_extra_y;
  ppu->extended = true;
  ppu->extraLeftCur = ppu->extraRightCur = ppu->extraLeftRight = (uint8)ex;
  ppu->marginRows = ey;
  ppu->renderBuffer -= ex * 4;  // the caller points it at the native view's left edge
  ppu->marginTile = &SmwMarginTile;

  g_frame.hi_x[0] = HighBits(mirror_current_layer1_xpos, ppu->hScroll[0]);
  g_frame.hi_y[0] = HighBits(mirror_current_layer1_ypos, ppu->vScroll[0]);
  g_frame.hi_x[1] = HighBits(mirror_current_layer2_xpos, ppu->hScroll[1]);
  g_frame.hi_y[1] = HighBits(mirror_current_layer2_ypos, ppu->vScroll[1]);
  g_frame.l1_vertical = (misc_level_layout_flags & 1) != 0;
  g_frame.l1_known = GetLayerLayoutPtr(0, misc_level_mode_setting) != NULL;
  if (g_frame.l1_vertical) {
    g_frame.l1_cols = 32;
    g_frame.l1_rows = camera_last_screen_vert * 16;
  } else {
    g_frame.l1_cols = camera_last_screen_horiz * 16;
    g_frame.l1_rows = g_lunar_magic ? lm_level_height >> 4 : 27;
  }
  g_frame.l2_kind = Layer2Kind(misc_level_mode_setting);

  if (g_frame.l1_known) {
    int full_x = ppu->hScroll[0] + g_frame.hi_x[0];
    int full_y = ppu->vScroll[0] + g_frame.hi_y[0];
    ppu->boundLeft = ClampI16(-full_x);
    ppu->boundRight = ClampI16(g_frame.l1_cols * 16 - full_x);
    ppu->boundTop = ClampI16(-full_y);
    ppu->boundBottom = ClampI16(g_frame.l1_rows * 16 - full_y);
  } else {
    ppu->boundLeft = ppu->boundTop = -30000;
    ppu->boundRight = ppu->boundBottom = 30000;
  }
  return ey;
}

// ---------------------------------------------------------------------------------------
// Sprites in the margins. All of these return the upstream values when the margin is 0
// (Original, native screens, Mode 7 levels), so those behave exactly as upstream.

int g_smw_slot_full_count;

static bool SpriteMarginsLive(void) {
  // Level game modes: load (0x11), prepare (0x12), fade in (0x13), play (0x14).
  return misc_game_mode >= 0x11 && misc_game_mode <= 0x14 && !(misc_nmito_use_flag & 0x80);
}

int SmwSpriteMarginX(void) {
  return SpriteMarginsLive() ? g_screen_extra_x : 0;
}

int SmwSpriteMarginY(void) {
  return SpriteMarginsLive() ? g_screen_extra_y : 0;
}

uint16 SmwWidenOffscreenBound(uint16 bound, bool lower_side, int m) {
  return lower_side ? (uint16)(bound - m) : (uint16)(bound + m);
}

uint16 SmwMarginSpawnX(uint16 rel) {
  int m = SmwSpriteMarginX();
  int r = (int16)rel;
  if (m == 0)
    return rel;
  if (r < 0)
    return (uint16)(r - m);
  if (r >= 0xf0)
    return (uint16)(r + m);
  return rel;
}

int SmwSpriteDrawWiden(void) {
  // OAM X is 9 bits and the PPU reads 256..383 as the right margin, 384..511 as the left.
  // A sprite drawn with its base at most 0x140 + 31 right of the camera keeps its tiles
  // (up to 32 px right of the base) below 384; on the left, tiles stay at or above 384.
  // So sprites show up to 95 px into each margin.
  return SmwSpriteMarginX() ? 31 : 0;
}
