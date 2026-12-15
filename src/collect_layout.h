#ifndef SMW_COLLECT_LAYOUT_H_
#define SMW_COLLECT_LAYOUT_H_

// Layout of the collectibles overlays as pure functions of the canvas size (game pixels
// at the native scale k). No game state: the game hook, the tests and the offline render
// call the same functions.

#include <stdbool.h>

enum {
  kCollectGlyph = 8,          // the game's BG3 font: 8x8 tiles
  kCollectRowH = 10,          // checklist row: one glyph and a 2 px gap
  kCollectNameTiles = 19,     // a level name (Lunar Magic: 19 tiles)
  kCollectPips = 5,           // coin pips per level
  kCollectMarkCols = 5,       // exit, secret exit, moon, 1-up checkpoints, perfect
  kCollectGap = 8,            // between a row's parts
  kCollectColGap = 16,        // between checklist columns
  kCollectMargin = 8,         // canvas edge to the panel's content
  kCollectHeaderRows = 2,     // title row and column labels
  // A row: name, gap, pips, gap, marks.
  kCollectRowW = kCollectNameTiles * kCollectGlyph + kCollectGap + kCollectPips * kCollectGlyph + kCollectGap +
                 kCollectMarkCols * kCollectGlyph,
  kCollectMaxCols = 8,
};

// The checklist: columns of rows inside the canvas, the header above them.
typedef struct ChecklistPlan {
  int cols;            // columns of rows side by side (>= 1)
  int rows;            // rows per column (>= 1)
  int x0[kCollectMaxCols];  // each column's left edge
  int y0;              // first row's top
  int header_y;        // title row top; column labels at header_y + kCollectRowH
  int name_tiles;      // name tiles shown (19 unless the canvas is narrower than a row)
  int row_w;           // width of one row with name_tiles
  int page;            // rows on one screen (cols * rows)
} ChecklistPlan;

ChecklistPlan Collect_PlanChecklist(int canvas_w, int canvas_h);

// First item to show so that `cursor` is on screen, moving by whole pages.
int Collect_ChecklistFirst(const ChecklistPlan *p, int cursor, int count);

// Overworld banner: the game's own banner (Mario's icon, his lives, the level name) is
// one block banner_w px wide; the marks (coin pips and the perfect star) are marks_w px.
// The plan centres them on the picture (the overworld's native view sits in its middle,
// so this is also centred on the map). When block, gap and marks do not fit in the
// picture they split: the block stays centred and the marks go on the row above the
// name, ending where the name ends (that row holds only the border). Positions are
// picture x; rows are BG3 tile rows of the native view.
enum {
  kCollectBannerGap = 8,     // between the name and the marks
  kCollectBannerEdge = 4,    // the line keeps this far from the picture's edges
  kCollectBannerRow = 4,     // the game's banner row
};
typedef struct BannerPlan {
  int block_x;          // the banner block's left edge
  int marks_x, marks_row;
  bool split;           // the marks sit on the row above
} BannerPlan;
BannerPlan Collect_PlanBanner(int picture_w, int banner_w, int marks_w);

#endif  // SMW_COLLECT_LAYOUT_H_
