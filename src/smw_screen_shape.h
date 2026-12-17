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
bool SmwScreenShape_IsOverworld(void);

// Title and file select: BG3 (logo, menus) stays inside the native view on every line.
bool SmwScreenShape_Bg3AlwaysInView(void);
// Rows BG3 reads lower than the line it draws on an extended frame (centres the title's BG3).
int SmwScreenShape_Bg3RowOffset(void);

// Sets up the PPU for this frame. Returns the margin rows before the view and puts the
// rows after it in *rows_after (both 0 = native).
int SmwScreenShape_BeginFrame(Ppu *ppu, int *rows_after);

// SMW_PROBE_BG3=1: print the BG3 tilemap under the native view every 2 s (layout probe).
void SmwScreenShape_ProbeBg3(Ppu *ppu);

// Sprites in the picture (all 0 / unchanged = upstream behaviour).
extern int g_smw_slot_full_count;  // times a sprite found no free slot
typedef struct { int left, right, top, bottom; } SmwPicture;
SmwPicture SmwSharedPicture(void);
bool SmwLevelExtent(int *w, int *h);
int SmwSpriteMarginLeft(void);
int SmwSpriteMarginRight(void);
int SmwSpriteMarginTop(void);
int SmwSpriteMarginBottom(void);
uint16 SmwWidenOffscreenX(uint16 bound, bool left_side);
uint16 SmwWidenOffscreenY(uint16 bound, bool top_side);
uint16 SmwMarginSpawnX(uint16 rel);
// Sprites outside the normal sprite slots (extended, minor extended, bounce): whether a
// tile at X relative to the camera is inside the picture, and its OAM X and high bit.
// With no margin this is the game's own on-screen test (0 <= rel < 256).
bool SmwPictureOamX(uint16 rel, uint8 *oam_x, uint8 *hi_bit);
// While the sprite margins are live: *hi = the high byte that puts (hi, lo) nearest to
// `near`. Sparkles, glitter and egg shells spawn with low bytes only. No margin: no write.
void SmwMarginSetHi(uint8 *hi, uint8 lo, uint16 near);
bool SmwExtSpriteOamX(uint8 xlo, uint8 xhi, uint8 *oam_x, uint8 *hi_bit);

// The iris (goal, keyhole, entry): the game computes it into an 8-bit HDMA window table,
// clamped to the native view. RecordIris keeps its shape; LineWindow gives the PPU the
// same window, unclamped, for each canvas line of a wide frame.
struct HdmaPtrs;
void SmwScreenShape_RecordIris(struct HdmaPtrs hptr, uint8 cx, uint8 cy);
void SmwScreenShape_LineWindow(Ppu *ppu, int line);
// After a state restore (rewind, snapshot load): recompute the screen kind from the
// restored game mode at once, fades included, instead of at the next even mode.
void SmwScreenShape_Relatch(void);
// After a frame is drawn: the SMW_PROBE_GHOST report.
void SmwScreenShape_EndFrame(Ppu *ppu);
// Test aid, SMW_PROBE_GHOST_DUMP=DIR: when the old nearest-object decode would have put a
// tile elsewhere, g_ghost_dump_frame names the frame; the frontend then draws it again with
// g_ghost_old_decode set and saves both canvases (at most 6 frames per run).
extern int g_ghost_dump_frame;
extern bool g_ghost_old_decode;
// True while game logic must run only the C code (the ROM cross-check would undo the
// sprite changes): levels with margins.
bool SmwScreenShape_WantMineOnly(void);

#endif  // SMW_SMW_SCREEN_SHAPE_H_
