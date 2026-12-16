// The options menu's settings: see qol_menu_items.h.
#include "qol_menu_items.h"

#include <stdio.h>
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
  { id, page, label, 2, kOnOff, kOnOffIni, 0, 1, 1, apply, note, sec, key }
#define HIDE_ITEM(id, label) \
  { id, kMenuPagePicture, label, 2, kOnOff, kOnOffIni, 0, 1, 1, kApplyNow, "HUD GROUP SHOWN OR HIDDEN", "Enhancements", "HudHide" }

static const MenuItem kItems[kMI_Count] = {
  BOOL_ITEM(kMI_SaveAfterLevel, kMenuPagePlay, "SAVE AFTER EACH EXIT", kApplyNow, "NO PROMPT, A SHORT SAVED", "Enhancements", "SaveAfterLevel"),
  BOOL_ITEM(kMI_Retry, kMenuPagePlay, "RETRY ON DEATH", kApplyNow, "LEVEL AGAIN, NO MAP WALK", "Enhancements", "Retry"),
  BOOL_ITEM(kMI_SkipTally, kMenuPagePlay, "SKIP COURSE CLEAR", kApplyNow, "BONUS STILL COUNTED", "Enhancements", "SkipTally"),
  BOOL_ITEM(kMI_SkipSeenMessages, kMenuPagePlay, "SKIP READ MESSAGES", kApplyNow, "A READ MESSAGE CLOSES", "Enhancements", "SkipSeenMessages"),
  BOOL_ITEM(kMI_ExitAnywhere, kMenuPagePlay, "EXIT ANY LEVEL", kApplyNow, "PAUSE, THEN SELECT", "Enhancements", "ExitAnywhere"),
  { kMI_MapSpeed, kMenuPagePlay, "MAP WALK SPEED", 0, NULL, NULL, 1, 4, 1, kApplyNow, "1 IS THE GAME SPEED", "Enhancements", "MapSpeed" },
  BOOL_ITEM(kMI_Rewind, kMenuPagePlay, "REWIND", kApplyNow, "HOLD THE LEFT TRIGGER", "Enhancements", "Rewind"),
  { kMI_RewindSeconds, kMenuPagePlay, "REWIND SECONDS", 0, NULL, NULL, 5, 60, 5, kApplyNow, "HOW FAR BACK", "Enhancements", "RewindSeconds" },
  BOOL_ITEM(kMI_Continue, kMenuPagePlay, "CONTINUE AT START", kApplyNextLaunch, "APPLIES AT NEXT START", "Enhancements", "Continue"),
  BOOL_ITEM(kMI_SkipIntro, kMenuPagePlay, "SKIP INTRO", kApplyNow, "LOGO WAIT AT NEXT START", "Enhancements", "SkipIntro"),

  { kMI_ScreenShape, kMenuPagePicture, "SCREEN SHAPE", 2, kShape, kShapeIni, 0, 1, 1, kApplyNow, "FILL SHOWS MORE LEVEL", "Graphics", "ScreenShape" },
  BOOL_ITEM(kMI_Motion, kMenuPagePicture, "SMOOTH MOTION", kApplyNow, "BLENDS FRAMES TO THE SCREEN", "Graphics", "MotionInterpolation"),
  { kMI_Crt, kMenuPagePicture, "CRT LOOK", 3, kCrt, kCrtIni, 0, 2, 1, kApplyNow, "SCANLINES OR A CURVED CRT", "Enhancements", "Crt" },
  BOOL_ITEM(kMI_NativeToggle, kMenuPagePicture, "NATIVE FRAME BUTTON", kApplyNow, "RIGHT TRIGGER SHOWS 256X224", "Enhancements", "NativeToggle"),
  { kMI_Hud, kMenuPagePicture, "HUD", 3, kHud, kHudIni, 0, 2, 1, kApplyNow, "MINIMAL HIDES 3 GROUPS", "Enhancements", "Hud" },
  HIDE_ITEM(kMI_HideLives, "HIDE LIVES"),
  HIDE_ITEM(kMI_HideBonus, "HIDE BONUS STARS"),
  HIDE_ITEM(kMI_HideItem, "HIDE ITEM BOX"),
  HIDE_ITEM(kMI_HideTime, "HIDE TIME"),
  HIDE_ITEM(kMI_HideCoins, "HIDE COINS"),
  HIDE_ITEM(kMI_HideScore, "HIDE SCORE"),
  HIDE_ITEM(kMI_HideYoshiCoins, "HIDE DRAGON COINS"),

  { kMI_MusicVolume, kMenuPageSound, "MUSIC", 0, NULL, NULL, 0, 100, 10, kApplyNow, "FANFARES ARE MUSIC", "Enhancements", "MusicVolume" },
  { kMI_SfxVolume, kMenuPageSound, "SOUND EFFECTS", 0, NULL, NULL, 0, 100, 10, kApplyNow, "JUMPS, COINS, STOMPS", "Enhancements", "SfxVolume" },
  BOOL_ITEM(kMI_Mono, kMenuPageSound, "MONO", kApplyNow, "LEFT AND RIGHT THE SAME", "Enhancements", "Mono"),

  BOOL_ITEM(kMI_PlayTime, kMenuPageExtras, "PLAY TIME", kApplyNow, "IN THE CHECKLIST", "Enhancements", "PlayTime"),
  BOOL_ITEM(kMI_Achievements, kMenuPageExtras, "ACHIEVEMENTS", kApplyNow, "ON THIS MACHINE ONLY", "Enhancements", "Achievements"),
  BOOL_ITEM(kMI_Checklist, kMenuPageExtras, "CHECKLIST", kApplyNextLaunch, "SELECT ON THE MAP", "Collectibles", "Checklist"),
  { kMI_Coins, kMenuPageExtras, "DRAGON COINS", 4, kCoins, kCoinsIni, 0, 3, 1, kApplyNextLevel, "COINS TAKEN STAY TAKEN", "Collectibles", "Coins" },
  BOOL_ITEM(kMI_Banner, kMenuPageExtras, "COINS ON MAP BANNER", kApplyNextLaunch, "BESIDE THE LEVEL NAME", "Collectibles", "Banner"),
  BOOL_ITEM(kMI_CollectHud, kMenuPageExtras, "COINS IN HUD", kApplyNextLaunch, "WHICH COINS ARE TAKEN", "Collectibles", "Hud"),
  BOOL_ITEM(kMI_Marks, kMenuPageExtras, "DONE MARKS", kApplyNextLaunch, "A STAR ON DONE LEVELS", "Collectibles", "Marks"),
  BOOL_ITEM(kMI_Tracker, kMenuPageExtras, "TRACKER", kApplyNextLaunch, "FOR A SECOND SCREEN", "Collectibles", "Tracker"),
  BOOL_ITEM(kMI_CompanionPort, kMenuPageExtras, "COMPANION PORT", kApplyNextLaunch, "LOCAL SOCKET, READ ONLY", "Enhancements", "CompanionPort"),
  BOOL_ITEM(kMI_CompanionWrites, kMenuPageExtras, "COMPANION WRITES", kApplyNextLaunch, "SAVES BACKED UP FIRST", "Enhancements", "CompanionWrites"),

  BOOL_ITEM(kMI_Coop, kMenuPageTwoPlayer, "TWO PLAYERS AT ONCE", kApplyNextLevel, "SECOND PAD JOINS IN LEVELS", "Coop", "Enabled"),
};

