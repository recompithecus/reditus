// The options menu: every [Enhancements], [Collectibles] and [Coop] setting, ScreenShape
// and MotionInterpolation, changed live in the game's own UI language.
//
// It opens with X while paused in a level (Start; Select there leaves the level and L or
// R open the collectibles' checklist) and with X on the map when Mario stands still (the
// map does not read X). While it is open the game does not run (the frontend skips the
// frame, as the checklist does), so no game state or replay input changes; the music
// plays on. It is the game's message box: a black window centred in the picture, the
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
#include "common_rtl.h"
#include "config.h"
#include "coop.h"
#include "ini_rewrite.h"
#include "qol_menu_items.h"
#include "qol_menu_layout.h"
#include "smw_collect.h"
#include "smw_collect_draw.h"
#include "smw_rtl.h"
#include "variables.h"
#include "snes/ppu.h"
#include "util.h"

bool Frontend_SetMotionInterpolation(bool on);

enum {
  kBtnB = 1 << 0, kBtnSelect = 1 << 2, kBtnStart = 1 << 3,
  kBtnUp = 1 << 4, kBtnDown = 1 << 5, kBtnLeft = 1 << 6, kBtnRight = 1 << 7,
  kBtnA = 1 << 8, kBtnX = 1 << 9, kBtnL = 1 << 10, kBtnR = 1 << 11, kBtnAll = 0xfff,
  kRepeatDelay = 18, kRepeatEvery = 4,  // game frames, as the checklist
  kSoundOpen = 0x22, kSoundMove = 0x06, kSoundChange = 0x01,  // port 3: window, cursor, coin
  kModeShowOverworld = 0x0e, kModeInLevel = 0x14, kOwProcessStandingStill = 3,
  kNoteChars = 27, kTitleChars = 16,
};

static bool g_open, g_dirty[kMI_Count], g_collect_at_start, g_collect_at_start_known;
static uint32 g_prev, g_swallow;
static int g_page, g_cursor[kMenuPages], g_first[kMenuPages], g_held;

// --- the settings behind the items ---

static int HudBit(MenuItemId id) { return 1 << (id - kMI_HideLives); }

static int Get(MenuItemId id) {
  switch (id) {
  case kMI_SaveAfterLevel: return g_qol.save_every_exit;
  case kMI_Retry: return g_qol.retry;
  case kMI_SkipTally: return g_qol.skip_tally;
  case kMI_SkipSeenMessages: return g_qol.skip_seen_messages;
  case kMI_ExitAnywhere: return g_qol.exit_anywhere;
  case kMI_MapSpeed: return g_qol.map_speed ? g_qol.map_speed : 1;
  case kMI_Rewind: return g_qol.rewind;
  case kMI_RewindSeconds: return g_qol.rewind_seconds ? g_qol.rewind_seconds : 10;
  case kMI_Continue: return g_qol.continue_latest;
  case kMI_SkipIntro: return g_qol.skip_intro;
  case kMI_ScreenShape: return g_config.screen_shape;
  case kMI_Motion: return g_config.motion_interpolation;
  case kMI_Crt: return g_qol.crt;
  case kMI_NativeToggle: return g_qol.native_toggle;
  case kMI_Hud: return g_qol.hud;
  case kMI_MusicVolume: return g_qol.music_volume;
  case kMI_SfxVolume: return g_qol.sfx_volume;
  case kMI_Mono: return g_qol.mono;
  case kMI_PlayTime: return g_qol.play_time;
  case kMI_Achievements: return g_qol.achievements;
  case kMI_Checklist: return g_config.collect_checklist;
  case kMI_Coins: return g_config.collect_coins;
  case kMI_Banner: return g_config.collect_banner;
  case kMI_CollectHud: return g_config.collect_hud;
  case kMI_Marks: return g_config.collect_marks;
  case kMI_Tracker: return g_config.collect_tracker;
  case kMI_CompanionPort: return g_qol.companion_port;
  case kMI_CompanionWrites: return g_qol.companion_writes;
  case kMI_Coop: return g_coop_enabled;
  default:
    return id >= kMI_HideLives && id <= kMI_HideYoshiCoins ? (g_qol.hud_hide & HudBit(id)) != 0 : 0;
  }
}

