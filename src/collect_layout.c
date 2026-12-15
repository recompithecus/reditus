#include "collect_layout.h"

static int MinI(int a, int b) { return a < b ? a : b; }
static int MaxI(int a, int b) { return a > b ? a : b; }

ChecklistPlan Collect_PlanChecklist(int canvas_w, int canvas_h) {
  ChecklistPlan p = { 0 };
  int usable = canvas_w - 2 * kCollectMargin;
  if (usable >= kCollectRowW) {
    p.name_tiles = kCollectNameTiles;
    p.row_w = kCollectRowW;
    p.cols = MinI(kCollectMaxCols, MaxI(1, 1 + (usable - kCollectRowW) / (kCollectRowW + kCollectColGap)));
  } else {
    // Narrower than one row: the name gives up tiles, the pips and marks keep their size.
    int short_by = (kCollectRowW - usable + kCollectGlyph - 1) / kCollectGlyph;
    p.name_tiles = MaxI(4, kCollectNameTiles - short_by);
    p.row_w = kCollectRowW - (kCollectNameTiles - p.name_tiles) * kCollectGlyph;
    p.cols = 1;
  }
  int total = p.cols * p.row_w + (p.cols - 1) * kCollectColGap;
  int left = MaxI(0, (canvas_w - total) / 2);
  for (int c = 0; c < p.cols; c++)
    p.x0[c] = left + c * (p.row_w + kCollectColGap);
  p.header_y = kCollectMargin;
  p.y0 = kCollectMargin + kCollectHeaderRows * kCollectRowH + kCollectRowH / 2;
  p.rows = MaxI(1, (canvas_h - p.y0 - kCollectMargin) / kCollectRowH);
  p.page = p.cols * p.rows;
  return p;
}

int Collect_ChecklistFirst(const ChecklistPlan *p, int cursor, int count) {
  if (count <= 0 || p->page <= 0)
    return 0;
  cursor = MaxI(0, MinI(cursor, count - 1));
  return cursor / p->page * p->page;
}

BannerPlace Collect_PlaceBanner(int name_end_col, int name_row, int tiles, int right_limit_col) {
  BannerPlace b;
  if (name_end_col + 1 + tiles <= right_limit_col) {
    b.col = name_end_col + 1;
    b.row = name_row;
  } else {
    b.col = MaxI(0, name_end_col - tiles);
    b.row = name_row - 1;
  }
  return b;
}
