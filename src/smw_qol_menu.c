// The options menu: every [Enhancements], [Collectibles] and [Coop] setting, ScreenShape
// and MotionInterpolation, changed live in the game's own UI language.
//
// It opens with X while paused in a level (Start; Select there leaves the level and L or
// R open the collectibles' checklist) and with X on the map when Mario stands still (the
// map does not read X). While it is open the game runs with no button pressed: paused in a
// level it stays paused, on the map Mario stands still (the water and clouds move); the
// replay log holds those empty inputs. The music plays on. It is the game's message box: a black window centred in the picture, the
// status font at the picture's scale, a red triangle before the selected row as the file
// select has, and the game's own sounds through the APU (the message box opening, the
// menu cursor, the coin on a change). Up and Down choose, Left and Right (or A) change
// the value, L and R change page, B, X or Start close. A change applies at once; a few
// say when they apply instead. Changed keys are written to the config file the settings
// came from when the menu closes (ini_rewrite.c keeps its comments and other lines).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "smw_qol.h"
#include "smw_settings.h"
#include "common_rtl.h"
#include "config.h"
#include "coop.h"
#include "ini_rewrite.h"
#include "settings_registry.h"
#include "qol_menu_layout.h"
#include "smw_collect.h"
#include "smw_collect_draw.h"
#include "smw_rtl.h"
#include "variables.h"
#include "snes/ppu.h"
#include "util.h"


enum {
  kBtnB = 1 << 0, kBtnSelect = 1 << 2, kBtnStart = 1 << 3,
  kBtnUp = 1 << 4, kBtnDown = 1 << 5, kBtnLeft = 1 << 6, kBtnRight = 1 << 7,
  kBtnA = 1 << 8, kBtnX = 1 << 9, kBtnL = 1 << 10, kBtnR = 1 << 11, kBtnAll = 0xfff,
  kRepeatDelay = 18, kRepeatEvery = 4,  // game frames, as the checklist
  kSoundOpen = 0x22, kSoundMove = 0x06, kSoundChange = 0x01,  // port 3: window, cursor, coin
  kModeShowOverworld = 0x0e, kModeInLevel = 0x14, kOwProcessStandingStill = 3,
  kNoteChars = 27, kTitleChars = 16,
};

static bool g_open, g_changed;
static uint32 g_prev, g_swallow;
static int g_page, g_cursor[kSettingsPages], g_first[kSettingsPages], g_held;

// --- input ---

static int PageItems(int page, const SettingDef **items) {
  return Settings_PageDefs(page, items, kSet_Count);
}

static void Change(const SettingDef *it, int dir) {
  int v = Settings_Step(it, Settings_Get(it->id), dir);
  if (v != Settings_Get(it->id) && Settings_Set(it->id, v, kSettingSource_Menu)) {
    RtlApuPlaySound(3, kSoundChange);
    g_changed = true;
  }
}

// Changes from elsewhere (the companion port) while the menu is open: the menu draws from
// the service every frame, so it shows them at once; the cursor sound marks them.
static void OnSettingChanged(const SettingEvent *e, void *ctx) {
  if (g_open && e->source != kSettingSource_Menu)
    RtlApuPlaySound(3, kSoundMove);
}

bool SmwQolMenu_FilterFrame(uint32 inputs) {
  inputs &= kBtnAll;
  uint32 pressed = inputs & ~g_prev;
  g_prev = inputs;
  if (g_swallow) {  // hold the game until the closing buttons are let go
    g_swallow &= inputs;
    if (g_swallow)
      return true;
  }
  if (!g_open) {
    bool paused = misc_game_mode == kModeInLevel && flag_pause;
    bool map = misc_game_mode == kModeShowOverworld && !pointer_display_overworld_prompt &&
               pointer_current_overworld_process == kOwProcessStandingStill;
    if (!(pressed & kBtnX) || !(paused || map))
      return false;
    static bool subscribed;
    if (!subscribed)
      subscribed = true, Settings_Subscribe(&OnSettingChanged, NULL);
    g_open = true;
    g_held = 0;
    RtlApuPlaySound(3, kSoundOpen);
    return true;
  }
  if (pressed & (kBtnB | kBtnX | kBtnStart | kBtnSelect)) {
    g_open = false;
    g_swallow = inputs;
    if (g_changed && Settings_Flush())
      SmwQolToast_Show("SETTINGS SAVED");
    g_changed = false;
    return true;
  }
  const SettingDef *items[kSet_Count];
  int n = PageItems(g_page, items);
  if (pressed & (kBtnL | kBtnR)) {
    g_page = (g_page + (pressed & kBtnR ? 1 : kSettingsPages - 1)) % kSettingsPages;
    RtlApuPlaySound(3, kSoundMove);
    return true;
  }
  uint32 dirs = inputs & (kBtnUp | kBtnDown | kBtnLeft | kBtnRight);
  g_held = dirs ? g_held + 1 : 0;
  uint32 act = pressed;
  if (g_held > kRepeatDelay && (g_held - kRepeatDelay) % kRepeatEvery == 0)
    act |= dirs;
  int *cur = &g_cursor[g_page];
  if (act & (kBtnUp | kBtnDown)) {
    *cur = (*cur + (act & kBtnDown ? 1 : n - 1)) % n;
    RtlApuPlaySound(3, kSoundMove);
  }
  if (act & (kBtnLeft | kBtnRight | kBtnA))
    Change(items[*cur], act & kBtnLeft ? -1 : 1);
  return true;
}