static bool InGame(void) {
  return misc_game_mode >= 0x0b && misc_game_mode <= kModeInLevel;
}

static void Set(MenuItemId id, int v) {
  bool b = v != 0;
  switch (id) {
  case kMI_SaveAfterLevel: g_qol.save_every_exit = b; break;
  case kMI_Retry: g_qol.retry = b; break;
  case kMI_SkipTally: g_qol.skip_tally = b; break;
  case kMI_SkipSeenMessages: g_qol.skip_seen_messages = b; break;
  case kMI_ExitAnywhere: g_qol.exit_anywhere = b; break;
  case kMI_MapSpeed: g_qol.map_speed = (uint8)v; break;
  case kMI_Rewind: g_qol.rewind = b; break;
  case kMI_RewindSeconds: g_qol.rewind_seconds = (uint8)v; SmwQolRewind_Restart(); break;
  case kMI_Continue: g_qol.continue_latest = b; break;
  case kMI_SkipIntro: g_qol.skip_intro = b; break;
  case kMI_ScreenShape: g_config.screen_shape = (uint8)v; break;
  case kMI_Motion: g_config.motion_interpolation = Frontend_SetMotionInterpolation(b) ? b : !b; break;
  case kMI_Crt: g_qol.crt = (uint8)v; break;
  case kMI_NativeToggle: g_qol.native_toggle = b; break;
  case kMI_Hud: g_qol.hud = (uint8)v; break;
  case kMI_MusicVolume: g_qol.music_volume = (uint8)v; break;
  case kMI_SfxVolume: g_qol.sfx_volume = (uint8)v; break;
  case kMI_Mono: g_qol.mono = b; break;
  case kMI_PlayTime: g_qol.play_time = b; break;
  case kMI_Achievements: g_qol.achievements = b; break;
  case kMI_Checklist: g_config.collect_checklist = b; break;
  case kMI_Coins: g_config.collect_coins = (uint8)v; break;
  case kMI_Banner: g_config.collect_banner = b; break;
  case kMI_CollectHud: g_config.collect_hud = b; break;
  case kMI_Marks: g_config.collect_marks = b; break;
  case kMI_Tracker: g_config.collect_tracker = b; break;
  case kMI_CompanionPort: g_qol.companion_port = b; break;
  case kMI_CompanionWrites: g_qol.companion_writes = b; break;
  case kMI_Coop: g_coop_enabled = b; break;
  default:
    if (id >= kMI_HideLives && id <= kMI_HideYoshiCoins)
      g_qol.hud_hide = (uint8)(b ? g_qol.hud_hide | HudBit(id) : g_qol.hud_hide & ~HudBit(id));
  }
  // Per-file features switched on in a game pick up the file being played.
  if (b && InGame() && (id == kMI_PlayTime || id == kMI_Achievements || id == kMI_SkipSeenMessages))
    SmwQol_OnFileChosen(misc_current_save_file, true);
}

// When a change takes effect, if not at once.
static MenuApply ApplyOf(const MenuItem *it) {
  if (it->section && !strcmp(it->section, "Collectibles") && !g_collect_at_start)
    return kApplyNextLaunch;  // the collectibles load their sidecar at start
  return it->apply;
}

static void IniValue(const MenuItem *it, char *out, int cap) {
  if (it->id >= kMI_HideLives && it->id <= kMI_HideYoshiCoins) {
    static const char *const kNames[] = { "lives", "bonus", "item", "time", "coins", "score", "yoshicoins" };
    int n = 0;
    out[0] = 0;
    for (int i = 0; i < 7; i++)
      if (g_qol.hud_hide & 1 << i)
        n += snprintf(out + n, (size_t)(cap - n), "%s%s", n ? "," : "", kNames[i]);
    if (!n)
      snprintf(out, (size_t)cap, "None");
    return;
  }
  Menu_IniValue(it, Get(it->id), out, cap);
}

