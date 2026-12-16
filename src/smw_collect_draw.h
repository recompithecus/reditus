#ifndef SMW_SMW_COLLECT_DRAW_H_
#define SMW_SMW_COLLECT_DRAW_H_

// Drawing helpers shared by smw_collect_draw.c and smw_collect_list.c.

#include "types.h"
#include "collect.h"

struct Ppu;

typedef struct Canvas {
  uint8 *p;
  int pitch, w, h;
} Canvas;

enum {
  kGlyph_Normal = 0,
  kGlyph_Dim = 1,             // outline kept, body grey: a missing item
  // BG3 tiles of the game's font (the same in levels and on the overworld).
  kCollectTileCoin = 0x2e,    // status bar coin icon
  kCollectTileStar = 0x64,    // status bar bonus star
  kCollectTileTimes = 0x26,   // status bar "x"
  kCollectTileBlank = 0xfc,
  kCollectTileNameBase = 0x100,  // level names: 0x100 + name byte
  kCollectTileNameSpace = 0x1f,  // the name byte for a blank
  kCollectTileQuestion = 0x13d,  // the name font's "?"
};

extern uint16 g_collect_pal_coin[4], g_collect_pal_star[4], g_collect_pal_text[4];
extern bool g_collect_on_map[kCollectTranslevels];
extern int g_collect_banner_level;  // the level the overworld banner names, or -1

void Collect_DrawGlyph(Canvas *c, struct Ppu *ppu, int x, int y, int tile, const uint16 pal[4], int style, int bright);
// The same, blended at alpha/256 (a fade).
void Collect_DrawGlyphAlpha(Canvas *c, struct Ppu *ppu, int x, int y, int tile, const uint16 pal[4], int style,
                            int bright, int alpha);
void Collect_DimRect(Canvas *c, int x0, int y0, int x1, int y1, int mul);
void Collect_FillRect(Canvas *c, int x0, int y0, int x1, int y1, uint16 color, int alpha);
int Collect_CountHave(const CollectMarks *m);
int Collect_CountWidth(const CollectMarks *m);
int Collect_DrawCount(Canvas *c, struct Ppu *ppu, int x, int y, const CollectMarks *m, int bright);
void Collect_DrawPips(Canvas *c, struct Ppu *ppu, int x, int y, const CollectMarks *m, int slots, int bright);

void SmwCollect_DrawChecklist(struct Ppu *ppu, Canvas *c);
int SmwCollect_HudBottom(void);
// Layer 1's scroll in level pixels. The PPU's scroll registers keep 10 bits (they wrap
// at 1024); the camera ($1A/$1C) gives the rest.
int Collect_Layer1X(struct Ppu *ppu);
int Collect_Layer1Y(struct Ppu *ppu);
void SmwCollect_DrawBanner(Canvas *c, struct Ppu *ppu, int view_x, int view_y);
void Collect_Put(Canvas *c, int x, int y, uint32 rgb, int alpha);
uint32 Collect_ToRgb(uint16 c, int bright);

#endif  // SMW_SMW_COLLECT_DRAW_H_
