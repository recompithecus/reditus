// Unit tests for the options menu's pure parts: src/qol_menu_layout.c, src/settings_registry.c
// and src/ini_rewrite.c. Build and run: make tests/qol_menu_test && ./tests/qol_menu_test
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "src/ini_rewrite.h"
#include "src/settings_registry.h"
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
  for (int page = 0; page < kSettingsPages; page++) {
    const SettingDef *items[kSet_Count];
    int n = Settings_PageDefs(page, items, kSet_Count);
    CHECK(n > 0);
    total += n;
    for (int i = 0; i < n; i++) {
      CHECK(FontOk(items[i]->label) && FontOk(items[i]->note) && FontOk(Settings_Label(items[i], true)));
      CHECK(strlen(items[i]->label) <= 20 && strlen(Settings_Label(items[i], true)) <= 14);
      // Every note fits the narrowest note rows: two rows, or one when the second says when
      // it applies (the collectibles may say so: they wait for the next start when all were
      // off at start).
      char rows[kMenuNoteRows][48];
      bool whole;
      int used = Menu_WrapNote(items[i]->note, kMenuNoteChars, rows, &whole);
      bool waits = items[i]->apply != kApplyNow || !strcmp(items[i]->section, "Collectibles");
      CHECK(whole && used <= (waits ? 1 : 2));
      if (!whole || used > (waits ? 1 : 2))
        printf("  note: %s\n", items[i]->note);
      for (int k = 0; k < items[i]->count; k++)
        CHECK(FontOk(items[i]->names[k]));
    }
    CHECK(FontOk(Settings_PageName(page)));
  }
  CHECK(total == kSet_Count);
  const SettingDef *crt = Settings_Def(kSet_Crt), *music = Settings_Def(kSet_MusicVolume);
  CHECK(Settings_Step(crt, 2, 1) == 0 && Settings_Step(crt, 0, -1) == 2);
  CHECK(Settings_Step(music, 100, 1) == 100 && Settings_Step(music, 0, -1) == 0 && Settings_Step(music, 73, 1) == 80);
  CHECK(Settings_Step(music, 73, -1) == 70);
  char v[16];
  Settings_FormatValue(crt, 1, v, sizeof(v));
  CHECK(!strcmp(v, "SCANLINES"));
  Settings_IniValue(crt, 1, v, sizeof(v));
  CHECK(!strcmp(v, "Scanlines"));
}

static MenuContent Content(int page) {
  MenuContent c = { 0, 0, 0, 0, kMenuTitleChars, kMenuNoteChars };
  Settings_PageWidths(page, &c.label_chars, &c.short_chars, &c.value_chars);
  const SettingDef *items[kSet_Count];
  c.rows = page < 0 ? Settings_MaxRows() : Settings_PageDefs(page, items, kSet_Count);
  return c;
}