// Writes the changed keys to the config file, keeping the rest of it.
static void Persist(void) {
  const char *path = g_config_path ? g_config_path : "smw.ini";
  char *real = realpath(path, NULL), *text = NULL;
  const char *target = real ? real : path;
  size_t size = 0;
  uint8 *data = ReadWholeFile(target, &size);
  text = data ? (char *)data : strdup("");
  bool any = false, ok = text != NULL;
  for (int i = 0; ok && i < kMI_Count; i++) {
    if (!g_dirty[i])
      continue;
    const MenuItem *it = Menu_Item((MenuItemId)i);
    char value[96];
    IniValue(it, value, sizeof(value));
    char *next = Ini_Set(text, it->section, it->key, value);
    ok = next != NULL;
    if (ok)
      free(text), text = next;
    any = true;
  }
  if (any && ok) {
    char tmp[4200];
    snprintf(tmp, sizeof(tmp), "%s.tmp", target);
    FILE *f = fopen(tmp, "wb");
    ok = f && fwrite(text, 1, strlen(text), f) == strlen(text);
    if (f)
      ok &= fclose(f) == 0;
    ok = ok && rename(tmp, target) == 0;
    if (!ok)
      remove(tmp);
    fprintf(stderr, "qol: menu: settings %s %s\n", ok ? "written to" : "could not be written to", target);
    SmwQolToast_Show(ok ? "SETTINGS SAVED" : "SETTINGS NOT SAVED");
  }
  if (ok)
    memset(g_dirty, 0, sizeof(g_dirty));
  free(text);
  free(real);
}

// --- input ---

static int PageItems(int page, const MenuItem **items) {
  return Menu_PageItems(page, items, kMI_Count);
}

static void Change(const MenuItem *it, int dir) {
  int v = Menu_Step(it, Get(it->id), dir);
  if (v == Get(it->id))
    return;
  Set(it->id, v);
  g_dirty[it->id] = true;
  RtlApuPlaySound(3, kSoundChange);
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
    if (!g_collect_at_start_known)
      g_collect_at_start = SmwCollect_Active(), g_collect_at_start_known = true;
    g_open = true;
    g_held = 0;
    RtlApuPlaySound(3, kSoundOpen);
    return true;
  }
  if (pressed & (kBtnB | kBtnX | kBtnStart | kBtnSelect)) {
    g_open = false;
    g_swallow = inputs;
    Persist();
    return true;
  }
  const MenuItem *items[kMI_Count];
  int n = PageItems(g_page, items);
  if (pressed & (kBtnL | kBtnR)) {
    g_page = (g_page + (pressed & kBtnR ? 1 : kMenuPages - 1)) % kMenuPages;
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
  const MenuItem *items[kMI_Count];
  int n = PageItems(g_page, items), lc, vc;
  Menu_PageWidths(-1, &lc, &vc);
  MenuPlan p = Menu_Plan(c->w, c->h, Menu_MaxRows(), lc, vc, kTitleChars, kNoteChars);
  Collect_FillRect(c, p.x, p.y, p.x + p.w, p.y + p.h, 0x0000, 256);  // the message box
  char line[48];
  snprintf(line, sizeof(line), "L  %s  R", Menu_PageName(g_page));
  DrawText(c, ppu, p.x + (p.w - (int)strlen(line) * kMenuGlyph) / 2, p.title_y, line, 40);
  int cursor = g_cursor[g_page] < n ? g_cursor[g_page] : 0;
  int first = g_first[g_page] = Menu_FirstRow(&p, cursor, n, g_first[g_page]);
  for (int i = first; i < n && i < first + p.visible; i++) {
    int y = p.rows_y + (i - first) * p.row_step;
    DrawText(c, ppu, p.label_x, y, items[i]->label, p.label_chars);
    char value[16];
    Menu_FormatValue(items[i], Get(items[i]->id), value, sizeof(value));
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
  const MenuItem *sel = items[cursor];
  MenuApply apply = ApplyOf(sel);
  const char *note = apply == kApplyNextLevel ? "APPLIES AT THE NEXT LEVEL" :
                     apply == kApplyNextLaunch ? "APPLIES AT THE NEXT START" : sel->note;
  DrawText(c, ppu, p.x + kMenuPad, p.note_y, note, kNoteChars);
  DrawText(c, ppu, p.x + kMenuPad, p.buttons_y, "A CHANGE  B BACK", kNoteChars);
}
