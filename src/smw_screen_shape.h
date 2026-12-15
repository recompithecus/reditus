#ifndef SMW_SMW_SCREEN_SHAPE_H_
#define SMW_SMW_SCREEN_SHAPE_H_

#include "types.h"
#include "snes/ppu.h"

// Margin columns and rows per side that the frontend asks for this frame (0 = native).
extern int g_screen_extra_x, g_screen_extra_y;

// SMW has no margin cap. The old 128-column cap came from OAM's 9-bit X; the game side
// now decodes every sprite tile's real position (SetObjHints), background margins come
// from Map16 at any width, and the line buffers, canvas and texture grow with the window.
// What still grows with the margin is play, not the picture: more sprites stay alive in
// the 12 slots (g_smw_slot_full_count counts spawn failures).
enum { kSmwScreenShapeNoCap = 1 << 16 };

bool SmwScreenShape_WantMargins(Ppu *ppu);

// Title and file select: BG3 (logo, menus) stays inside the native view on every line.
bool SmwScreenShape_Bg3AlwaysInView(void);

// Sets up the PPU for this frame. Returns the margin rows before the view and puts the
// rows after it in *rows_after (both 0 = native).
int SmwScreenShape_BeginFrame(Ppu *ppu, int *rows_after);

// SMW_PROBE_BG3=1: print the BG3 tilemap under the native view every 2 s (layout probe).
void SmwScreenShape_ProbeBg3(Ppu *ppu);

// Sprites in the picture (all 0 / unchanged = upstream behaviour).
extern int g_smw_slot_full_count;  // times a sprite found no free slot
int SmwSpriteMarginLeft(void);
int SmwSpriteMarginRight(void);
int SmwSpriteMarginTop(void);
int SmwSpriteMarginBottom(void);
uint16 SmwWidenOffscreenX(uint16 bound, bool left_side);
uint16 SmwWidenOffscreenY(uint16 bound, bool top_side);
uint16 SmwMarginSpawnX(uint16 rel);
// True while game logic must run only the C code (the ROM cross-check would undo the
// sprite changes): levels with margins.
bool SmwScreenShape_WantMineOnly(void);

#endif  // SMW_SMW_SCREEN_SHAPE_H_