bool SmwQolMenu_Open(void) {
  return g_open;
}

// --- drawing ---

static void DrawText(Canvas *c, Ppu *ppu, int x, int y, const char *s, int max) {
  for (int i = 0; *s && i < max; s++, i++, x += kMenuGlyph) {
    char ch = *s >= 'a' && *s <= 'z' ? (char)(*s - 32) : *s;
    int tile = ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'A' && ch <= 'Z' ? 0x0a + ch - 'A' :
               ch == '.' ? 0x24 : ch == ',' ? 0x25 : ch == '-' ? 0x27 : ch == '!' ? 0x28 : -1;
    if (tile >= 0)
      Collect_DrawGlyph(c, ppu, x, y, tile, g_collect_pal_text, kGlyph_Normal, 15);
  }
}

// The file select's cursor: a red triangle pointing right, dark edged (8x8).
static void DrawCursor(Canvas *c, int x, int y) {
  static const char *const kShape[8] = { "11......", "1221....", "122221..", "12222221",
                                         "12222221", "122221..", "1221....", "11......" };
  for (int r = 0; r < 8; r++)
    for (int i = 0; i < 8; i++)
      if (kShape[r][i] != '.')
        Collect_Put(c, x + i, y + r, kShape[r][i] == '1' ? 0x400000 : 0xf83810, 256);
}

void SmwQolMenu_Draw(Ppu *ppu, Canvas *c) {
  if (!g_open)
    return;
  const SettingDef *items[kSet_Count];
  int n = PageItems(g_page, items), lc, vc;
  Settings_PageWidths(-1, &lc, &vc);
  MenuPlan p = Menu_Plan(c->w, c->h, Settings_MaxRows(), lc, vc, kTitleChars, kNoteChars);
  Collect_FillRect(c, p.x, p.y, p.x + p.w, p.y + p.h, 0x0000, 256);  // the message box
  char line[48];
  snprintf(line, sizeof(line), "L  %s  R", Settings_PageName(g_page));
  DrawText(c, ppu, p.x + (p.w - (int)strlen(line) * kMenuGlyph) / 2, p.title_y, line, 40);
  int cursor = g_cursor[g_page] < n ? g_cursor[g_page] : 0;
  int first = g_first[g_page] = Menu_FirstRow(&p, cursor, n, g_first[g_page]);
  for (int i = first; i < n && i < first + p.visible; i++) {
    int y = p.rows_y + (i - first) * p.row_step;
    DrawText(c, ppu, p.label_x, y, items[i]->label, p.label_chars);
    char value[16];
    Settings_FormatValue(items[i], Settings_Get(items[i]->id), value, sizeof(value));
    int vy = p.two_line ? y + kMenuRowH : y;
    DrawText(c, ppu, p.value_right - (int)strlen(value) * kMenuGlyph, vy, value, 16);
    if (i == cursor)
      DrawCursor(c, p.label_x - kMenuCursorW, y);
  }
  // More rows above or below: a small bar in the gap, as the checklist's page marks.
  if (first > 0)
    Collect_FillRect(c, p.x + p.w / 2 - 4, p.rows_y - 3, p.x + p.w / 2 + 4, p.rows_y - 1, 0x7fff, 256);
  if (first + p.visible < n)
    Collect_FillRect(c, p.x + p.w / 2 - 4, p.note_y - 3, p.x + p.w / 2 + 4, p.note_y - 1, 0x7fff, 256);
  const SettingDef *sel = items[cursor];
  SettingApply apply = Settings_Applies(sel->id);
  const char *note = apply == kApplyNextLevel ? "APPLIES AT THE NEXT LEVEL" :
                     apply == kApplyNextLaunch ? "APPLIES AT THE NEXT START" : sel->note;
  DrawText(c, ppu, p.x + kMenuPad, p.note_y, note, kNoteChars);
  DrawText(c, ppu, p.x + kMenuPad, p.buttons_y, "A CHANGE  B BACK", kNoteChars);
}
