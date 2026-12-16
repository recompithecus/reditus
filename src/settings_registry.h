#ifndef SMW_SETTINGS_REGISTRY_H_
#define SMW_SETTINGS_REGISTRY_H_

// The settings registry: every live setting (ScreenShape, MotionInterpolation and the
// [Enhancements], [Collectibles] and [Coop] keys) with its key, type, page, label in the
// game font, default, value names and when it applies. Pure: the values are ints; the
// settings service (smw_settings.c) binds each id to the setting, and its clients (the
// options menu, the companion port, the ini at start) go through that service.

#include <stdbool.h>

enum {
  kSettingsPagePlay, kSettingsPagePicture, kSettingsPageSound, kSettingsPageExtras, kSettingsPageTwoPlayer, kSettingsPages,
};

typedef enum SettingApply {
  kApplyNow,         // applies at once
  kApplyNextLevel,   // the level in play keeps the old value
  kApplyNextLaunch,  // used when the game starts
} SettingApply;

typedef enum SettingId {
  kSet_SaveAfterLevel, kSet_Retry, kSet_SkipTally, kSet_SkipSeenMessages, kSet_ExitAnywhere, kSet_MapSpeed,
  kSet_Rewind, kSet_RewindSeconds, kSet_Continue, kSet_SkipIntro,
  kSet_ScreenShape, kSet_Motion, kSet_Crt, kSet_NativeToggle, kSet_Hud,
  kSet_HideLives, kSet_HideBonus, kSet_HideItem, kSet_HideTime, kSet_HideCoins, kSet_HideScore, kSet_HideYoshiCoins,
  kSet_MusicVolume, kSet_SfxVolume, kSet_Mono,
  kSet_PlayTime, kSet_Achievements, kSet_Checklist, kSet_Coins, kSet_Banner, kSet_CollectHud, kSet_Marks, kSet_Tracker,
  kSet_CompanionPort, kSet_CompanionWrites, kSet_CompanionSettings,
  kSet_Coop, kSet_CatchUp, kSet_Markers,
  kSet_Count,
} SettingId;

typedef struct SettingDef {
  SettingId id;
  int def;                      // the default (the game as shipped)
  int page;
  const char *label;            // in the game's font: A-Z, 0-9, space . , - !
  int count;                    // choices (names) or, for numbers, 0
  const char *const *names;     // shown names (upper case) of the choices
  const char *const *ini_names; // the same choices as the ini writes them
  int min, max, step;           // numbers
  SettingApply apply;
  const char *note;             // what it does, shown when selected: up to 2 rows of 25 glyphs (wrapped at
                                // spaces), 1 row when it does not apply at once (the second says when)
  const char *section, *key;    // where it lives in the ini (HudHide: one key for 7 rows)
} SettingDef;

const SettingDef *Settings_Def(SettingId id);
// The page's items in order; returns how many.
int Settings_PageDefs(int page, const SettingDef **out, int max);
const char *Settings_PageName(int page);
// The value as shown ("ON", "SCANLINES", "70"), and as the ini writes it.
void Settings_FormatValue(const SettingDef *it, int value, char *out, int cap);
void Settings_IniValue(const SettingDef *it, int value, char *out, int cap);
// The next value one step left (dir -1) or right (dir +1); choices and ON/OFF wrap.
int Settings_Step(const SettingDef *it, int value, int dir);
// The key clients name it by: "Section.Key" ("Enhancements.Crt", "Graphics.ScreenShape",
// "Coop.Enabled"); the seven HUD groups are "Enhancements.HudHide.<Group>".
void Settings_KeyName(const SettingDef *it, char *out, int cap);
// The setting with that key (any case), or NULL.
const SettingDef *Settings_Find(const char *key);
// A value as text: ON/OFF, On/Off, true/false, 1/0 for ON/OFF; a choice by its shown or
// ini name (any case) or its index; a number in range (snapped to the step). False when it
// is none of these.
bool Settings_ParseValue(const SettingDef *it, const char *text, int *out);
// "bool", "int" or "enum".
const char *Settings_TypeName(const SettingDef *it);

// The label as shown: the full form, or the narrow form when short_form (and it has one).
const char *Settings_Label(const SettingDef *it, bool short_form);
// Longest full label, short label and value on a page (page -1: on any page), in glyphs, and
// the most rows any page has: the window keeps one size across pages, as the game's boxes do.
void Settings_PageWidths(int page, int *label_chars, int *short_chars, int *value_chars);
int Settings_MaxRows(void);

#endif  // SMW_SETTINGS_REGISTRY_H_
