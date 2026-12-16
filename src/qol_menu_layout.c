// Layout of the options menu: see qol_menu_layout.h.
#include "qol_menu_layout.h"

#include <string.h>

static int Max(int a, int b) { return a > b ? a : b; }
static int Min(int a, int b) { return a < b ? a : b; }

// Window width for a label column of `label` glyphs, without the canvas limit.
static int OneLineW(const MenuContent *c, int label) {
  int row = kMenuCursorW + label * kMenuGlyph + kMenuValueGap + c->value_chars * kMenuGlyph;
  return Max(row, Max(c->title_chars, c->note_chars) * kMenuGlyph) + 2 * kMenuPad;
}

MenuPlan Menu_Plan(int canvas_w, int canvas_h, const MenuContent *c) {
  MenuPlan p = { 0 };
  int rows = Max(1, Min(c->rows, kMenuMaxRows));
  int avail_w = Min(kMenuMaxW, Max(kMenuGlyph * 4, canvas_w - 2 * kMenuMargin));
  int avail_h = Max(kMenuRowH * 6, canvas_h - 2 * kMenuMargin);
  int label;
  if (OneLineW(c, c->label_chars) <= avail_w) {
    label = c->label_chars;
    p.w = OneLineW(c, label);
  } else if (OneLineW(c, c->short_chars) <= avail_w) {
    p.short_labels = true;
    label = c->short_chars;
    p.w = OneLineW(c, label);
  } else {
    p.short_labels = p.two_line = true;
    label = c->short_chars;
    int text = Max(Max(label, c->value_chars) * kMenuGlyph + kMenuCursorW,
                   Max(c->title_chars, c->note_chars) * kMenuGlyph);
    p.w = Min(text + 2 * kMenuPad, avail_w);
  }
  p.row_step = p.two_line ? 2 * kMenuRowH + kMenuPairGap : kMenuRowH;
  // Rows: everything above and below the settings is fixed; the settings get the rest.
  int fixed = kMenuPad + kMenuRowH + 2 * kMenuSectionGap + (kMenuNoteRows + 1) * kMenuRowH + kMenuPad;
  p.visible = Max(1, Min(rows, (avail_h - fixed + (p.two_line ? kMenuPairGap : 0)) / p.row_step));
  int rows_h = p.visible * p.row_step - (p.two_line ? kMenuPairGap : 0);
  p.h = fixed + rows_h;
  p.x = (canvas_w - p.w) / 2;
  p.y = (canvas_h - p.h) / 2;
  p.title_y = p.y + kMenuPad;
  p.rows_y = p.title_y + kMenuRowH + kMenuSectionGap;
  p.note_y = p.rows_y + rows_h + kMenuSectionGap;
  p.buttons_y = p.note_y + kMenuNoteRows * kMenuRowH;
  p.label_x = p.x + kMenuPad + kMenuCursorW;
  p.value_right = p.x + p.w - kMenuPad;
  int label_room = p.two_line ? p.w - 2 * kMenuPad - kMenuCursorW
                              : p.w - 2 * kMenuPad - kMenuCursorW - kMenuValueGap - c->value_chars * kMenuGlyph;
  p.label_chars = Max(1, label_room / kMenuGlyph);
  p.note_chars = Max(1, (p.w - 2 * kMenuPad) / kMenuGlyph);
  return p;
}

int Menu_ValueX(const MenuPlan *p, int page_label_chars) {
  return p->label_x + Min(page_label_chars, p->label_chars) * kMenuGlyph + kMenuValueGap;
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

int Menu_WrapNote(const char *text, int chars, char out[kMenuNoteRows][48], bool *whole) {
  chars = Max(1, Min(chars, 47));
  int row = 0;
  for (int i = 0; i < kMenuNoteRows; i++)
    out[i][0] = 0;
  while (*text == ' ')
    text++;
  while (*text && row < kMenuNoteRows) {
    int n = (int)strlen(text);
    int take = n;
    if (n > chars) {  // the last space that keeps the row within `chars`, else a hard cut
      take = chars;
      for (int k = chars; k > 0; k--)
        if (text[k] == ' ') {
          take = k;
          break;
        }
    }
    memcpy(out[row], text, (size_t)take);
    out[row][take] = 0;
    row++;
    text += take;
    while (*text == ' ')
      text++;
  }
  *whole = !*text;
  return row;
}
