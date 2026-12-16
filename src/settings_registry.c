// The options menu's settings: see settings_registry.h.
#include "settings_registry.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const kOnOff[] = { "OFF", "ON" };
static const char *const kOnOffIni[] = { "Off", "On" };
static const char *const kShape[] = { "FILL", "ORIGINAL" };
static const char *const kShapeIni[] = { "Fill", "Original" };
static const char *const kCrt[] = { "OFF", "SCANLINES", "CRT" };
static const char *const kCrtIni[] = { "Off", "Scanlines", "Crt" };
static const char *const kHud[] = { "NORMAL", "MINIMAL", "HIDDEN" };
static const char *const kHudIni[] = { "Normal", "Minimal", "Hidden" };
static const char *const kCoins[] = { "OFF", "REMEMBER", "GHOST", "HIDDEN" };
static const char *const kCoinsIni[] = { "Off", "Vanilla", "Ghost", "Hidden" };

#define BOOL_ITEM(id, page, label, apply, note, sec, key) \
  { id, 0, page, label, 2, kOnOff, kOnOffIni, 0, 1, 1, apply, note, sec, key }
#define HIDE_ITEM(id, label) \
  { id, 0, kSettingsPagePicture, label, 2, kOnOff, kOnOffIni, 0, 1, 1, kApplyNow, "HUD GROUP SHOWN OR HIDDEN", "Enhancements", "HudHide" }

