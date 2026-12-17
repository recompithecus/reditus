// Offline render of the options menu layout (layout.md "Offline render first"). For each
// window size and page: the screen shape's picture (grey), the menu window (black) as
// Menu_Plan places it, each glyph of the title, labels, values, note and button rows as a
// block (title white, labels white, values gold right-aligned, note grey, buttons blue),
// the cursor (red) on the second row, and scroll marks when rows are hidden. Writes
// OUTDIR/<size>-<page>.ppm.
//   cc -I. -o qol_menu_render tests/qol_menu_render.c src/qol_menu_layout.c src/settings_registry.c src/screen_shape.c
//   ./qol_menu_render OUTDIR
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "src/settings_registry.h"
#include "src/qol_menu_layout.h"
#include "src/screen_shape.h"

static unsigned char *g_img;
static int g_w, g_h, g_k, g_ox, g_oy;

static void Fill(int x0, int y0, int x1, int y1, int r, int g, int b) {
  for (int y = y0 < 0 ? 0 : y0; y < y1 && y < g_h; y++)
    for (int x = x0 < 0 ? 0 : x0; x < x1 && x < g_w; x++) {
      unsigned char *p = g_img + 3 * ((size_t)y * g_w + x);
      p[0] = r, p[1] = g, p[2] = b;
    }
}

static void Box(int x0, int y0, int x1, int y1, int r, int g, int b) {
  Fill(g_ox + x0 * g_k, g_oy + y0 * g_k, g_ox + x1 * g_k, g_oy + y1 * g_k, r, g, b);
}

// Each glyph as a 6x7 block inside its 8x8 cell; spaces stay empty.
static void Text(int x, int y, const char *s, int r, int g, int b) {
  for (; *s; s++, x += kMenuGlyph)
    if (*s != ' ')
      Box(x + 1, y, x + 7, y + 7, r, g, b);
}

static void Render(const char *dir, const char *name, int w, int h, int page) {
  ScreenShape s;
  ScreenShape_Solve(w, h, 4096, 4096, kScreenShape_Fill, &s);  // no column or row cap, as the game runs
  g_w = w, g_h = h, g_k = s.scale, g_ox = s.dst_x, g_oy = s.dst_y;
  g_img = calloc((size_t)w * h, 3);
  Box(0, 0, s.picture_width, s.picture_height, 70, 90, 110);
  const SettingDef *items[kSet_Count];
  int n = Settings_PageDefs(page, items, kSet_Count);
  MenuContent mc = { Settings_MaxRows(), 0, 0, 0, kMenuTitleChars, kMenuNoteChars };
  Settings_PageWidths(-1, &mc.label_chars, &mc.short_chars, &mc.value_chars);
  int pl, ps, pv;
  Settings_PageWidths(page, &pl, &ps, &pv);
  char title[40];
  snprintf(title, sizeof(title), "L  %s  R", Settings_PageName(page));
  MenuPlan p = Menu_Plan(s.picture_width, s.picture_height, &mc);
  int value_x = Menu_ValueX(&p, p.short_labels ? ps : pl);
  Box(p.x, p.y, p.x + p.w, p.y + p.h, 0, 0, 0);
  Text(p.x + (p.w - (int)strlen(title) * kMenuGlyph) / 2, p.title_y, title, 255, 255, 255);
  int cursor = 1, first = Menu_FirstRow(&p, cursor, n, 0);  // the page's rows in the window sized for the most
  for (int i = first; i < n && i < first + p.visible; i++) {
    int y = p.rows_y + (i - first) * p.row_step;
    char label[64], value[16];
    snprintf(label, sizeof(label), "%.*s", p.label_chars, Settings_Label(items[i], p.short_labels));
    Settings_FormatValue(items[i], items[i]->count ? items[i]->count - 1 : items[i]->max, value, sizeof(value));
    Text(p.label_x, y, label, 255, 255, 255);
    if (p.two_line)
      Text(p.value_right - (int)strlen(value) * kMenuGlyph, y + kMenuRowH, value, 248, 200, 40);
    else
      Text(value_x, y, value, 248, 200, 40);
    int cy = p.two_line ? y + kMenuRowH / 2 : y;
    if (i == cursor)
      Box(p.label_x - kMenuCursorW, cy, p.label_x - kMenuCursorW + 8, cy + 8, 230, 40, 30);
  }
  if (first > 0)
    Box(p.x + p.w / 2 - 4, p.rows_y - 3, p.x + p.w / 2 + 4, p.rows_y - 1, 255, 255, 255);
  if (first + p.visible < n)
    Box(p.x + p.w / 2 - 4, p.note_y - 3, p.x + p.w / 2 + 4, p.note_y - 1, 255, 255, 255);
  char rows[kMenuNoteRows][48];
  bool whole;
  int used = Menu_WrapNote(items[cursor]->note, p.note_chars, rows, &whole);
  for (int r = 0; r < used; r++)
    Text(p.x + kMenuPad, p.note_y + r * kMenuRowH, rows[r], 160, 160, 160);
  Text(p.x + kMenuPad, p.buttons_y, "A CHANGE  B BACK", 120, 160, 255);
  char path[512];
  snprintf(path, sizeof(path), "%s/%s-%d.ppm", dir, name, page);
  FILE *f = fopen(path, "wb");
  fprintf(f, "P6\n%d %d\n255\n", w, h);
  fwrite(g_img, 1, (size_t)w * h * 3, f);
  fclose(f);
  printf("%s %dx%d k=%d canvas %dx%d page %d: window %dx%d at %d,%d rows %d/%d %s %s labels, note %d/row\n",
         name, w, h, s.scale, s.picture_width, s.picture_height, page, p.w, p.h, p.x, p.y, p.visible, n,
         p.two_line ? "two-line" : "one-line", p.short_labels ? "short" : "full", p.note_chars);
  free(g_img);
}

int main(int argc, char **argv) {
  static const struct { const char *name; int w, h; } kSizes[] = {
    { "16x9", 1920, 1080 }, { "phone", 2688, 1216 }, { "4x3", 1600, 1200 }, { "handheld", 1240, 1080 },
    { "21x9", 2560, 1080 }, { "32x9", 5120, 1440 }, { "tiny", 640, 480 }, { "4k", 3840, 2160 },
    { "portrait", 1080, 1920 }, { "odd", 1337, 777 }, { "native", 256, 224 },
  };
  const char *dir = argc > 1 ? argv[1] : ".";
  for (size_t i = 0; i < sizeof(kSizes) / sizeof(kSizes[0]); i++)
    for (int page = 0; page < kSettingsPages; page++)
      Render(dir, kSizes[i].name, kSizes[i].w, kSizes[i].h, page);
  return 0;
}
