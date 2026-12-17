#ifndef PPU_H
#define PPU_H

#include "../types.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#include "saveload.h"

typedef struct Ppu Ppu;

typedef struct BgLayer {
  uint16_t xhScroll;
  uint16_t xvScroll;
  bool xtilemapWider;
  bool xtilemapHigher;
  uint16_t xtilemapAdr;
  uint16_t xtileAdr;
  bool xxbigTiles;
  bool xxmosaicEnabled;
} BgLayer;

enum {
  kPpuXPixels = 256,
};

typedef uint16_t PpuZbufType;

typedef struct PpuPixelPrioBufs {
  // This holds the prio in the upper 8 bits and the color in the lower 8 bits.
  // Line x is data[x + bufOffset]; the buffers grow with the margins (PpuEnsureMargin).
  PpuZbufType *data;
  uint32_t size;
} PpuPixelPrioBufs;

// Supplies BG tile entries for margin pixels (outside the native 256x224 view).
// wx, wy are the layer's PPU-space pixel coordinates (screen + scroll, unmasked).
// Returns a tilemap entry, kPpuMarginTile_Vram to read VRAM as usual, or
// kPpuMarginTile_Empty for a transparent tile.
enum {
  kPpuMarginTile_Vram = -1,
  kPpuMarginTile_Empty = -2,
};
typedef int PpuMarginTileFunc(Ppu *ppu, int layer, int wx, int wy);

enum { kPpuNoObjHint = -32768 };

// A run of BG3 status bar columns [x0, x1) drawn `shift` pixels away (docked HUD).
typedef struct PpuHudGroup {
  int16_t x0, x1, shift;
} PpuHudGroup;

enum {
  kPpuRenderFlags_NewRenderer = 1,
  // Render mode7 upsampled by 4x4
  kPpuRenderFlags_4x4Mode7 = 2,
  // Use 240 height instead of 224
  kPpuRenderFlags_Height240 = 4,
  // Disable sprite render limits
  kPpuRenderFlags_NoSpriteLimits = 8,
};

typedef struct Layer {
  bool xmainScreenEnabled;
  bool xsubScreenEnabled;
  bool xmainScreenWindowed;
  bool xsubScreenWindowed;
} Layer;

typedef struct WindowLayer {
  bool xwindow1enabled;
  bool xwindow2enabled;
  bool xwindow1inversed;
  bool xwindow2inversed;
  uint8_t xmaskLogic;
} WindowLayer;

#define PPU_SAVESTATE_REGS_SIZE 0x40
#define PPU_SAVESTATE_MEM_SIZE 0x10420

struct Ppu {
  // Snes registers. Saved to snapshot. Need to be stable
  // -- START OF SNAPSHOT, 0x40 bytes
  uint8 inidisp;
  uint8 obsel;
  uint8 oamaddl;
  uint8 oamaddh;
  uint8 bgmode;
  uint8 mosaic;
  uint8 bgXsc[4];
  uint16 bgTileAdr;
  uint8 m7sel;
  uint8 setini;
  uint16 hScroll[4];
  uint16 vScroll[4];
  int16_t m7matrix[8]; // a, b, c, d, x, y, h, v
  uint16 fixedColor;
  uint32 windowsel;
  uint8 window1left;
  uint8 window1right;
  uint8 window2left;
  uint8 window2right;
  uint16 wbgobjlog;
  uint8 screenEnabled[2];
  uint8 screenWindowed[2];
  uint8 cgadsub;
  uint8 cgwsel;
  // -- END OF SNAPSHOT

  // vram access
  uint16_t vramPointer;
  bool vramIncrementOnHigh;
  uint8_t vramRemapMode;
  uint8_t vramIncrement;
  uint16_t vramReadBuffer;
  // cgram access
  uint8_t cgramPointer;
  bool cgramSecondWrite;
  uint8_t cgramBuffer;
  // oam access
  uint8_t oamAdr;
  bool oamInHigh;
  bool oamSecondWrite;
  uint8_t oamBuffer;
  bool timeOver;
  bool rangeOver;
  uint8_t scrollPrev;
  uint8_t scrollPrev2;
  uint8_t mosaicStartLine;
  uint8_t m7prev;
  // mode 7 internal
  int32_t m7startX;
  int32_t m7startY;
  // settings
  bool evenFrame;
  bool frameOverscan; // if we are overscanning this frame (determined at 0,225)
  bool frameInterlace; // if we are interlacing this frame (determined at start vblank)
  // latching
  uint16_t hCount;
  uint16_t vCount;
  bool hCountSecond;
  bool vCountSecond;
  bool countersLatched;
  // pixel buffer (xbgr)
  // times 2 for even and odd frame

