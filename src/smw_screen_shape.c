#include "netplay.h"
#include "coop.h"
// "More world, same pixels" for SMW levels.
//
// The game draws its native 256x224 view from VRAM, unchanged. Margin tiles around it
// come from the level's Map16 layout in RAM, not from VRAM, because VRAM only holds the
// columns and rows the game streamed in around the camera. Past the level's bounds the
// margin is black on every layer.
//
// The P-switch and ON/OFF swaps need nothing here: the game swaps the tiles' graphics
// (animated CHR in VRAM), and margin tiles use the same graphics.
#include "smw_screen_shape.h"

#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "consts.h"
#include "funcs.h"
#include "smw_oam_owner.h"
#include "smw_rtl.h"
#include "smw_screen_kind.h"
#include "variables.h"
#include "assets/smw_assets.h"
#include "snes/ppu.h"
#include "screen_shape.h"

int g_screen_extra_x, g_screen_extra_y;

enum {
  kLayer_Vram,        // no Map16 source: margins read VRAM
  kLayer_Background,  // layer 2 is a repeating background (Map16 BG tiles)
  kLayer_Level,       // level data (horizontal or vertical layout)
};

typedef struct LayerSource {
  int kind;
  bool vertical;          // vertical layout: two screens wide, screens stacked
  const uint16 *screens;  // RAM address of each screen's Map16 low bytes
  int screen_count;       // entries in `screens` that belong to this layer
  int cols, rows;         // layer size in Map16 tiles
  int hi_x, hi_y;         // world position minus the PPU's 10-bit scroll
} LayerSource;

