#ifndef SMW_QOL_MENU_ITEMS_H_
#define SMW_QOL_MENU_ITEMS_H_

// The options menu's settings: pages, labels, values and ini keys. Pure (the values are
// ints; smw_qol_menu.c binds each id to the setting it changes).

#include <stdbool.h>

enum {
  kMenuPagePlay, kMenuPagePicture, kMenuPageSound, kMenuPageExtras, kMenuPageTwoPlayer, kMenuPages,
};

typedef enum MenuApply {
  kApplyNow,         // applies at once
  kApplyNextLevel,   // the level in play keeps the old value
  kApplyNextLaunch,  // used when the game starts
} MenuApply;

typedef enum MenuItemId {
  kMI_SaveAfterLevel, kMI_Retry, kMI_SkipTally, kMI_SkipSeenMessages, kMI_ExitAnywhere, kMI_MapSpeed,
  kMI_Rewind, kMI_RewindSeconds, kMI_Continue, kMI_SkipIntro,
  kMI_ScreenShape, kMI_Motion, kMI_Crt, kMI_NativeToggle, kMI_Hud,
  kMI_HideLives, kMI_HideBonus, kMI_HideItem, kMI_HideTime, kMI_HideCoins, kMI_HideScore, kMI_HideYoshiCoins,
  kMI_MusicVolume, kMI_SfxVolume, kMI_Mono,
  kMI_PlayTime, kMI_Achievements, kMI_Checklist, kMI_Coins, kMI_Banner, kMI_CollectHud, kMI_Marks, kMI_Tracker,
  kMI_CompanionPort, kMI_CompanionWrites,
  kMI_Coop,
  kMI_Count,
} MenuItemId;

typedef struct MenuItem {
  MenuItemId id;
  int page;
  const char *label;            // in the game's font: A-Z, 0-9, space . , - !
  int count;                    // choices (names) or, for numbers, 0
  const char *const *names;     // shown names (upper case) of the choices
  const char *const *ini_names; // the same choices as the ini writes them
  int min, max, step;           // numbers
  MenuApply apply;
  const char *note;             // one line about it, shown when selected (<= 26 glyphs)
  const char *section, *key;    // where it lives in the ini (HudHide: one key for 7 rows)
} MenuItem;

const MenuItem *Menu_Item(MenuItemId id);
// The page's items in order; returns how many.
int Menu_PageItems(int page, const MenuItem **out, int max);
const char *Menu_PageName(int page);
// The value as shown ("ON", "SCANLINES", "70"), and as the ini writes it.
void Menu_FormatValue(const MenuItem *it, int value, char *out, int cap);
void Menu_IniValue(const MenuItem *it, int value, char *out, int cap);
// The next value one step left (dir -1) or right (dir +1); choices and ON/OFF wrap.
int Menu_Step(const MenuItem *it, int value, int dir);
// Longest label and value on a page (page -1: on any page), in glyphs, and the most rows
// any page has: the window keeps one size across pages, as the game's boxes do.
void Menu_PageWidths(int page, int *label_chars, int *value_chars);
int Menu_MaxRows(void);

#endif  // SMW_QOL_MENU_ITEMS_H_