  uint16_t extraLeftCur, extraRightCur, extraLeftRight;
  // Screen shape (wide/tall canvas). extraLeftCur columns and marginRows rows per side.
  bool extended;             // margins are live this frame
  bool bg3ClipToView;        // BG3 stays inside 0..255 (status bar lines)
  int16_t marginRows;
  int16_t bg3LineOffset;     // BG3 reads this many rows lower (moves the status bar up)
  // Canvas pixels outside [boundLeft, boundRight) x [boundTop, boundBottom) (x canvas,
  // y 1-based line) are past the level and go black, except status bar BG3 pixels.
  int16_t boundLeft, boundRight, boundTop, boundBottom;
  PpuMarginTileFunc *marginTile;
  // Per OAM entry, the tile's real position relative to the view, decoded by the game
  // from the object that wrote it (kPpuNoObjHint when it has none: then the tile is drawn
  // only inside the native view). This lifts OAM's 512 px X range.
  int16_t objHintX[128], objHintY[128];
  int16_t objOffsetX[128], objOffsetY[128];  // moves an OAM entry (the item box item with the docked HUD)
  // Probe record (SMW_PROBE_GHOST): the canvas X each OAM entry was drawn at this frame
  // (kPpuNoObjHint: not drawn) and whether a later line drew it at another X.
  int16_t objDrawnX[128];
  bool objDrawnTwice[128];
  // Window 1 for this line given by the game in canvas pixels (the iris across a wide
  // picture); used instead of the 8-bit window1left/right while w1Wide is set.
  bool w1Wide;
  int16_t w1WideL, w1WideR;
  PpuHudGroup hudGroups[4];
  uint8_t hudGroupCount;
  bool objViewOnly;  // sprites stay inside the native view (overworld)
  // Extra scroll per BG layer on an extended frame (parallax during the picture's slide),
  // and layers whose tiles all come from marginTile (their view is shifted off VRAM).
  int16_t layerShiftX[3], layerShiftY[3];
  uint8_t layerAllMargin;
  uint8_t lastMosaicModulo;
  uint8_t lastBrightnessMult;
  bool lineHasSprites;
  PpuPixelPrioBufs bgBuffers[2];
  PpuPixelPrioBufs objBuffer;
  // OAM entry (0..127) of each objBuffer pixel this line (motion interpolation); same
  // size and offset as objBuffer.
  uint8_t *objIndex;
  int32_t bufOffset;  // line buffers hold x from -bufOffset to 256 + bufOffset
  uint32_t renderPitch;
  uint8_t *renderBuffer;
  uint8_t brightnessMult[32 + 31];
  uint8_t brightnessMultHalf[32 * 2];
  uint8_t mosaicModulo[kPpuXPixels];

  void *pad2;

  // -- START OF SNAPSHOT, 0x10420 bytes
  uint16_t cgram[0x100];
  uint16_t oam[0x100];
  uint8_t highOam[0x20];
  uint16_t vram[0x8000];
  // -- END OF SNAPSHOT


};

#define SPRITE_PRIO_TO_PRIO(prio, level6) (((prio) * 4 + 2) * 16 + 4 + (level6 ? 2 : 0))
#define SPRITE_PRIO_TO_PRIO_HI(prio) ((prio) * 4 + 2)

#define IS_SCREEN_ENABLED(ppu, sub, layer) (ppu->screenEnabled[sub] & (1 << layer))
#define IS_SCREEN_WINDOWED(ppu, sub, layer) (ppu->screenWindowed[sub] & (1 << layer))
#define GET_WINDOW_FLAGS(ppu, layer) (ppu->windowsel >> (layer * 4))

#define PPU_brightness(ppu) (ppu->inidisp & 0xf)
#define PPU_forcedBlank(ppu) (ppu->inidisp & 0x80)

#define PPU_objSize(ppu) (ppu->obsel >> 5)
#define PPU_objTileAdr1(ppu) ((ppu->obsel & 7) << 13)
#define PPU_objTileAdr2(ppu) (PPU_objTileAdr1(ppu) + (((ppu->obsel & 0x18) + 8) << 9))

