// Unit tests for the options menu's pure parts: src/qol_menu_layout.c, src/qol_menu_items.c
// and src/ini_rewrite.c. Build and run: make tests/qol_menu_test && ./tests/qol_menu_test
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "src/ini_rewrite.h"
#include "src/qol_menu_items.h"
#include "src/qol_menu_layout.h"

static int g_fail;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); g_fail++; } } while (0)

// Every label, value and note uses the game's font only.
static bool FontOk(const char *s) {
  for (; *s; s++)
    if (!((*s >= 'A' && *s <= 'Z') || (*s >= '0' && *s <= '9') || strchr(" .,-!", *s)))
      return false;
  return true;
}

static void TestItems(void) {
  int total = 0;
  for (int page = 0; page < kMenuPages; page++) {
    const MenuItem *items[kMI_Count];
    int n = Menu_PageItems(page, items, kMI_Count);
    CHECK(n > 0);
    total += n;
    for (int i = 0; i < n; i++) {
      CHECK(FontOk(items[i]->label) && FontOk(items[i]->note));
      CHECK(strlen(items[i]->note) <= 27 && strlen(items[i]->label) <= 20);
      for (int k = 0; k < items[i]->count; k++)
        CHECK(FontOk(items[i]->names[k]));
    }
    CHECK(FontOk(Menu_PageName(page)));
  }
  CHECK(total == kMI_Count);
  const MenuItem *crt = Menu_Item(kMI_Crt), *music = Menu_Item(kMI_MusicVolume);
  CHECK(Menu_Step(crt, 2, 1) == 0 && Menu_Step(crt, 0, -1) == 2);
  CHECK(Menu_Step(music, 100, 1) == 100 && Menu_Step(music, 0, -1) == 0 && Menu_Step(music, 73, 1) == 80);
  CHECK(Menu_Step(music, 73, -1) == 70);
  char v[16];
  Menu_FormatValue(crt, 1, v, sizeof(v));
  CHECK(!strcmp(v, "SCANLINES"));
  Menu_IniValue(crt, 1, v, sizeof(v));
  CHECK(!strcmp(v, "Scanlines"));
}

// At every canvas the solver can give (256-1024 wide, 224-1024 tall), every page fits:
// the window inside the canvas with its margin, every label whole, the cursor's row in view.
static void TestLayout(void) {
  for (int w = 256; w <= 1024; w += 7)
    for (int h = 224; h <= 1024; h += 11)
      for (int page = 0; page < kMenuPages; page++) {
        const MenuItem *items[kMI_Count];
        int n = Menu_PageItems(page, items, kMI_Count), lc, vc;
        Menu_PageWidths(page, &lc, &vc);
        MenuPlan p = Menu_Plan(w, h, n, lc, vc, 16, 27);
        CHECK(p.x >= kMenuMargin && p.y >= kMenuMargin && p.x + p.w <= w - kMenuMargin + 1 &&
              p.y + p.h <= h - kMenuMargin + 1);
        CHECK(p.label_chars >= lc);
        CHECK(p.visible >= 1 && p.visible <= n);
        CHECK(p.buttons_y + kMenuRowH <= p.y + p.h);
        for (int c = 0; c < n; c++) {
          int f = Menu_FirstRow(&p, c, n, 0);
          CHECK(c >= f && c < f + p.visible);
        }
        if (g_fail > 20)
          return;
      }
  // Wide enough: one row per setting; the native width with a long value (SCANLINES): two.
  int lc, vc;
  Menu_PageWidths(kMenuPagePicture, &lc, &vc);
  CHECK(!Menu_Plan(480, 270, 12, lc, vc, 16, 27).two_line);
  CHECK(Menu_Plan(256, 224, 12, lc, vc, 16, 27).two_line);
  Menu_PageWidths(kMenuPagePlay, &lc, &vc);
  CHECK(!Menu_Plan(256, 224, 10, lc, vc, 16, 27).two_line);
}

static void TestIni(void) {
  const char *in = "# top\r\n[Graphics]\r\n# shape\r\nScreenShape = Fill\r\n\r\n[Enhancements]\r\nRetry = Off\r\n"
                   "# Crt = Scanlines\r\n\r\n[KeyMap]\r\nControls = x\r\n";
  char *a = Ini_Set(in, "enhancements", "retry", "On");
  CHECK(a && strstr(a, "\r\nRetry = On\r\n") && strstr(a, "# Crt = Scanlines\r\n") && strstr(a, "# top\r\n"));
  char *b = Ini_Set(a, "Enhancements", "Crt", "Crt");  // the commented line stays; the key goes in
  CHECK(b && strstr(b, "# Crt = Scanlines\r\nCrt = Crt\r\n\r\n[KeyMap]"));
  char *c = Ini_Set(b, "Coop", "Enabled", "On");  // a new section at the end
  CHECK(c && strstr(c, "Controls = x\r\n\r\n[Coop]\r\nEnabled = On\r\n"));
  char *d = Ini_Set(c, "Graphics", "ScreenShape", "Original");
  CHECK(d && strstr(d, "ScreenShape = Original\r\n") && !strstr(d, "Fill"));
  CHECK(strlen(d) == strlen(c) + strlen("Original") - strlen("Fill"));
  char *e = Ini_Set("[A]\nk=1", "A", "j", "2");  // LF, no final line ending
  CHECK(e && !strcmp(e, "[A]\nk=1\nj = 2\n"));
  char *f = Ini_Set("[A]\nk  =  1\n", "a", "K", "5");  // the key part kept as written
  CHECK(f && !strcmp(f, "[A]\nk  =  5\n"));
  free(a), free(b), free(c), free(d), free(e), free(f);
}

int main(void) {
  TestItems();
  TestLayout();
  TestIni();
  printf("%s\n", g_fail ? "qol_menu_test: FAILED" : "qol_menu_test: ok");
  return g_fail != 0;
}