static const SettingDef kItems[kSet_Count] = {
  BOOL_ITEM(kSet_SaveAfterLevel, kSettingsPagePlay, "SAVE AFTER EACH EXIT", kApplyNow, "NO PROMPT - A SHORT SAVED", "Enhancements", "SaveAfterLevel"),
  BOOL_ITEM(kSet_Retry, kSettingsPagePlay, "RETRY ON DEATH", kApplyNow, "LEVEL AGAIN, NO MAP WALK", "Enhancements", "Retry"),
  BOOL_ITEM(kSet_SkipTally, kSettingsPagePlay, "SKIP COURSE CLEAR", kApplyNow, "BONUS STILL COUNTED", "Enhancements", "SkipTally"),
  BOOL_ITEM(kSet_SkipSeenMessages, kSettingsPagePlay, "SKIP READ MESSAGES", kApplyNow, "A READ MESSAGE CLOSES", "Enhancements", "SkipSeenMessages"),
  BOOL_ITEM(kSet_ExitAnywhere, kSettingsPagePlay, "EXIT ANY LEVEL", kApplyNow, "PAUSE, THEN SELECT", "Enhancements", "ExitAnywhere"),
  { kSet_MapSpeed, 1, kSettingsPagePlay, "MAP WALK SPEED", 0, NULL, NULL, 1, 4, 1, kApplyNow, "1 IS THE GAME SPEED", "Enhancements", "MapSpeed" },
  BOOL_ITEM(kSet_Rewind, kSettingsPagePlay, "REWIND", kApplyNow, "HOLD THE LEFT TRIGGER", "Enhancements", "Rewind"),
  { kSet_RewindSeconds, 10, kSettingsPagePlay, "REWIND SECONDS", 0, NULL, NULL, 5, 60, 5, kApplyNow, "HOW FAR BACK", "Enhancements", "RewindSeconds" },
  BOOL_ITEM(kSet_Continue, kSettingsPagePlay, "CONTINUE AT START", kApplyNextLaunch, "APPLIES AT NEXT START", "Enhancements", "Continue"),
  BOOL_ITEM(kSet_SkipIntro, kSettingsPagePlay, "SKIP INTRO", kApplyNow, "LOGO WAIT AT NEXT START", "Enhancements", "SkipIntro"),

  { kSet_ScreenShape, 0, kSettingsPagePicture, "SCREEN SHAPE", 2, kShape, kShapeIni, 0, 1, 1, kApplyNow, "FILL SHOWS MORE LEVEL", "Graphics", "ScreenShape" },
  { kSet_Motion, 1, kSettingsPagePicture, "SMOOTH MOTION", 2, kOnOff, kOnOffIni, 0, 1, 1, kApplyNow, "BLENDS FRAMES TO THE SCREEN", "Graphics", "MotionInterpolation" },
  { kSet_Crt, 0, kSettingsPagePicture, "CRT LOOK", 3, kCrt, kCrtIni, 0, 2, 1, kApplyNow, "SCANLINES OR A CURVED CRT", "Enhancements", "Crt" },
  BOOL_ITEM(kSet_NativeToggle, kSettingsPagePicture, "NATIVE FRAME BUTTON", kApplyNow, "RIGHT TRIGGER SHOWS 256X224", "Enhancements", "NativeToggle"),
  { kSet_Hud, 0, kSettingsPagePicture, "HUD", 3, kHud, kHudIni, 0, 2, 1, kApplyNow, "MINIMAL HIDES 3 GROUPS", "Enhancements", "Hud" },
  HIDE_ITEM(kSet_HideLives, "HIDE LIVES"),
  HIDE_ITEM(kSet_HideBonus, "HIDE BONUS STARS"),
  HIDE_ITEM(kSet_HideItem, "HIDE ITEM BOX"),
  HIDE_ITEM(kSet_HideTime, "HIDE TIME"),
  HIDE_ITEM(kSet_HideCoins, "HIDE COINS"),
  HIDE_ITEM(kSet_HideScore, "HIDE SCORE"),
  HIDE_ITEM(kSet_HideYoshiCoins, "HIDE DRAGON COINS"),

  { kSet_MusicVolume, 100, kSettingsPageSound, "MUSIC", 0, NULL, NULL, 0, 100, 10, kApplyNow, "FANFARES ARE MUSIC", "Enhancements", "MusicVolume" },
  { kSet_SfxVolume, 100, kSettingsPageSound, "SOUND EFFECTS", 0, NULL, NULL, 0, 100, 10, kApplyNow, "JUMPS - COINS - STOMPS", "Enhancements", "SfxVolume" },
  BOOL_ITEM(kSet_Mono, kSettingsPageSound, "MONO", kApplyNow, "LEFT AND RIGHT THE SAME", "Enhancements", "Mono"),

  BOOL_ITEM(kSet_PlayTime, kSettingsPageExtras, "PLAY TIME", kApplyNow, "IN THE CHECKLIST", "Enhancements", "PlayTime"),
  BOOL_ITEM(kSet_Achievements, kSettingsPageExtras, "ACHIEVEMENTS", kApplyNow, "ON THIS MACHINE ONLY", "Enhancements", "Achievements"),
  BOOL_ITEM(kSet_Checklist, kSettingsPageExtras, "CHECKLIST", kApplyNextLaunch, "SELECT ON THE MAP", "Collectibles", "Checklist"),
  { kSet_Coins, 0, kSettingsPageExtras, "DRAGON COINS", 4, kCoins, kCoinsIni, 0, 3, 1, kApplyNextLevel, "COINS TAKEN STAY TAKEN", "Collectibles", "Coins" },
  BOOL_ITEM(kSet_Banner, kSettingsPageExtras, "COINS ON MAP BANNER", kApplyNextLaunch, "BESIDE THE LEVEL NAME", "Collectibles", "Banner"),
  BOOL_ITEM(kSet_CollectHud, kSettingsPageExtras, "COINS IN HUD", kApplyNextLaunch, "WHICH COINS ARE TAKEN", "Collectibles", "Hud"),
  BOOL_ITEM(kSet_Marks, kSettingsPageExtras, "DONE MARKS", kApplyNextLaunch, "A STAR ON DONE LEVELS", "Collectibles", "Marks"),
  BOOL_ITEM(kSet_Tracker, kSettingsPageExtras, "TRACKER", kApplyNextLaunch, "FOR A SECOND SCREEN", "Collectibles", "Tracker"),
  BOOL_ITEM(kSet_CompanionPort, kSettingsPageExtras, "COMPANION PORT", kApplyNextLaunch, "LOCAL SOCKET - READ ONLY", "Enhancements", "CompanionPort"),
  BOOL_ITEM(kSet_CompanionWrites, kSettingsPageExtras, "COMPANION WRITES", kApplyNextLaunch, "SAVES BACKED UP FIRST", "Enhancements", "CompanionWrites"),
  BOOL_ITEM(kSet_CompanionSettings, kSettingsPageExtras, "COMPANION SETTINGS", kApplyNextLaunch, "IT MAY CHANGE THESE OPTIONS", "Enhancements", "CompanionSettings"),

  BOOL_ITEM(kSet_Coop, kSettingsPageTwoPlayer, "TWO PLAYERS AT ONCE", kApplyNextLevel, "SECOND PAD JOINS IN LEVELS", "Coop", "Enabled"),
};

static const char *const kPageNames[kSettingsPages] = { "PLAY", "PICTURE", "SOUND", "EXTRAS", "TWO PLAYER" };

const SettingDef *Settings_Def(SettingId id) {
  return id >= 0 && id < kSet_Count ? &kItems[id] : NULL;
}

