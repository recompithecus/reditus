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

BannerPlan Collect_PlanBanner(int picture_w, int banner_w, int marks_w) {
  BannerPlan b;
  int line = banner_w + (marks_w > 0 ? kCollectBannerGap + marks_w : 0);
  b.split = line > picture_w - 2 * kCollectBannerEdge;
  if (!b.split) {
    b.block_x = (picture_w - line) / 2;
    b.marks_x = b.block_x + banner_w + kCollectBannerGap;
    b.marks_row = kCollectBannerRow;
  } else {
    b.block_x = (picture_w - banner_w) / 2;
    b.marks_x = MaxI(0, b.block_x + banner_w - marks_w);
    b.marks_row = kCollectBannerRow - 1;
  }
  return b;
}
