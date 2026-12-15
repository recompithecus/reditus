#ifndef SMW_SMW_SCREEN_SHAPE_H_
#define SMW_SMW_SCREEN_SHAPE_H_

#include "types.h"
#include "snes/ppu.h"

// Margin columns and rows per side that the frontend asks for this frame (0 = native).
extern int g_screen_extra_x, g_screen_extra_y;

// Margin caps per side for SMW. X: OAM X is 9 bits, so 256..383 is the right margin and
// 384..511 the left one (128 each). Y: background rows come from Map16; 64 bounds the
// line buffers. Sprites only reach 16 rows into the vertical margins (OAM Y is 8 bits).
enum {
  kSmwScreenShapeCapX = 128,
  kSmwScreenShapeCapY = 64,
};

bool SmwScreenShape_WantMargins(Ppu *ppu);

// Sets up the PPU for this frame. Returns the margin rows per side to draw (0 = native).
int SmwScreenShape_BeginFrame(Ppu *ppu);

// SMW_PROBE_BG3=1: print the BG3 tilemap under the native view every 2 s (layout probe).
void SmwScreenShape_ProbeBg3(Ppu *ppu);

// Sprites in the margins (0 = upstream behaviour).
extern int g_smw_slot_full_count;  // times a sprite found no free slot
int SmwSpriteMarginX(void);
int SmwSpriteMarginY(void);
uint16 SmwWidenOffscreenBound(uint16 bound, bool lower_side, int m);
uint16 SmwMarginSpawnX(uint16 rel);
int SmwSpriteDrawWiden(void);

#endif  // SMW_SMW_SCREEN_SHAPE_H_
