// Layout of the options menu: see qol_menu_layout.h.
#include "qol_menu_layout.h"

static int Max(int a, int b) { return a > b ? a : b; }
static int Min(int a, int b) { return a < b ? a : b; }

MenuPlan Menu_Plan(int canvas_w, int canvas_h, int rows, int label_chars, int value_chars, int title_chars,
                   int note_chars) {
  MenuPlan p = { 0 };
  rows = Max(1, Min(rows, kMenuMaxRows));
  int avail_w = Max(kMenuGlyph * 4, canvas_w - 2 * kMenuMargin);
  int avail_h = Max(kMenuRowH * 6, canvas_h - 2 * kMenuMargin);
  int text_w = Max(title_chars, note_chars) * kMenuGlyph;
  // One row per setting when label and value fit side by side, else two.
  int one_line = kMenuCursorW + label_chars * kMenuGlyph + kMenuValueGap + value_chars * kMenuGlyph;
  int two_line = kMenuCursorW + Max(label_chars, value_chars) * kMenuGlyph;
  int need = Max(one_line, text_w) + 2 * kMenuPad;
  p.two_line = need > avail_w;
  if (p.two_line)
    need = Max(two_line, text_w) + 2 * kMenuPad;
  p.w = Min(need, avail_w);
  p.row_step = p.two_line ? 2 * kMenuRowH : kMenuRowH;
  // Rows: everything above and below the settings is fixed; the settings get the rest.
  int fixed = kMenuPad + kMenuRowH + kMenuSectionGap + kMenuSectionGap + 2 * kMenuRowH + kMenuPad;
  p.visible = Max(1, Min(rows, (avail_h - fixed) / p.row_step));
  p.h = fixed + p.visible * p.row_step;
  p.x = (canvas_w - p.w) / 2;
  p.y = (canvas_h - p.h) / 2;
  p.title_y = p.y + kMenuPad;
  p.rows_y = p.title_y + kMenuRowH + kMenuSectionGap;
  p.note_y = p.rows_y + p.visible * p.row_step + kMenuSectionGap;
  p.buttons_y = p.note_y + kMenuRowH;
  p.label_x = p.x + kMenuPad + kMenuCursorW;
  p.value_right = p.x + p.w - kMenuPad;
  int label_room = p.two_line ? p.w - 2 * kMenuPad - kMenuCursorW
                              : p.w - 2 * kMenuPad - kMenuCursorW - kMenuValueGap - value_chars * kMenuGlyph;
  p.label_chars = Max(1, label_room / kMenuGlyph);
  return p;
}

int Menu_FirstRow(const MenuPlan *p, int cursor, int rows, int prev_first) {
  int first = prev_first;
  if (cursor < first)
    first = cursor;
  if (cursor >= first + p->visible)
    first = cursor - p->visible + 1;
  int last_first = Max(0, rows - p->visible);
  return Max(0, Min(first, last_first));
}