// At every canvas the solver can give (256-1024 wide, 224-1024 tall), every page fits:
// the window inside the canvas with its margin and at most 40 tiles wide, every label
// whole, values clear of the labels and inside the window, the note rows as wide as the
// notes need, the cursor's row in view.
static void TestLayout(void) {
  MenuContent all = Content(-1);
  for (int w = 256; w <= 1024; w += 7)
    for (int h = 224; h <= 1024; h += 11)
      for (int page = 0; page < kSettingsPages; page++) {
        const SettingDef *items[kSet_Count];
        int n = Settings_PageDefs(page, items, kSet_Count);
        MenuContent pc = Content(page);
        MenuPlan p = Menu_Plan(w, h, &all);
        CHECK(p.x >= kMenuMargin && p.y >= kMenuMargin && p.x + p.w <= w - kMenuMargin + 1 &&
              p.y + p.h <= h - kMenuMargin + 1 && p.w <= kMenuMaxW);
        CHECK(p.label_chars >= (p.short_labels ? all.short_chars : all.label_chars));
        CHECK(p.note_chars >= kMenuNoteChars);
        int vx = Menu_ValueX(&p, p.short_labels ? pc.short_chars : pc.label_chars);
        CHECK(p.two_line || vx + all.value_chars * kMenuGlyph <= p.x + p.w - kMenuPad);
        CHECK(p.visible >= 1 && p.visible <= all.rows);
        CHECK(p.buttons_y + kMenuRowH <= p.y + p.h - kMenuPad);
        for (int c = 0; c < n; c++) {
          int f = Menu_FirstRow(&p, c, n, 0);
          CHECK(c >= f && c < f + p.visible);
        }
        if (g_fail > 20)
          return;
      }
  // Full labels when there is room; short labels on a narrow canvas (portrait 1080x1920 is
  // 270 wide at k=4, native 256); two rows per setting only when even those do not fit.
  MenuPlan wide = Menu_Plan(480, 270, &all), portrait = Menu_Plan(270, 480, &all);
  MenuPlan native = Menu_Plan(256, 224, &all), narrow = Menu_Plan(200, 400, &all);
  CHECK(!wide.short_labels && !wide.two_line);
  CHECK(portrait.short_labels && !portrait.two_line && portrait.visible == all.rows);
  CHECK(native.short_labels && !native.two_line && native.visible == all.rows);
  CHECK(narrow.two_line && narrow.short_labels && narrow.row_step == 2 * kMenuRowH + kMenuPairGap);
  CHECK(Menu_Plan(4096, 2048, &all).w <= kMenuMaxW);
  char rows[kMenuNoteRows][48];
  bool whole;
  CHECK(Menu_WrapNote("SAVES WITH NO PROMPT. SHOWS SAVED.", 25, rows, &whole) == 2 && whole &&
        !strcmp(rows[0], "SAVES WITH NO PROMPT.") && !strcmp(rows[1], "SHOWS SAVED."));
  CHECK(Menu_WrapNote("ONE TWO THREE FOUR", 7, rows, &whole) == 2 && !whole && !strcmp(rows[1], "THREE"));
}

static void TestRegistry(void) {
  char key[64];
  for (int i = 0; i < kSet_Count; i++) {  // every key name is unique and finds its setting
    const SettingDef *it = Settings_Def((SettingId)i);
    Settings_KeyName(it, key, sizeof(key));
    CHECK(Settings_Find(key) == it);
    int v;
    char text[32];
    Settings_IniValue(it, it->def, text, sizeof(text));
    CHECK(Settings_ParseValue(it, text, &v) && v == it->def);
  }
  CHECK(Settings_Find("enhancements.crt") == Settings_Def(kSet_Crt));
  CHECK(Settings_Find("Enhancements.HudHide.Score") == Settings_Def(kSet_HideScore));
  CHECK(!Settings_Find("Enhancements.Mana"));
  int v = -1;
  CHECK(Settings_ParseValue(Settings_Def(kSet_Crt), "scanlines", &v) && v == 1);
  CHECK(Settings_ParseValue(Settings_Def(kSet_CatchUp), "Warp", &v) && v == 1);
  CHECK(Settings_ParseValue(Settings_Def(kSet_CatchUp), "Bubble", &v) && v == 0);
  CHECK(Settings_ParseValue(Settings_Def(kSet_Markers), "Off", &v) && v == 0);
  CHECK(Settings_ParseValue(Settings_Def(kSet_Retry), "true", &v) && v == 1);
  CHECK(Settings_ParseValue(Settings_Def(kSet_Coins), "Ghost", &v) && v == 2);
  CHECK(Settings_ParseValue(Settings_Def(kSet_Coins), "Found", &v) && v == 4 && Settings_Def(kSet_Coins)->def == 4);
  CHECK(Settings_ParseValue(Settings_Def(kSet_MusicVolume), "70", &v) && v == 70);
  CHECK(!Settings_ParseValue(Settings_Def(kSet_MusicVolume), "170", &v));
  CHECK(!Settings_ParseValue(Settings_Def(kSet_Crt), "sepia", &v));
  CHECK(!strcmp(Settings_TypeName(Settings_Def(kSet_Retry)), "bool") &&
        !strcmp(Settings_TypeName(Settings_Def(kSet_Crt)), "enum") &&
        !strcmp(Settings_TypeName(Settings_Def(kSet_MapSpeed)), "int"));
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
  TestRegistry();
  TestLayout();
  TestIni();
  printf("%s\n", g_fail ? "qol_menu_test: FAILED" : "qol_menu_test: ok");
  return g_fail != 0;
}
