#ifndef SMW_QOL_MENU_LAYOUT_H_
#define SMW_QOL_MENU_LAYOUT_H_

// Layout of the options menu as a pure function of the canvas (game pixels at the
// picture's integer scale k) and the page's content. The game hook, the tests and the
// offline render (tests/qol_menu_render.c) call the same function.
//
// The menu is the game's message box: a black window centred in the picture, the game's
// 8x8 font, one row per setting with the red triangle cursor in front. From the top:
// the page title row (with the L and R marks that change page), a gap, the setting rows,
// a gap, the note row (what the selected setting does or when it applies), the button
// row. When the canvas is too short for every row, the rows scroll so the cursor's row
// shows, and small marks above and below say more rows are there. When it is too narrow
// for label and value on one row, each setting takes two rows (label, then the value
// set right). Nothing is ever cut: the window keeps a margin from the canvas edge and a
// label that cannot fit at all is the only thing that shortens (never with this font's
// labels at the smallest canvas, 256 px; tests check it).

#include <stdbool.h>

enum {
  kMenuGlyph = 8,
  kMenuRowH = 10,          // a row: one glyph and a 2 px gap
  kMenuPad = 8,            // window edge to text
  kMenuCursorW = 12,       // the cursor's column before the labels
  kMenuValueGap = 8,       // label to value
  kMenuMargin = 8,         // canvas edge to window
  kMenuSectionGap = 4,     // title to rows, rows to note
  kMenuMaxRows = 32,
};

typedef struct MenuPlan {
  int x, y, w, h;          // the window
  int title_y;             // title row top
  int rows_y;              // first setting row top
  int row_step;            // px from one setting to the next (one or two rows)
  bool two_line;           // label row, then value row
  int visible;             // settings shown at once
  int label_x, value_right;  // label start; values end here (right aligned)
  int label_chars;         // label glyphs that fit (>= the longest label when possible)
  int note_y, buttons_y;   // note row, button row
} MenuPlan;

// rows: the page's settings; label_chars / value_chars: the longest label and value on
// it (in glyphs); title_chars: the title row's length; note_chars: the longest note.
MenuPlan Menu_Plan(int canvas_w, int canvas_h, int rows, int label_chars, int value_chars, int title_chars,
                   int note_chars);

// First setting row to show so that `cursor` is in view, given the last first row
// (scrolls by as little as it can).
int Menu_FirstRow(const MenuPlan *p, int cursor, int rows, int prev_first);

#endif  // SMW_QOL_MENU_LAYOUT_H_