static const char *const kPageNames[kMenuPages] = { "PLAY", "PICTURE", "SOUND", "EXTRAS", "TWO PLAYER" };

const MenuItem *Menu_Item(MenuItemId id) {
  return id >= 0 && id < kMI_Count ? &kItems[id] : NULL;
}

int Menu_PageItems(int page, const MenuItem **out, int max) {
  int n = 0;
  for (int i = 0; i < kMI_Count && n < max; i++)
    if (kItems[i].page == page)
      out[n++] = &kItems[i];
  return n;
}

const char *Menu_PageName(int page) {
  return page >= 0 && page < kMenuPages ? kPageNames[page] : "";
}

void Menu_FormatValue(const MenuItem *it, int value, char *out, int cap) {
  if (it->count)
    snprintf(out, (size_t)cap, "%s", it->names[value >= 0 && value < it->count ? value : 0]);
  else
    snprintf(out, (size_t)cap, "%d", value);
}

void Menu_IniValue(const MenuItem *it, int value, char *out, int cap) {
  if (it->count)
    snprintf(out, (size_t)cap, "%s", it->ini_names[value >= 0 && value < it->count ? value : 0]);
  else
    snprintf(out, (size_t)cap, "%d", value);
}

int Menu_Step(const MenuItem *it, int value, int dir) {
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

int Menu_MaxRows(void) {
  int most = 0;
  for (int page = 0; page < kMenuPages; page++) {
    const MenuItem *items[kMI_Count];
    int n = Menu_PageItems(page, items, kMI_Count);
    most = n > most ? n : most;
  }
  return most;
}

void Menu_PageWidths(int page, int *label_chars, int *value_chars) {
  const MenuItem *items[kMI_Count];
  int n = 0;
  for (int i = 0; i < kMI_Count; i++)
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
