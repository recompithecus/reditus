#ifndef SMW_SMW_SCREEN_KIND_H_
#define SMW_SMW_SCREEN_KIND_H_

// What each SMW game mode shows, for the screen shape. Pure: no game state.

typedef enum SmwScreenKind {
  kSmwScreen_Unclassed = 0,  // never returned for a mode in the table; the test fails on it
  kSmwScreen_Native,         // keep the native frame (black around): logos, cutscenes, credits, Mode 7
  kSmwScreen_Level,          // a level: Map16 margins, sprites, docked HUD
  kSmwScreen_TitleLevel,     // the title's demo level fills; BG3 (logo, menus) stays centred
  kSmwScreen_Overworld,      // the overworld: the border's star tiling fills the margins
  kSmwScreen_Keep,           // a fade or load between two screens: keeps what was showing
  kSmwScreen_Cutscene,       // a castle or fortress falls (boss-end cutscenes 1-7): the scene's
                             // layers repeat across, its text and sprites keep the native frame
} SmwScreenKind;

enum { kSmwGameModeCount = 0x2a };  // game modes 0x00-0x29

// The kind for game mode `mode`. Modes past the table are native.
SmwScreenKind SmwScreenKind_ForMode(int mode);

// The kind to show this frame: the mode's kind, or `shown` for a fade or load.
SmwScreenKind SmwScreenKind_Next(int mode, SmwScreenKind shown);

#endif  // SMW_SMW_SCREEN_KIND_H_