static LayerSource g_layer[2];
// What the screen shows (smw_screen_kind.c), updated once per frame by UpdateScreenKind.
static SmwScreenKind g_screen_kind;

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
  const LayerSource *src = &g_layer[layer];
  if (fx < 0 || fy < 0)
    return kPpuMarginTile_Empty;
  int col = fx >> 4, row = fy >> 4;
  if (col >= src->cols || row >= src->rows)
    return kPpuMarginTile_Empty;
  uint32 idx;
  int pipe_screen;
  if (src->vertical) {
    // BufferScrollingTiles_Layer*_VerticalLevel: the right screen sits 0x100 after the left.
    int screen = row >> 4;
    if (screen >= src->screen_count)
      return kPpuMarginTile_Empty;
    idx = src->screens[screen] + ((col & 16) ? 0x100 : 0) + (row & 15) * 16 + (col & 15);
    pipe_screen = screen;
  } else {
    int screen = col >> 4;
    if (screen >= src->screen_count)
      return kPpuMarginTile_Empty;
    idx = src->screens[screen] + row * 16 + (col & 15);
    pipe_screen = screen;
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
  // A 32-row background repeats down the 512 px tilemap too. A 27-row one (stride 0x1b0,
  // the game streams rows 0-26 only) has no rows past its edges: a tall picture repeats its
  // top row above and its bottom row below, not the other screen's rows.
  int stride = g_lunar_magic ? lm_var18327 : 0x1b0;
  int rows = stride >> 4;
  int col = (fx >> 4) & 31, row = fy >> 4;
  row = rows < 32 ? IntMin(IntMax(row, 0), rows - 1) : row & 31;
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

// Layer 3 after the IRQ split (tides, water, level images) reads VRAM: the game loads
// the whole 512x512 layer 3 map once. Only the status bar rows (tilemap rows 0-4 of the
// top-left quarter, rewritten every frame) must not wrap into the margins.
static int Layer3Tile(Ppu *ppu, int wx, int wy) {
  if (ppu->bg3ClipToView)
    return kPpuMarginTile_Vram;  // status bar lines: BG3 is the HUD itself
  if (((wy >> 3) & 63) < 5 && ((wx >> 3) & 63) < 32)
    return kPpuMarginTile_Empty;
  return kPpuMarginTile_Vram;
}

static int SmwMarginTile(Ppu *ppu, int layer, int wx, int wy) {
  if ((misc_nmito_use_flag & 0x80) && layer < 3) {
    // A boss room's layers hold the room only on its own lines: the rows above and below
    // the native view (a tall picture) and BG1/BG2 on the status bar lines hold other
    // things, which the VRAM wrap would show. Across, the floor's rows repeat.
    int line = wy - ppu->vScroll[layer] - (layer == 2 ? 0 : ppu->layerShiftY[layer]);
    if (line < 1 || line > kScreenShapeNativeHeight || (layer < 2 && ppu->bg3ClipToView))
      return kPpuMarginTile_Empty;
  }
  if (layer == 2)
    return Layer3Tile(ppu, wx, wy);
  if (layer > 2)
    return kPpuMarginTile_Vram;
  const LayerSource *src = &g_layer[layer];
  int fx = wx + src->hi_x, fy = wy + src->hi_y;
  switch (src->kind) {
  case kLayer_Background: return BackgroundTile(fx, fy);
  case kLayer_Level: return LevelTile(layer, fx, fy);
  default: return kPpuMarginTile_Vram;
  }
}

// How the game itself streams each layer, from kLmHook_BufferTilemap_L1/L2 and
// kLevelDataLayoutTables_Layer*LoPtrs. Screen counts are the table entries per layer.
static void SetupLayerSources(Ppu *ppu) {
  uint8 mode = misc_level_mode_setting;
  int horiz_rows = g_lunar_magic ? lm_level_height >> 4 : 27;
  int vert_rows = camera_last_screen_vert * 16;
  for (int layer = 0; layer < 2; layer++) {
    LayerSource *src = &g_layer[layer];
    src->kind = kLayer_Vram;
    src->vertical = (misc_level_layout_flags >> layer) & 1;
    src->screens = GetLayerLayoutPtr(layer, mode);
    src->hi_x = HighBits(layer ? mirror_current_layer2_xpos : mirror_current_layer1_xpos, ppu->hScroll[layer]);
    src->hi_y = HighBits(layer ? mirror_current_layer2_ypos : mirror_current_layer1_ypos, ppu->vScroll[layer]);
    if (src->screens == NULL)
      continue;
    if (layer == 0) {
      src->kind = kLayer_Level;
      bool mixed = mode >= 3 && mode <= 6;  // the table holds both layers
      src->screen_count = src->vertical ? (mixed ? 14 : 28) : (mixed ? 16 : 32);
    } else {
      switch (mode) {
      case 0: case 10: case 12: case 13: case 14: case 17: case 30:
        src->kind = kLayer_Background;
        break;
      case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 15: case 31:
        src->kind = kLayer_Level;
        break;
      }
      src->screen_count = src->vertical ? 14 : 16;
    }
    if (src->vertical) {
      src->cols = 32;
      src->rows = IntMin(vert_rows, src->screen_count * 16);
    } else {
      src->cols = IntMin(camera_last_screen_horiz, src->screen_count) * 16;
      src->rows = horiz_rows;
    }
    // A boss room's tilemaps are not its level data: the game loads the room's own floor
    // and walls into VRAM (and the Mode 7 plane). Its margins wrap VRAM.
    if (misc_nmito_use_flag & 0x80)
      src->kind = kLayer_Vram;
  }
}

static int16 ClampI16(int v) {
  return v < -30000 ? -30000 : v > 30000 ? 30000 : v;
}

// ---------------------------------------------------------------------------------------
// The picture: the native view plus margins. Near a level bound the margins go
// asymmetric so the picture slides against the bound and always shows level
// (ScreenShape_PlaceMargin). Rendering and simulation clamp independently around
// the same unmodified native camera. Only simulation sees the whole union.



// Layer 1's extent in pixels, from the level header in RAM. False when the level mode
// has no known layout.
bool SmwLevelExtent(int *w, int *h) {
  if (GetLayerLayoutPtr(0, misc_level_mode_setting) == NULL)
    return false;
  if (misc_level_layout_flags & 1) {
    *w = 512;
    *h = camera_last_screen_vert * 256;
  } else {
    *w = camera_last_screen_horiz * 256;
    *h = (g_lunar_magic ? lm_level_height >> 4 : 27) * 16;
  }
  return *w > 0 && *h > 0;
}

static SmwPicture g_drawn_pic;  // the picture this frame draws (BeginFrame)

// A scene: a boss room (the Mode 7 rooms and their kin, misc_nmito_use_flag bit 7) or the
// walk to a castle or ghost house door (player state 10, the "no Yoshi" entrance). These
// rooms are one screen with a fixed camera; the picture stays centred on it and shows
// whatever the scene's layers hold around it, with no black past the one screen.
static bool IsScene(void) {
  return g_screen_kind == kSmwScreen_Level && ((misc_nmito_use_flag & 0x80) || player_current_state == 10);
}

static SmwPicture ComputePicture(int ex, int ey, int x, int y) {
  SmwPicture p = { ex, ex, ey, ey };
  int w, h;
  if (!IsScene() && SmwLevelExtent(&w, &h)) {
    p.left = ScreenShape_PlaceMargin(ex, x, kScreenShapeNativeWidth, 0, w);
    p.right = 2 * ex - p.left;
    p.top = ScreenShape_PlaceMargin(ey, y, kScreenShapeNativeHeight, 0, h);
    p.bottom = 2 * ey - p.top;
  }
  return p;
}

static void UpdateScreenKind(void) {
  SmwScreenKind kind = SmwScreenKind_Next(misc_game_mode, g_screen_kind);
  if (kind != g_screen_kind && getenv("SMW_PROBE_SCROLL"))
    fprintf(stderr, "screen-kind f=%d mode=%02x kind=%d\n", snes_frame_counter, misc_game_mode, kind);
  g_screen_kind = kind;
}

void SmwScreenShape_Relatch(void) {
  // A restored state may stop in a mode that keeps the scene before it (kSmwScreen_Keep),
  // which UpdateScreenKind leaves as it was: take the scene that mode shows. Level fades
  // out to the overworld (0x0B), the overworld fades in (0x0D) and out to a level (0x0F),
  // a level loads (0x11), fades in (0x13) and out (0x15); the title fades in (0x05), runs
  // its demo (0x07) and erases a file (0x09) over its level.
  uint8 mode = misc_game_mode;
  if (SmwScreenKind_ForMode(mode) == kSmwScreen_Keep) {
    g_screen_kind = (mode == 0x0B || mode == 0x11 || mode == 0x13 || mode == 0x15) ? kSmwScreen_Level :
                    (mode == 0x0D || mode == 0x0F) ? kSmwScreen_Overworld :
                    (mode == 0x05 || mode == 0x07 || mode == 0x09) ? kSmwScreen_TitleLevel : kSmwScreen_Native;
  } else {
    UpdateScreenKind();
  }
  if (getenv("SMW_PROBE_SCROLL"))
    fprintf(stderr, "screen-relatch f=%d mode=%02x kind=%d\n", snes_frame_counter, mode, g_screen_kind);
}

bool SmwScreenShape_IsOverworld(void) {
  return g_screen_kind == kSmwScreen_Overworld;
}

bool SmwScreenShape_WantMargins(Ppu *ppu) {
  if (g_screen_extra_x <= 0 && g_screen_extra_y <= 0 && !(net_active && Coop_Active()))
    return false;
  if (g_screen_kind == kSmwScreen_Native)  // cutscenes, credits, Nintendo Presents
    return false;
  // Boss rooms draw Mode 7 below the status bar (or from the top, Bowser): the plane is
  // drawn on into the margins. Other Mode 7 screens stay native.
  if (PPU_mode(ppu) != 1 && !IsScene())
    return false;
  return true;
}

bool SmwScreenShape_Bg3AlwaysInView(void) {
  return g_screen_kind == kSmwScreen_TitleLevel;
}

int SmwScreenShape_Bg3RowOffset(void) {
  // The title's BG3 moves down by half the difference of the margins, centred like across.
  return g_screen_kind == kSmwScreen_TitleLevel ? -ScreenShape_CentreOffset(g_drawn_pic.top, g_drawn_pic.bottom) : 0;
}

// The overworld border is BG3: plain tiles with stars scattered by hand. The margins tile
// the clean part of its top band (tile rows 0-3, columns 7-31: no HUD text), which
// repeats every 25 x 4 tiles.
static int OverworldMarginTile(Ppu *ppu, int layer, int wx, int wy) {
  if (layer != 2)
    return kPpuMarginTile_Empty;  // the map layers stay inside the native view
  int cx = wx - ppu->hScroll[2], line = wy - ppu->vScroll[2];
  if (cx >= 0 && cx < 256 && line >= 1 && line <= 224)
    return kPpuMarginTile_Vram;  // the native view itself
  int tx0 = ppu->hScroll[2] >> 3, ty0 = ppu->vScroll[2] >> 3;
  int tx = wx >> 3, ty = wy >> 3;
  int sx = tx0 + 7 + (((tx - tx0 - 7) % 25) + 25) % 25;
  int sy = ty0 + (((ty - ty0) % 4) + 4) % 4;
  return PpuVramTileEntry(ppu, 2, sx * 8 + (wx & 7), sy * 8 + (wy & 7));
}

// The docked HUD: status bar column runs measured with SMW_PROBE_BG3 in a level
// (tilemap row 2-3: MARIO, lives, dragon coins, bonus stars in columns 2-13; item box in
// 14-17; TIME, coins, score in 19-29). The inset is the game's own 16 px.
static const HudGroupSpec kStatusBarGroups[kHudGroup_Count] = {
  [kHudGroup_Left] = { 16, 112, -1 },
  [kHudGroup_Centre] = { 112, 144, 0 },
  [kHudGroup_Right] = { 144, 240, +1 },
};
enum { kStatusBarInset = 16 };

// d reduced into [-period / 2, period / 2).
static int WrapDiff(int d, int period) {
  d %= period;
  if (d < -period / 2) d += period;
  if (d >= period / 2) d -= period;
  return d;
}

// Each OAM tile's real position, from the object that wrote it (OamOwner): the owner's
// position relative to the camera plus the tile's offset from it. The offset is small
// (under 128 px), so OAM's low 8 bits of X and Y give it exactly; no wrap of the picture
// is guessed.
// A tile with no owner keeps no hint, and the PPU draws it only inside the native view.
int g_ghost_dump_frame = -1;
bool g_ghost_old_decode;
static int ProbeCollectObjects(int *rx, int *ry, int cap);
static int ProbeOldDecodeX(Ppu *ppu, int i, const int *rx, const int *ry, int n);

static void SetObjHints(Ppu *ppu) {
  if (g_ghost_old_decode) {  // test aid: draw this frame with the decode before OamOwner
    int rx[80], ry[80];
    int n = ProbeCollectObjects(rx, ry, 80);
    for (int i = 0; i < 128; i++) {
      ppu->objHintX[i] = (int16)ProbeOldDecodeX(ppu, i, rx, ry, n);
      ppu->objHintY[i] = kPpuNoObjHint;
      ppu->objOffsetX[i] = ppu->objOffsetY[i] = 0;
    }
    return;
  }
  for (int i = 0; i < 128; i++) {
    ppu->objHintX[i] = ppu->objHintY[i] = kPpuNoObjHint;
    ppu->objOffsetX[i] = ppu->objOffsetY[i] = 0;
    const OamOwner *o = OamOwner_Get(i);
    int y8 = ppu->oam[i * 2] >> 8;
    if (!o->valid || y8 == 0xf0)
      continue;
    // The low 8 bits are exact. The high X bit is not bit 8: the game sets it for any
    // tile outside 0..255 (a sprite 523 px right writes X 11 with the bit set). So the
    // tile is the wrap of its low byte within 128 px of its owner.
    int x8 = ppu->oam[i * 2] & 0xff;
    int hi = (ppu->highOam[i >> 2] >> ((i & 3) * 2)) & 1;
    // GenericGFXRtMoveTileOffscreenVertically hides a tile by moving it to X 0x80 with the
    // high bit (-128 on the SNES). Decoded against its owner it would land at the owner's
    // +-128 wrap, inside the margins: leave it to the native reading, which hides it.
    if (x8 == 0x80 && hi && abs(WrapDiff(x8 - o->x, 256)) >= 64)
      continue;
    ppu->objHintX[i] = (int16)(o->x + WrapDiff(x8 - o->x, 256));
    ppu->objHintY[i] = (int16)(o->y + WrapDiff(y8 - o->y, 256));
  }
}

// On the title, OAM tiles no level object owns belong to the title's native frame, so they
// move with the logo (BG3) to the picture's centre. One such tile: LoadOverworldSprites,
// called by GameMode04_PrepareTitleScreen, leaves OAM entry 72 (tile 0x60) at (113, 55)
// through the circle (game modes 04-06), behind the logo on the SNES. Left in the native
// view's place it stood bare in the sky beside the centred logo.
static void PlaceTitleFrameTiles(Ppu *ppu, const SmwPicture *pic) {
  int dx = ScreenShape_CentreOffset(pic->left, pic->right), dy = ScreenShape_CentreOffset(pic->top, pic->bottom);
  for (int i = 0; i < 128; i++) {
    int y8 = ppu->oam[i * 2] >> 8;
    if (ppu->objHintX[i] != kPpuNoObjHint || y8 == 0xf0)
      continue;
    int x9 = (ppu->oam[i * 2] & 0xff) | ((ppu->highOam[i >> 2] >> ((i & 3) * 2)) & 1) << 8;
    ppu->objHintX[i] = (int16)((x9 > 255 ? x9 - 512 : x9) + dx);
    ppu->objHintY[i] = (int16)((y8 > 0xe0 ? y8 - 256 : y8) + dy);
  }
}

// In a scene the camera does not move and a boss draws tiles far from its own position
// (Bowser's clown car is in the sky, his roof tiles at the bottom), past the 128 px an
// owner's offset decode can reach. A tile the SNES shows (OAM X high bit clear) goes where
// the SNES puts it; only a tile the SNES hides (high bit set) takes its owner's X into a
// margin. Y is the SNES's 8-bit Y.
static void PlaceSceneTiles(Ppu *ppu) {
  for (int i = 0; i < 128; i++) {
    int y8 = ppu->oam[i * 2] >> 8;
    if (y8 == 0xf0)
      continue;
    int hi = (ppu->highOam[i >> 2] >> ((i & 3) * 2)) & 1;
    if (!hi)
      ppu->objHintX[i] = (int16)(ppu->oam[i * 2] & 0xff);
    else if (ppu->objHintX[i] == kPpuNoObjHint)
      continue;  // drawn only inside the native view
    ppu->objHintY[i] = (int16)(y8 >= 0xe0 ? y8 - 256 : y8);
  }
}

// Layer 2 scrolls at its own ratio of layer 1 (the level header's layer 2 scroll setting,
// HandleStandardLevelCameraScroll). While the picture slides against a level bound, layer
// 1 stays put on screen; layer 2 must stay put too, or it lurches back as the slide
// releases. Drawing layer 2 as if the camera were the picture's centre needs an extra
// scroll of (1 - ratio) * (margin before the view - extra). Zero without a slide.
static int ScrollRatioShift(uint8 setting, bool vertical, bool *fixed) {
  static const uint8 kLmShifts[] = { 0, 1, 5, 2, 3, 4, 6 };
  *fixed = setting == 0;  // layer 2 does not scroll on this axis
  if (*fixed)
    return 0;
  if (g_lunar_magic)
    return setting - 1 < (int)sizeof(kLmShifts) ? kLmShifts[setting - 1] : 0;
  if (!vertical)
    return setting == 1 ? 0 : 1;
  return setting == 1 ? 0 : setting == 2 ? 1 : 5;
}

static int ParallaxOffset(int slide, uint8 setting, bool vertical) {
  bool fixed;
  int shift = ScrollRatioShift(setting, vertical, &fixed);
  if (fixed)
    return slide;
  return slide - (slide >> shift);
}

// Layer 3 as a scrolling background (the cave rocks of tilesets 1 and 3): ScrollLayer3
// sets its X to half of layer 1's and keeps its Y fixed. During a slide it must stay put
// with layer 1 like layer 2 does (it raced across the picture as the camera moved).
// Tides, the smasher and other layer 3 uses keep their own scroll.
static void SetLayer3Shift(Ppu *ppu, int sx, int sy) {
  if (flag_disable_layer3_scroll || flag_layer3_tide_level || !misc_level_layer3_settings ||
      (misc_level_tileset_setting != 1 && misc_level_tileset_setting != 3) ||
      mirror_layer3_xpos != (mirror_current_layer1_xpos >> 1))
    return;
  ppu->layerShiftX[2] = (int16)(sx - (sx >> 1));
  ppu->layerShiftY[2] = (int16)sy;
}

static void SetParallaxShift(Ppu *ppu, const SmwPicture *pic, int ex, int ey) {
  for (int i = 0; i < 3; i++)
    ppu->layerShiftX[i] = ppu->layerShiftY[i] = 0;
  ppu->layerAllMargin = 0;
  if (g_layer[1].kind == kLayer_Vram || l1_l2_scroll_spr_spriteid[0] || l1_l2_scroll_spr_spriteid[1])
    return;  // no Map16 source, or a scroll sprite drives layer 2 itself
  int sx = pic->left - ex, sy = pic->top - ey;
  ppu->layerShiftX[1] = (int16)ParallaxOffset(sx, flag_layer2_horiz_scroll_level_setting, false);
  ppu->layerShiftY[1] = (int16)ParallaxOffset(sy, flag_layer2_vert_scroll_level_setting, true);
  if (ppu->layerShiftX[1] || ppu->layerShiftY[1])
    ppu->layerAllMargin |= 2;  // the shifted view reads Map16, not the streamed VRAM
  SetLayer3Shift(ppu, sx, sy);
}

// SMW_PROBE_OAM=1: every 30 frames, log the picture, the player and every visible OAM
// tile with its decoded position (sprite-position debugging).
// SMW_PROBE_PLAYER=1: report OAM tiles at the player's screen position (8-bit, as the
// game wrote them) that the decode placed somewhere else: the player blinking out.
static void ProbePlayerTiles(Ppu *ppu) {
  static int enabled = -1;
  if (enabled < 0)
    enabled = getenv("SMW_PROBE_PLAYER") != NULL;
  if (!enabled)
    return;
  int px = (int16)player_on_screen_pos_x, py = (int16)player_on_screen_pos_y;
  for (int i = 0; i < 128; i++) {
    int x8 = ppu->oam[i * 2] & 0xff, y8 = ppu->oam[i * 2] >> 8;
    int hi = (ppu->highOam[i >> 2] >> ((i & 3) * 2)) & 1;
    int x = hi ? x8 - 256 : x8;  // the SNES's own reading
    if (y8 == 0xf0 || abs(x - px) > 24 || y8 - py < -24 || y8 - py > 40)
      continue;
    if (ppu->objHintX[i] == kPpuNoObjHint)
      continue;
    if (abs(ppu->objHintX[i] - x) > 32 || abs(ppu->objHintY[i] - y8) > 32)
      fprintf(stderr, "player-tile-moved f=%d oam=%d at %d,%d decoded %d,%d player %d,%d\n", snes_frame_counter, i,
              x, y8, ppu->objHintX[i], ppu->objHintY[i], px, py);
  }
}

static void ProbeOam(Ppu *ppu, const SmwPicture *pic) {
  static int enabled = -1, frames;
  if (enabled < 0)
    enabled = getenv("SMW_PROBE_OAM") != NULL;
  if (!enabled || ++frames % 30)
    return;
  fprintf(stderr, "oam-probe f=%d cam=%d,%d pic L%d R%d T%d B%d player=%d,%d\n", frames,
          mirror_current_layer1_xpos, mirror_current_layer1_ypos, pic->left, pic->right, pic->top, pic->bottom,
          (int16)(player_xpos - mirror_current_layer1_xpos), (int16)(player_ypos - mirror_current_layer1_ypos));
  for (int i = 0; i < 128; i++) {
    int y8 = ppu->oam[i * 2] >> 8;
    if (y8 == 0xf0)
      continue;
    int x9 = (ppu->oam[i * 2] & 0xff) | ((ppu->highOam[i >> 2] >> ((i & 3) * 2)) & 1) << 8;
    fprintf(stderr, "  oam %3d x9=%3d y8=%3d hint=%d,%d\n", i, x9, y8, ppu->objHintX[i], ppu->objHintY[i]);
  }
}

static void MarginSelfCheck(Ppu *ppu);

// SMW_PROBE_GHOST=1: after each extended frame, report OAM tiles drawn twice: one entry
// at two X positions, two entries with the same tile at X and X +- 512, and tiles with no
// owner drawn outside the native view (a guess at the 9-bit wrap).
// The decode before OamOwner (nearest live object, 8-bit wrap plus the high bit), for the
// probe: the X it would have drawn tile i at, or kPpuNoObjHint (then the split rule).
static int ProbeCollectObjects(int *rx, int *ry, int cap) {
  int n = 0;
  uint16 cx = mirror_current_layer1_xpos, cy = mirror_current_layer1_ypos;
#define ADD(x, y) do { if (n < cap) { rx[n] = (int16)((uint16)(x) - cx); ry[n] = (int16)((uint16)(y) - cy); n++; } } while (0)
  ADD(player_xpos, player_ypos + 16);  // the player's tiles sit around his feet's block
  ADD(player_xpos, player_ypos);
  for (int k = 0; k < 12; k++)
    if (spr_current_status[k])
      ADD(GetSprXPos(k), GetSprYPos(k));
  for (int k = 0; k < 10; k++)
    if (ext_spr_spriteid[k])
      ADD(PAIR16(ext_spr_xpos_hi[k], ext_spr_xpos_lo[k]), PAIR16(ext_spr_ypos_hi[k], ext_spr_ypos_lo[k]));
  for (int k = 0; k < 12; k++)
    if (mextspr_spriteid[k])
      ADD(PAIR16(mextspr_xpos_hi[k], mextspr_xpos_lo[k]), PAIR16(mextspr_ypos_hi[k], mextspr_ypos_lo[k]));
  for (int k = 0; k < 20; k++)
    if (cluster_spr_spriteid[k])
      ADD(PAIR16(cluster_spr_xpos_hi[k], cluster_spr_xpos_lo[k]), PAIR16(cluster_spr_ypos_hi[k], cluster_spr_ypos_lo[k]));
  for (int k = 0; k < 4; k++)
    if (bounce_spr_spriteid[k])
      ADD(PAIR16(bounce_spr_xpos_hi[k], bounce_spr_xpos_lo[k]), PAIR16(bounce_spr_ypos_hi[k], bounce_spr_ypos_lo[k]));
  for (int k = 0; k < 6; k++)
    if (score_spr_spriteid[k])
      ADD(PAIR16(score_spr_xpos_hi[k], score_spr_xpos_lo[k]), PAIR16(score_spr_ypos_hi[k], score_spr_ypos_lo[k]));
#undef ADD
  return n;
}

static int ProbeOldDecodeX(Ppu *ppu, int i, const int *rx, const int *ry, int n) {
  int y8 = ppu->oam[i * 2] >> 8, x8 = ppu->oam[i * 2] & 0xff;
  int hi = (ppu->highOam[i >> 2] >> ((i & 3) * 2)) & 1;
  int best_cost = 1 << 30, bx = kPpuNoObjHint;
  for (int j = 0; j < n; j++) {
    int x = rx[j] + WrapDiff(x8 - rx[j], 256), y = ry[j] + WrapDiff(y8 - ry[j], 256);
    if (abs(x - rx[j]) >= 112 || abs(y - ry[j]) >= 112)
      continue;
    if (x >= -256 && x < 512 && hi != (x < 0 || x >= 256))
      continue;
    int cost = abs(x - rx[j]) + abs(y - ry[j]);
    if (!hi && (x < 0 || x >= 256))
      cost += 1024;
    if (x < -ppu->extraLeftCur - 64 || x >= 256 + ppu->extraRightCur + 64 || y < -ppu->marginRows - 64 ||
        y >= 224 + ppu->marginRows + 64)
      cost += 4096;
    if (cost < best_cost)
      best_cost = cost, bx = x;
  }
  if (bx == kPpuNoObjHint) {  // the old split rule
    int split = ppu->extraLeftCur + ppu->extraRightCur <= 256 ?
        256 + ppu->extraRightCur + (256 - ppu->extraLeftCur - ppu->extraRightCur) / 2 : 384;
    bx = x8 | hi << 8;
    if (bx >= split)
      bx -= 512;
  }
  return bx;
}

// SMW_PROBE_YOSHI=1: each drawn frame, Yoshi's position in RAM (relative to the camera)
// and where each of his OAM tiles was drawn: the SNES's own reading and the decode.
static void ProbeYoshi(Ppu *ppu) {
  static int enabled = -1;
  if (enabled < 0)
    enabled = getenv("SMW_PROBE_YOSHI") != NULL;
  if (!enabled || !ppu->extended)
    return;
  for (int k = 0; k < 12; k++) {
    if (spr_spriteid[k] != 0x35 || !spr_current_status[k])
      continue;
    int rx = (int16)(GetSprXPos(k) - mirror_current_layer1_xpos), ry = (int16)(GetSprYPos(k) - mirror_current_layer1_ypos);
    fprintf(stderr, "yoshi f=%d slot=%d st=%d c2=%d ram=%d,%d ride=%d tiles:", snes_frame_counter, k, spr_current_status[k],
            spr_table00c2[k], rx, ry, player_riding_yoshi_flag);
    for (int i = 0; i < 128; i++) {
      int y8 = ppu->oam[i * 2] >> 8, x8 = ppu->oam[i * 2] & 0xff;
      int hi = (ppu->highOam[i >> 2] >> ((i & 3) * 2)) & 1;
      int sx = hi ? x8 - 256 : x8;  // the SNES's reading; near Yoshi by the low bytes too
      bool near_low = ((x8 - rx) & 0xff) < 40 || ((rx - x8) & 0xff) < 40;
      if (y8 == 0xf0 || abs(((y8 - ry + 128) & 0xff) - 128) > 48 || !near_low)
        continue;
      const OamOwner *o = OamOwner_Get(i);
      fprintf(stderr, " %d:snes=%d,%d hint=%d,%d drawn=%d owner=%d:%d,%d", i, sx, y8, ppu->objHintX[i], ppu->objHintY[i],
              ppu->objDrawnX[i], o->valid, o->x, o->y);
    }
    fprintf(stderr, "\n");
  }
}

void SmwScreenShape_EndFrame(Ppu *ppu) {
  ProbeYoshi(ppu);
  static int enabled = -1;
  if (enabled < 0)
    enabled = getenv("SMW_PROBE_GHOST") != NULL;
  if (!enabled || !ppu->extended || ppu->objViewOnly)
    return;
  int rx[80], ry[80];
  int n = ProbeCollectObjects(rx, ry, 80);
  for (int i = 0; i < 128; i++) {
    // Owned tiles far from their owner: likely drawn by another object inside its bracket.
    const OamOwner *ow = OamOwner_Get(i);
    if (ow->valid && ppu->objHintX[i] != kPpuNoObjHint && i != 56 &&
        (abs(ppu->objHintX[i] - ow->x) > 96 || abs(ppu->objHintY[i] - ow->y) > 96))
      fprintf(stderr, "ghost-far f=%d oam=%d tile=%d,%d owner=%d,%d\n", snes_frame_counter, i, ppu->objHintX[i],
              ppu->objHintY[i], ow->x, ow->y);
    // Visible tiles with no owner: drawn only in the native view now.
    if (ppu->objHintX[i] == kPpuNoObjHint && (ppu->oam[i * 2] >> 8) != 0xf0)
      fprintf(stderr, "ghost-noowner f=%d oam=%d x9=%d y8=%d tile=%04x owner=%d:%d,%d\n", snes_frame_counter, i,
              (ppu->oam[i * 2] & 0xff) | ((ppu->highOam[i >> 2] >> ((i & 3) * 2)) & 1) << 8, ppu->oam[i * 2] >> 8,
              ppu->oam[i * 2 + 1], OamOwner_Get(i)->valid, OamOwner_Get(i)->x, OamOwner_Get(i)->y);
    int x = ppu->objDrawnX[i];
    if (x == kPpuNoObjHint)
      continue;
    // Where the decode before OamOwner put this tile, if it differs from the owner's.
    int old_x = ProbeOldDecodeX(ppu, i, rx, ry, n);
    if (ppu->objHintX[i] != kPpuNoObjHint && i != 56 && abs(old_x - ppu->objHintX[i]) >= 64 &&
        old_x > -ppu->extraLeftCur - 16 && old_x < 256 + ppu->extraRightCur)
    {
      fprintf(stderr, "ghost-olddecode f=%d oam=%d owner_x=%d old_x=%d\n", snes_frame_counter, i, ppu->objHintX[i], old_x);
      static int dumps, last = -1000;
      if (getenv("SMW_PROBE_GHOST_DUMP") && dumps < 6 && snes_frame_counter - last >= 30)
        g_ghost_dump_frame = last = snes_frame_counter, dumps++;
    }
    if (ppu->objDrawnTwice[i])
      fprintf(stderr, "ghost-multi f=%d oam=%d\n", snes_frame_counter, i);
    if (ppu->objHintX[i] == kPpuNoObjHint && (x < -8 || x >= 256))
      fprintf(stderr, "ghost-unowned f=%d oam=%d x=%d y8=%d\n", snes_frame_counter, i, x, ppu->oam[i * 2] >> 8);
    for (int j = i + 1; j < 128; j++) {
      if (ppu->objDrawnX[j] == kPpuNoObjHint || ppu->oam[j * 2 + 1] != ppu->oam[i * 2 + 1] ||
          (ppu->oam[j * 2] >> 8) != (ppu->oam[i * 2] >> 8))
        continue;
      if (abs(abs(ppu->objDrawnX[j] - x) - 512) < 8)
        fprintf(stderr, "ghost-pair f=%d oam=%d,%d x=%d,%d\n", snes_frame_counter, i, j, x, ppu->objDrawnX[j]);
    }
  }
}

static void ResetDrawnRecord(Ppu *ppu) {
  for (int i = 0; i < 128; i++) {
    ppu->objDrawnX[i] = kPpuNoObjHint;
    ppu->objDrawnTwice[i] = false;
  }
}

// SMW_PROBE_M7=1: once, 120 frames into a Mode 7 room, which parts of the 1024x1024 Mode 7
// plane hold visible pixels: one line per 64-pixel band of rows, one character per 64-pixel
// band of columns ('#' some visible pixels, '.' none).
static void ProbeMode7Plane(Ppu *ppu) {
  static int enabled = -1, seen;
  if (enabled < 0)
    enabled = getenv("SMW_PROBE_M7") != NULL;
  if (!enabled || !(misc_nmito_use_flag & 0x80) || ++seen != 120)
    return;
  bool tile_visible[256];
  for (int t = 0; t < 256; t++) {
    tile_visible[t] = false;
    for (int i = 0; i < 64 && !tile_visible[t]; i++)
      tile_visible[t] = (ppu->vram[t * 64 + i] >> 8) != 0;
  }
  fprintf(stderr, "m7 plane f=%d m7sel=%02x center=%d,%d scroll=%d,%d (rows of 64 px, columns of 64 px)\n",
          snes_frame_counter, ppu->m7sel, ppu->m7matrix[4], ppu->m7matrix[5], ppu->m7matrix[6], ppu->m7matrix[7]);
  for (int by = 0; by < 16; by++) {
    char line[17];
    for (int bx = 0; bx < 16; bx++) {
      bool any = false;
      for (int ty = by * 8; ty < by * 8 + 8 && !any; ty++)
        for (int tx = bx * 8; tx < bx * 8 + 8 && !any; tx++)
          any = tile_visible[ppu->vram[ty * 128 + tx] & 0xff];
      line[bx] = any ? '#' : '.';
    }
    line[16] = 0;
    fprintf(stderr, "m7 %4d %s\n", by * 64, line);
  }
}

// SMW_PROBE_KIND=1: the screen kind, game mode and PPU mode whenever one changes, and
// every 60 frames (which screens keep the native frame, and why).
static void ProbeKind(Ppu *ppu) {
  static int enabled = -1, last = -1;
  if (enabled < 0)
    enabled = getenv("SMW_PROBE_KIND") != NULL;
  if (!enabled)
    return;
  int key = g_screen_kind | misc_game_mode << 4 | PPU_mode(ppu) << 12 | (misc_nmito_use_flag & 0xc1) << 16 | IsScene() << 24;
  if (key == last && snes_frame_counter % 60)
    return;
  last = key;
  fprintf(stderr, "kind f=%d gm=%02x kind=%d scene=%d pstate=%d ppumode=%d nmito=%02x levelmode=%02x tm=%02x ts=%02x cam=%d,%d\n",
          snes_frame_counter, misc_game_mode, g_screen_kind, IsScene(), player_current_state, PPU_mode(ppu), misc_nmito_use_flag,
          misc_level_mode_setting, ppu->screenEnabled[0], ppu->screenEnabled[1], mirror_current_layer1_xpos,
          mirror_current_layer1_ypos);
}

// Reuse the margin renderer for a view outside the native tile stream.
// Keep BG3's IRQ HUD and the reserve object docked to the local canvas.
static void ShiftToSeat(Ppu *ppu, int dx, int dy) {
  ppu->layerShiftX[0] = dx;
  ppu->layerShiftY[0] = dy;
  ppu->layerShiftX[1] += dx - ParallaxOffset(dx, flag_layer2_horiz_scroll_level_setting, false);
  ppu->layerShiftY[1] += dy - ParallaxOffset(dy, flag_layer2_vert_scroll_level_setting, true);
  ppu->layerAllMargin |= 3;
  for (int i = 0; i < 128; i++) {
    ppu->objOffsetX[i] -= dx;
    ppu->objOffsetY[i] -= dy;
  }
}

int SmwScreenShape_BeginFrame(Ppu *ppu, int *rows_after) {
  ResetDrawnRecord(ppu);
  ppu->extended = false;
  ppu->marginTile = NULL;
  ppu->bg3LineOffset = 0;
  ppu->bg3ClipToView = false;
  ppu->hudGroupCount = 0;
  *rows_after = 0;
  ppu->objViewOnly = false;
  for (int i = 0; i < 3; i++)
    ppu->layerShiftX[i] = ppu->layerShiftY[i] = 0;
  ppu->layerAllMargin = 0;
  UpdateScreenKind();  // also latched per logic step (SmwScreenShape_WantMineOnly)
  ProbeKind(ppu);
  ProbeMode7Plane(ppu);
  if (!SmwScreenShape_WantMargins(ppu))
    return 0;
  int ex = g_screen_extra_x, ey = g_screen_extra_y;
  if (SmwScreenShape_IsOverworld()) {
    ppu->extended = true;
    ppu->extraLeftCur = ppu->extraRightCur = ppu->extraLeftRight = (uint16)ex;
    ppu->marginRows = ey;
    ppu->renderBuffer -= ex * 4;
    PpuEnsureMargin(ppu, ex + 64);
    ppu->marginTile = &OverworldMarginTile;
    ppu->objViewOnly = true;  // overworld sprites past the view stay hidden, as on the SNES
    ppu->boundLeft = ppu->boundTop = -30000;
    ppu->boundRight = ppu->boundBottom = 30000;
    *rows_after = ey;
    return ey;
  }
  int cx = (int16)mirror_current_layer1_xpos, cy = (int16)mirror_current_layer1_ypos;
  CoopView view = {cx, cy};
  if (net_active && Coop_Active() && !IsScene()) view = Coop_View(net_guest);
  int dx = view.x - cx, dy = view.y - cy;
  if (net_active && Coop_Active() && getenv("SMW_PROBE_SCROLL"))
    fprintf(stderr, "seat f=%d cam=%d,%d shared=%d,%d margins=%d,%d\n", snes_frame_counter, view.x, view.y,
            cx, cy, SmwSpriteMarginLeft(), SmwSpriteMarginRight());
  SmwPicture pic = ComputePicture(ex, ey, view.x, view.y);
  g_drawn_pic = pic;
  ppu->extended = true;
  ppu->extraLeftCur = ppu->extraLeftRight = (uint16)pic.left;
  ppu->extraRightCur = (uint16)pic.right;
  ppu->marginRows = ey;
  // The caller points renderBuffer at the view's corner in a symmetric picture; move it
  // to the left edge of the view's first row in this picture.
  ppu->renderBuffer += (ptrdiff_t)(pic.top - ey) * ppu->renderPitch - ex * 4;
  ppu->marginTile = &SmwMarginTile;
  PpuEnsureMargin(ppu, IntMax(pic.left, pic.right) + 64);
  SetupLayerSources(ppu);
  SetObjHints(ppu);
  if (IsScene())
    PlaceSceneTiles(ppu);
  SetParallaxShift(ppu, &pic, ex, ey);
  if (dx || dy) ShiftToSeat(ppu, dx, dy);
  if (getenv("SMW_PROBE_SCROLL"))
    fprintf(stderr, "scroll p=%d,%d f=%d gm=%02x lm=%02x l1=%d,%d l2=%d,%d set=%d,%d pic L%d T%d shift=%d,%d hs=%d,%d l3=%d,%d hs3=%d set3=%02x noscroll3=%d tm=%02x/%02x xl=%d\n",
            player_xpos, player_ypos, snes_frame_counter, misc_game_mode, misc_level_mode_setting, mirror_current_layer1_xpos,
            mirror_current_layer1_ypos, mirror_current_layer2_xpos, mirror_current_layer2_ypos,
            flag_layer2_horiz_scroll_level_setting, flag_layer2_vert_scroll_level_setting, pic.left, pic.top,
            ppu->layerShiftX[1], ppu->layerShiftY[1], ppu->hScroll[1], ppu->vScroll[1], mirror_layer3_xpos,
            mirror_layer3_ypos, ppu->hScroll[2], misc_level_layer3_settings, flag_disable_layer3_scroll,
            ppu->screenEnabled[0], ppu->screenEnabled[1], ppu->extraLeftCur);
  if (getenv("SMW_PROBE_SCROLL")) {
    for (int k = 0; k < 10; k++)
      if (ext_spr_spriteid[k])
        fprintf(stderr, "ext f=%d k=%d id=%d x=%d rel=%d pow=%d\n", snes_frame_counter, k, ext_spr_spriteid[k],
                PAIR16(ext_spr_xpos_hi[k], ext_spr_xpos_lo[k]),
                (int16)(PAIR16(ext_spr_xpos_hi[k], ext_spr_xpos_lo[k]) - mirror_current_layer1_xpos),
                player_current_power_up);
  }

  HudGroupPlace hud[kHudGroup_Count];
  ScreenShape_PlanHud(kStatusBarGroups, kHudGroup_Count, pic.left, pic.right, kStatusBarInset, hud);
  for (int i = 0; i < kHudGroup_Count; i++)
    ppu->hudGroups[i] = (PpuHudGroup){ hud[i].x0, hud[i].x1, hud[i].shift };
  ppu->hudGroupCount = g_screen_kind == kSmwScreen_Level ? kHudGroup_Count : 0;
  if (g_screen_kind == kSmwScreen_TitleLevel) {
    // The logo, copyright lines and menus (BG3) keep the native frame, centred in the
    // picture: one group, moved by half the difference of the margins.
    ppu->hudGroups[0] = (PpuHudGroup){ 0, kScreenShapeNativeWidth, ScreenShape_CentreOffset(pic.left, pic.right) };
    ppu->hudGroupCount = 1;
    PlaceTitleFrameTiles(ppu, &pic);
  }
  // The item box's item is OAM entry 56 at (120, 15) (UpdateStatusBarCounters_DrawItemBoxItem);
  // it moves with the item box.
  const OamEnt *item = get_OamEnt(oam_buf, 0xe0);
  if (player_current_item_box && item->xpos == 120 && item->ypos == 15) {
    // Decode it as the HUD item it is, then move it with the box: across with the docked
    // centre group, and up with the status bar rows.
    ppu->objHintX[56] = 120;
    ppu->objHintY[56] = 15;
    ppu->objOffsetX[56] = hud[kHudGroup_Centre].shift;
    ppu->objOffsetY[56] = -pic.top;
  }

  const LayerSource *l1 = &g_layer[0];
  if (l1->kind == kLayer_Level && !IsScene()) {
    int full_x = ppu->hScroll[0] + l1->hi_x + dx;
    int full_y = ppu->vScroll[0] + l1->hi_y + dy;
    ppu->boundLeft = ClampI16(-full_x);
    ppu->boundRight = ClampI16(l1->cols * 16 - full_x);
    ppu->boundTop = ClampI16(-full_y);
    ppu->boundBottom = ClampI16(l1->rows * 16 - full_y);
  } else {
    ppu->boundLeft = ppu->boundTop = -30000;
    ppu->boundRight = ppu->boundBottom = 30000;
  }
  if (getenv("SMW_PROBE_BOUNDS") && snes_frame_counter % 30 == 0)
    fprintf(stderr, "bounds f=%d gm=%02x kind=%d lm=%d layout=%d last=%d,%d scr=%d l1=%d/%dx%d l2=%d/%dx%d pic L%d R%d T%d B%d bnd %d..%d %d..%d cam=%d,%d\n",
            snes_frame_counter, misc_game_mode, g_screen_kind, misc_level_mode_setting, misc_level_layout_flags,
            camera_last_screen_horiz, camera_last_screen_vert, misc_screens_in_lvl, g_layer[0].kind, g_layer[0].cols,
            g_layer[0].rows, g_layer[1].kind, g_layer[1].cols, g_layer[1].rows, pic.left, pic.right, pic.top,
            pic.bottom, ppu->boundLeft, ppu->boundRight, ppu->boundTop, ppu->boundBottom,
            mirror_current_layer1_xpos, mirror_current_layer1_ypos);
  MarginSelfCheck(ppu);
  ProbeOam(ppu, &pic);
  ProbePlayerTiles(ppu);
  *rows_after = pic.bottom;
  return pic.top;
}

// SMW_MARGIN_CHECK=1: each frame, compare the Map16 source with VRAM for every tile of the
// native view (where VRAM is fresh) and log the mismatch count per layer once a second.
// This checks the margin source in every level mode the run visits.
static void MarginSelfCheck(Ppu *ppu) {
  static int enabled = -1;
  static long checked[2], mismatched[2], level_end_frames;
  static int frames;
  if (enabled < 0)
    enabled = getenv("SMW_MARGIN_CHECK") != NULL;
  if (!enabled)
    return;
  // After the goal (timer_end_level runs) the game's own layer 1 VRAM stops following
  // its level data: a shifting pipe (sprite 49) keeps changing Map16 during the course
  // clear, and those tile changes do not reach VRAM. The ROM does the same (Original
  // mode's VRAM cross-check agrees), so VRAM there is not a reference for the margins.
  bool level_end = timer_end_level != 0;
  level_end_frames += level_end;
  for (int layer = 0; layer < 2 && !level_end; layer++) {
    if (g_layer[layer].kind == kLayer_Vram || !((ppu->screenEnabled[0] | ppu->screenEnabled[1]) & (1 << layer)))
      continue;
    // Skip the outer tile ring: the game streams those as the camera moves.
    for (int y = 1 + 16; y <= 224 - 16; y += 8) {
      for (int x = 16; x < 256 - 16; x += 8) {
        int wx = x + ppu->hScroll[layer], wy = y + ppu->vScroll[layer];
        int t = SmwMarginTile(ppu, layer, wx, wy);
        if (t < 0)
          continue;
        checked[layer]++;
        if ((uint16)t != PpuVramTileEntry(ppu, layer, wx, wy)) {
          mismatched[layer]++;
          // SMW_MARGIN_CHECK=2: also name each mismatched tile (view x, y; source; VRAM).
          if (getenv("SMW_MARGIN_CHECK")[0] == '2')
            fprintf(stderr, "margin-miss f=%d L%d view=%d,%d world=%d,%d map16=%04x vram=%04x\n", snes_frame_counter,
                    layer + 1, x, y, wx + g_layer[layer].hi_x, wy + g_layer[layer].hi_y, t,
                    PpuVramTileEntry(ppu, layer, wx, wy));
        }
      }
    }
  }
  if (++frames % 60 == 0) {
    fprintf(stderr, "margin-check mode=%d layout=%d L1 %ld/%ld L2(kind %d) %ld/%ld mismatched, %ld level-end frames skipped\n",
            misc_level_mode_setting, misc_level_layout_flags, mismatched[0], checked[0],
            g_layer[1].kind, mismatched[1], checked[1], level_end_frames);
  }
}

// ---------------------------------------------------------------------------------------
// Sprites in the picture. Spawn, erase and draw ranges move out with the picture's edges
// (the same offsets the game uses from the native view's edges). With no margin these
// return the upstream values, so Original, native screens and Mode 7 levels behave
// exactly as upstream.

int g_smw_slot_full_count;

// Latched once per frame, before the game runs it (SmwScreenShape_WantMineOnly), so a
// game mode change inside a frame cannot switch the sprite ranges halfway through.
static bool g_sprite_margins_live;

static bool SpriteMarginsLive(void) {
  return g_sprite_margins_live;
}

static int ActiveX(void) { return Net_Playing() ? net_extra_x : g_screen_extra_x; }
static int ActiveY(void) { return Net_Playing() ? net_extra_y : g_screen_extra_y; }

SmwPicture SmwSharedPicture(void) {
  SmwPicture none = { 0, 0, 0, 0 };
  return SpriteMarginsLive() ? ComputePicture(ActiveX(), ActiveY(), (int16)mirror_current_layer1_xpos,
                                             (int16)mirror_current_layer1_ypos) : none;
}

// Conservative union: each seat gets the negotiated maximum extent. Keep
// the shared camera inside, so movement boundaries never depend on this.
static SmwPicture SpritePicture(void) {
  SmwPicture p = SmwSharedPicture();
  if (!net_active || !Coop_Active() || !SpriteMarginsLive() || IsScene()) return p;
  for (int seat = 0; seat < 2; ++seat) {
    CoopView v = Coop_View(seat);
    SmwPicture q = ComputePicture(ActiveX(), ActiveY(), v.x, v.y);
    int dx = v.x - (int16)mirror_current_layer1_xpos;
    int dy = v.y - (int16)mirror_current_layer1_ypos;
    p.left = IntMax(p.left, q.left - dx);
    p.right = IntMax(p.right, q.right + dx);
    p.top = IntMax(p.top, q.top - dy);
    p.bottom = IntMax(p.bottom, q.bottom + dy);
  }
  return p;
}

int SmwSpriteMarginLeft(void) { return SpritePicture().left; }
int SmwSpriteMarginRight(void) { return SpritePicture().right; }
int SmwSpriteMarginTop(void) { return SpritePicture().top; }
int SmwSpriteMarginBottom(void) { return SpritePicture().bottom; }

uint16 SmwWidenOffscreenX(uint16 bound, bool left_side) {
  return left_side ? (uint16)(bound - SmwSpriteMarginLeft()) : (uint16)(bound + SmwSpriteMarginRight());
}

uint16 SmwWidenOffscreenY(uint16 bound, bool top_side) {
  return top_side ? (uint16)(bound - SmwSpriteMarginTop()) : (uint16)(bound + SmwSpriteMarginBottom());
}

uint16 SmwMarginSpawnX(uint16 rel) {
  int r = (int16)rel;
  if (r < 0)
    return (uint16)(r - SmwSpriteMarginLeft());
  if (r >= 0xf0)
    return (uint16)(r + SmwSpriteMarginRight());
  return rel;
}

// SMW_PROBE_DEMO=1: one line per frame of the title's attract demo (game mode 0x07) with
// the player's position and state, to compare demo runs line by line.
static void ProbeDemo(void) {
  static int enabled = -1;
  if (enabled < 0)
    enabled = getenv("SMW_PROBE_DEMO") != NULL;
  if (!enabled || misc_game_mode != 0x07)
    return;
  int live = 0;
  for (int k = 0; k < 12; k++)
    live += spr_current_status[k] != 0;
  fprintf(stderr, "demo f=%d x=%d y=%d xs=%d ys=%d st=%d pose=%d pow=%d air=%d cam=%d,%d spr=%d\n",
          snes_frame_counter, player_xpos, player_ypos, (int8)player_xspeed, (int8)player_yspeed,
          player_current_state, player_current_pose, player_current_power_up, player_in_air_flag,
          mirror_current_layer1_xpos, mirror_current_layer1_ypos, live);
}

bool SmwScreenShape_WantMineOnly(void) {
  ProbeDemo();
  // Called before every game logic step, drawn or not. The screen kind is latched here
  // too: Turbo, fast-forward and rewind run steps without drawing them, and the overworld
  // load (0x0C) lasts one step; latched only at draw time, its fade-in drew as a level
  // (no star border, a band of level tiles at the top).
  UpdateScreenKind();
  // Level game modes: load (0x11), prepare (0x12), fade in (0x13), play (0x14).
  bool level = misc_game_mode >= 0x11 && misc_game_mode <= 0x14;
  g_sprite_margins_live = (Net_Playing() || ActiveX() > 0 || ActiveY() > 0) &&
      level && !(misc_nmito_use_flag & 0x80);
  return Coop_Frame() || g_sprite_margins_live;
}

void SmwScreenShape_ProbeBg3(Ppu *ppu) {
  static int enabled = -1, frames;
  if (enabled < 0)
    enabled = getenv("SMW_PROBE_BG3") != NULL;
  if (!enabled || ++frames % 120)
    return;
  fprintf(stderr, "bg3-probe mode=%02x scroll=%d,%d bg3sc=%02x tm=%02x\n", misc_game_mode,
          ppu->hScroll[2], ppu->vScroll[2], ppu->bgXsc[2], ppu->screenEnabled[0]);
  for (int ty = 0; ty < 28; ty++) {
    char line[32 * 5 + 8];
    int n = 0;
    for (int tx = 0; tx < 32; tx++)
      n += snprintf(line + n, sizeof(line) - n, "%04x ", PpuVramTileEntry(ppu, 2, tx * 8 + ppu->hScroll[2], ty * 8 + ppu->vScroll[2]));
    fprintf(stderr, "bg3 %02d %s\n", ty, line);
  }
}

// Extended sprites (fireballs, hammers, baseballs...) draw while they are inside the
// picture instead of only on the native view's screen; the OAM X high bit carries the rest.
// With no margin this is upstream's rule: on screen means 0 <= X - camera < 256.
bool SmwPictureOamX(uint16 rel16, uint8 *oam_x, uint8 *hi_bit) {
  int rel = (int16)rel16;
  int l = SmwSpriteMarginLeft(), r = SmwSpriteMarginRight();
  if (rel < (l ? -l - 16 : 0) || rel >= 256 + r)
    return false;
  *oam_x = (uint8)rel;
  *hi_bit = rel < 0 || rel >= 256;
  return true;
}

bool SmwExtSpriteOamX(uint8 xlo, uint8 xhi, uint8 *oam_x, uint8 *hi_bit) {
  return SmwPictureOamX(PAIR16(xhi, xlo) - mirror_current_layer1_xpos, oam_x, hi_bit);
}

static struct {
  int stamp;           // snes_frame_counter when the game last computed the iris
  int cx, cy;          // centre: view X, and the HDMA row where the halves meet
  int16 top[256], bottom[256];  // half-width per distance from the centre row; -1: none
} g_iris = { -100 };

void SmwScreenShape_RecordIris(HdmaPtrs hptr, uint8 cx, uint8 cy) {
  g_iris.stamp = snes_frame_counter;
  g_iris.cx = cx;
  g_iris.cy = cy;
  for (int dy = 0; dy < 256; dy++) {
    g_iris.top[dy] = g_iris.bottom[dy] = -1;
    if (dy == 0 || dy >= timer_hdmawindow_scaling_factor)
      continue;  // outside the iris (the game writes an empty window there)
    PairU8 w = UpdateHDMAWindowBuffer_00CC14(0, hptr, (uint8)dy);
    g_iris.top[dy] = w.first;
    g_iris.bottom[dy] = hptr.r6 ? w.second : -1;
  }
}

// The title's circle opens to the native frame's far corner. On a wider canvas it opens
// about the picture's centre, where the logo is, scaled so it reaches the canvas's far
// corner as the game's reaches the native one: the demo starts with no black corners.
typedef struct IrisPlace {
  int cx, cy;  // centre: view X, and the HDMA row where the halves meet
  double s;    // scale from the game's circle to the drawn one
} IrisPlace;

static IrisPlace PlaceIris(const Ppu *ppu) {
  IrisPlace p = { g_iris.cx, g_iris.cy, 1.0 };
  if (g_screen_kind != kSmwScreen_TitleLevel)
    return p;
  const SmwPicture *pic = &g_drawn_pic;
  p.cx += ScreenShape_CentreOffset(pic->left, pic->right);
  p.cy += ScreenShape_CentreOffset(pic->top, pic->bottom);
  double gx = g_iris.cx, gy = g_iris.cy;
  double native = fmax(hypot(fmax(gx, 256 - gx), fmax(gy, 224 - gy)), 1);
  double wide = hypot(fmax(p.cx + pic->left, 256 + pic->right - p.cx), fmax(p.cy + pic->top, 224 + pic->bottom - p.cy));
  p.s = fmax(1.0, wide / native);
  return p;
}

static void IrisWindow(Ppu *ppu, int line) {
  IrisPlace ip = PlaceIris(ppu);
  int row = line - 1;  // HDMA row of this line (row 0 is line 1)
  bool above = row < ip.cy;
  int dy = (int)((above ? ip.cy - row : row - ip.cy + 1) / ip.s + 0.5);
  dy = IntMax(dy, 1);  // row distances start at 1 on both halves
  int w = dy < 256 ? (above ? g_iris.top[dy] : g_iris.bottom[dy]) : -1;
  if (w < 0) {
    ppu->w1WideL = 1, ppu->w1WideR = 0;  // empty, as the game's (255, 0)
  } else {
    w = (int)(w * ip.s + 0.5);
    ppu->w1WideL = (int16)(ip.cx - w);
    ppu->w1WideR = (int16)(ip.cx + w);
  }
  // SMW_PROBE_IRIS: on native lines the clamped wide window must equal the game's HDMA one.
  static int probe = -1;
  if (probe < 0)
    probe = getenv("SMW_PROBE_IRIS") != NULL;
  if (probe && g_screen_kind != kSmwScreen_TitleLevel && line >= 1 && line <= 224) {
    int l = IntMax(ppu->w1WideL, 0), r = IntMin(ppu->w1WideR, 255);
    bool empty = l > r, hw_empty = ppu->window1left > ppu->window1right;
    if (empty != hw_empty || (!empty && (l != ppu->window1left || r != ppu->window1right)))
      fprintf(stderr, "iris-mismatch f=%d line=%d wide=%d..%d hdma=%d..%d\n", snes_frame_counter, line,
              ppu->w1WideL, ppu->w1WideR, ppu->window1left, ppu->window1right);
    else if (line == 112)
      fprintf(stderr, "iris-ok f=%d scale=%d cx=%d cy=%d line112=%d..%d\n", snes_frame_counter,
              timer_hdmawindow_scaling_factor, g_iris.cx, g_iris.cy, ppu->w1WideL, ppu->w1WideR);
  }
}

void SmwMarginSetHi(uint8 *hi, uint8 lo, uint16 near) {
  if (!SpriteMarginsLive())
    return;
  int d = (int8)(uint8)(lo - (uint8)near);  // -128..127 from near, by the low bytes
  *hi = (uint8)((uint16)(near + d) >> 8);
}

void SmwScreenShape_LineWindow(Ppu *ppu, int line) {
  ppu->w1Wide = false;
  if (getenv("SMW_PROBE_WIN") && snes_frame_counter % 60 == 0 && (line % 16) == 0)
    fprintf(stderr, "win f=%d line=%d ext=%d w1=%d..%d w2=%d..%d wsel=%06x tmw=%02x/%02x cgw=%02x tm=%02x mode=%d\n", snes_frame_counter, line,
            ppu->extended, ppu->window1left, ppu->window1right, ppu->window2left, ppu->window2right, ppu->windowsel,
            ppu->screenWindowed[0], ppu->screenWindowed[1], ppu->cgwsel, ppu->screenEnabled[0], PPU_mode(ppu));
  if (!ppu->extended || ppu->objViewOnly)
    return;
  // The game ran this frame's logic just before this draw (snes_frame_counter moved on).
  if (g_iris.stamp + 1 == snes_frame_counter && (mirror_hdmaenable & 0x80)) {
    ppu->w1Wide = true;
    IrisWindow(ppu, line);
  } else if ((g_screen_kind == kSmwScreen_TitleLevel || IsScene()) && ppu->window1left <= ppu->window1right) {
    // On the title and in scenes a window 1 that reaches the native frame's edge (the opened circle, the
    // file select's full-width window) goes on to the canvas's edge: the SNES has no
    // pixels past its edge, so its window cannot say more.
    ppu->w1Wide = true;
    ppu->w1WideL = ppu->window1left == 0 ? -30000 : ppu->window1left;
    ppu->w1WideR = ppu->window1right == 255 ? 30000 : ppu->window1right;
  }
}