int Settings_PageDefs(int page, const SettingDef **out, int max) {
  int n = 0;
  for (int i = 0; i < kSet_Count && n < max; i++)
    if (kItems[i].page == page)
      out[n++] = &kItems[i];
  return n;
}

const char *Settings_PageName(int page) {
  return page >= 0 && page < kSettingsPages ? kPageNames[page] : "";
}

void Settings_FormatValue(const SettingDef *it, int value, char *out, int cap) {
  if (it->count)
    snprintf(out, (size_t)cap, "%s", it->names[value >= 0 && value < it->count ? value : 0]);
  else
    snprintf(out, (size_t)cap, "%d", value);
}

void Settings_IniValue(const SettingDef *it, int value, char *out, int cap) {
  if (it->count)
    snprintf(out, (size_t)cap, "%s", it->ini_names[value >= 0 && value < it->count ? value : 0]);
  else
    snprintf(out, (size_t)cap, "%d", value);
}

int Settings_Step(const SettingDef *it, int value, int dir) {
  if (it->count) {
    int v = (value + dir) % it->count;
    return v < 0 ? v + it->count : v;
  }
  int v = value + dir * it->step;
  // A number between steps (set in the ini) moves to the step grid first.
  if (dir > 0 && value % it->step)
    v = value - value % it->step + it->step;
  if (dir < 0 && value % it->step)
    v = value - value % it->step;
  return v < it->min ? it->min : v > it->max ? it->max : v;
}

int Settings_MaxRows(void) {
  int most = 0;
  for (int page = 0; page < kSettingsPages; page++) {
    const SettingDef *items[kSet_Count];
    int n = Settings_PageDefs(page, items, kSet_Count);
    most = n > most ? n : most;
  }
  return most;
}

void Settings_PageWidths(int page, int *label_chars, int *value_chars) {
  const SettingDef *items[kSet_Count];
  int n = 0;
  for (int i = 0; i < kSet_Count; i++)
    if (page < 0 || kItems[i].page == page)
      items[n++] = &kItems[i];
  *label_chars = *value_chars = 0;
  for (int i = 0; i < n; i++) {
    int l = (int)strlen(items[i]->label);
    if (l > *label_chars)
      *label_chars = l;
    int v = 3;  // numbers: up to 100
    for (int k = 0; k < items[i]->count; k++)
      if ((int)strlen(items[i]->names[k]) > v)
        v = (int)strlen(items[i]->names[k]);
    if (v > *value_chars)
      *value_chars = v;
  }
}

static bool EqNoCase(const char *a, const char *b) {
  while (*a && *b && (*a | 32) == (*b | 32))
    a++, b++;
  return !*a && !*b;
}

static const char *const kHideNames[] = { "Lives", "Bonus", "Item", "Time", "Coins", "Score", "YoshiCoins" };

void Settings_KeyName(const SettingDef *it, char *out, int cap) {
  if (it->id >= kSet_HideLives && it->id <= kSet_HideYoshiCoins)
    snprintf(out, (size_t)cap, "%s.%s.%s", it->section, it->key, kHideNames[it->id - kSet_HideLives]);
  else
    snprintf(out, (size_t)cap, "%s.%s", it->section, it->key);
}

const SettingDef *Settings_Find(const char *key) {
  char name[64];
  for (int i = 0; i < kSet_Count; i++) {
    Settings_KeyName(&kItems[i], name, sizeof(name));
    if (EqNoCase(name, key))
      return &kItems[i];
  }
  return NULL;
}

bool Settings_ParseValue(const SettingDef *it, const char *text, int *out) {
  if (it->count) {
    for (int k = 0; k < it->count; k++)
      if (EqNoCase(text, it->names[k]) || EqNoCase(text, it->ini_names[k])) {
        *out = k;
        return true;
      }
    if (it->count == 2) {
      static const char *const kOn[] = { "true", "yes", "1" }, *const kOff[] = { "false", "no", "0" };
      for (int k = 0; k < 3; k++) {
        if (EqNoCase(text, kOn[k])) { *out = 1; return true; }
        if (EqNoCase(text, kOff[k])) { *out = 0; return true; }
      }
    }
  }
  char *end;
  long n = strtol(text, &end, 10);
  if (end == text || *end)
    return false;
  if (it->count)
    return n >= 0 && n < it->count ? (*out = (int)n, true) : false;
  if (n < it->min || n > it->max)
    return false;
  *out = (int)n;
  return true;
}

const char *Settings_TypeName(const SettingDef *it) {
  return !it->count ? "int" : it->names == kOnOff ? "bool" : "enum";
}
