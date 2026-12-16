#ifndef SMW_QOL_MENU_LAYOUT_H_
#define SMW_QOL_MENU_LAYOUT_H_

// Layout of the options menu as a pure function of the canvas (game pixels at the
// picture's integer scale k) and the menu's content. The game hook, the tests and the
// offline render (tests/qol_menu_render.c) call the same function.
//
// The menu is the game's message box: a black window centred in the picture, at most
// 40 tiles wide (the game's own boxes are no wider, and label and value stay close), the
// game's 8x8 font, one row per setting with the red triangle cursor in front. From the top:
// the page title row (with the L and R marks that change page), a gap, the setting rows,
// a gap, two note rows (what the selected setting does, wrapped at word ends, or when it
// applies), the button row. Values sit in one column after the labels.
//
// Width, in order of preference: the full labels and the value on one row; the short
// labels (the registry's narrow forms) and the value on one row; two rows per setting
// (the short label, then the value set right under it) with the cursor between the two.
// When the canvas is too short for every row, the rows scroll so the cursor's row shows,
// and small marks above and below say more rows are there. Nothing is cut at any canvas
// the screen shapes give (256 px and up; tests check it).

#include <stdbool.h>

enum {
  kMenuGlyph = 8,
  kMenuRowH = 10,          // a row: one glyph and a 2 px gap
  kMenuPad = 8,            // window edge to text
  kMenuCursorW = 12,       // the cursor's column before the labels
  kMenuValueGap = 16,      // label column to value column (two glyphs)
  kMenuPairGap = 4,        // between two-row settings
  kMenuMargin = 8,         // canvas edge to window
  kMenuSectionGap = 4,     // title to rows, rows to note
  kMenuMaxW = 40 * 8,      // the game's message box width
  kMenuNoteRows = 2,
  kMenuMaxRows = 32,
  kMenuTitleChars = 16,    // "L  TWO PLAYER  R", "A CHANGE  B BACK"
  kMenuNoteChars = 25,     // a note row: "APPLIES AT THE NEXT START" and every wrapped note row
};

typedef struct MenuContent {
  int rows;                // settings on the longest page
  int label_chars;         // longest full label, any page
  int short_chars;         // longest short label, any page
  int value_chars;         // longest value, any page
  int title_chars;         // title and button rows
  int note_chars;          // the longest word-wrapped note line the menu must show whole
} MenuContent;

typedef struct MenuPlan {
  int x, y, w, h;          // the window
  int title_y;             // title row top
  int rows_y;              // first setting row top
  int row_step;            // px from one setting to the next (one or two rows)
  bool short_labels;       // the registry's short labels
  bool two_line;           // label row, then value row
  int visible;             // settings shown at once
  int label_x, value_right;  // label start; two-line values end here (right aligned)
  int label_chars;         // label glyphs that fit
  int note_y, buttons_y;   // first note row, button row
  int note_chars;          // glyphs per note row
} MenuPlan;

MenuPlan Menu_Plan(int canvas_w, int canvas_h, const MenuContent *c);

// One-line values: the column after a page's labels (page_label_chars: its longest label as
// shown), left aligned.
int Menu_ValueX(const MenuPlan *p, int page_label_chars);

// First setting row to show so that `cursor` is in view, given the last first row
// (scrolls by as little as it can).
int Menu_FirstRow(const MenuPlan *p, int cursor, int rows, int prev_first);

// Splits text at spaces into rows of at most `chars` glyphs (a word longer than a row is
// cut). Returns the rows used, at most kMenuNoteRows; *whole is false when text was left
// over.
int Menu_WrapNote(const char *text, int chars, char out[kMenuNoteRows][48], bool *whole);

#endif  // SMW_QOL_MENU_LAYOUT_H_