#define PPU_objPriority(ppu) (ppu->oamaddh & 0x80)

#define PPU_mode(ppu) (ppu->bgmode & 7)
#define PPU_bg3priority(ppu) (ppu->bgmode & 0x8)
#define PPU_bigTiles(ppu, layer) (ppu->bgmode >> layer & 0x10)

#define PPU_mosaicEnabled(ppu, layer) (ppu->mosaic & (1 << layer))
#define PPU_mosaicSize(ppu) ((ppu->mosaic >> 4) + 1)

#define PPU_bgTilemapWider(ppu, layer) (ppu->bgXsc[layer] & 0x1)
#define PPU_bgTilemapHigher(ppu, layer) (ppu->bgXsc[layer] & 0x2)
#define PPU_bgTilemapAdr(ppu, layer) ((ppu->bgXsc[layer] & 0xfc) << 8)
#define PPU_bgTileAdr(ppu, layer) ((ppu->bgTileAdr >> (layer * 4) & 0xf) << 12)

#define PPU_m7xFlip(ppu) (ppu->m7sel & 0x1)
#define PPU_m7yFlip(ppu) (ppu->m7sel & 0x2)
#define PPU_m7charFill(ppu) (ppu->m7sel & 0x40)
#define PPU_m7largeField(ppu) (ppu->m7sel & 0x80)

#define PPU_directColor(ppu) ((ppu->cgwsel & 0x1) != 0)
#define PPU_addSubscreen(ppu) ((ppu->cgwsel & 0x2) != 0)
#define PPU_preventMathMode(ppu) (ppu->cgwsel >> 4 & 0x3)
#define PPU_clipMode(ppu) (ppu->cgwsel >> 6 & 0x3)

#define PPU_mathEnabled(ppu) (ppu->cgadsub & 0x3f)
#define PPU_halfColor(ppu) ((ppu->cgadsub & 0x40) != 0)
#define PPU_subtractColor(ppu) ((ppu->cgadsub & 0x80) != 0)

#define PPU_fixedColorR(ppu) (ppu->fixedColor & 0x1f)
#define PPU_fixedColorG(ppu) (ppu->fixedColor >> 5 & 0x1f)
#define PPU_fixedColorB(ppu) (ppu->fixedColor >> 10 & 0x1f)

#define PPU_interlace(ppu) ((ppu->setini & 0x1) != 0)
#define PPU_objInterlace(ppu) ((ppu->setini & 0x2) != 0)
#define PPU_overscan(ppu) ((ppu->setini & 0x4) != 0)
#define PPU_pseudoHires(ppu) ((ppu->setini & 0x8) != 0)
#define PPU_m7extBg(ppu) ((ppu->setini & 0x40) != 0)


enum {
  kWindow1Inversed = 1,
  kWindow1Enabled = 2,
  kWindow2Inversed = 4,
  kWindow2Enabled = 8,
};


Ppu* ppu_init(void);
void ppu_free(Ppu* ppu);
void ppu_copy(Ppu *ppu, Ppu *ppu_src);
void ppu_reset(Ppu* ppu);
bool ppu_checkOverscan(Ppu* ppu);
void ppu_handleVblank(Ppu* ppu);
void ppu_runLine(Ppu* ppu, int line);
// Draws a margin line (line < 1 or line > 224) of an extended frame.
void ppu_runExtraLine(Ppu *ppu, int line);
// Grows the line buffers to hold `margin` pixels on each side of the 256 px view.
void PpuEnsureMargin(Ppu *ppu, int margin);
// The BG tilemap entry VRAM holds at PPU-space pixel (wx, wy) of a layer.
uint16 PpuVramTileEntry(Ppu *ppu, int layer, int wx, int wy);
uint8_t ppu_read(Ppu* ppu, uint8_t adr);
void ppu_write(Ppu* ppu, uint8_t adr, uint8_t val);
void ppu_saveload(Ppu *ppu, SaveLoadInfo *sli);
void PpuBeginDrawing(Ppu *ppu, uint8_t *pixels, size_t pitch, uint32_t render_flags);

// When set, runs before (after = false) and after (after = true) each drawn line,
// margin lines included (motion interpolation: motion_ppu.h).
typedef void PpuLineHook(Ppu *ppu, int line, bool after);
extern PpuLineHook *g_ppu_line_hook;

int PpuGetCurrentRenderScale(Ppu *ppu, uint32_t render_flags);

#endif
