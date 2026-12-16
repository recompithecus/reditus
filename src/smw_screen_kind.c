// The reviewed table of SMW game modes for the screen shape (baseline A6: every screen
// classed). Mode names follow kInitAndMainLoop_GameModePtrs in smw_00.c.
#include "smw_screen_kind.h"

#define N kSmwScreen_Native
#define K kSmwScreen_Keep
#define T kSmwScreen_TitleLevel

static const unsigned char kKindByMode[kSmwGameModeCount] = {
  [0x00] = N,  // load Nintendo Presents
  [0x01] = K,  // Nintendo Presents
  [0x02] = K,  // fade: to the title after the logo or after the demo (the demo level stays wide)
  [0x03] = K,  // load the title's level (screen off)
  [0x04] = T,  // prepare the title
  [0x05] = K,  // fade the title in
  [0x06] = T,  // the title's circle opens
  [0x07] = K,  // the title with its attract demo (follows 0x06)
  [0x08] = T,  // file select
  [0x09] = K,  // erase file (follows 0x08)
  [0x0A] = T,  // player select
  [0x0B] = K,  // fade to the overworld
  [0x0C] = kSmwScreen_Overworld,  // load the overworld (latched here, so its fade-in fills)
  [0x0D] = K,  // fade the overworld in
  [0x0E] = kSmwScreen_Overworld,  // the overworld
  [0x0F] = K,  // mosaic fade to a level
  [0x10] = N,  // "Mario Start" message
  [0x11] = K,  // load a sublevel
  [0x12] = kSmwScreen_Level,  // prepare a level
  [0x13] = K,  // mosaic fade into the level
  [0x14] = kSmwScreen_Level,  // in a level
  [0x15] = K,  // fade out of a level
  [0x16] = N,  // load the death or game over message
  [0x17] = K,  // the death or game over message
  [0x18] = K,  // fade out of the boss room (it stays wide)
  [0x19] = K,  // load a boss-end cutscene (screen off): native from here (below)
  [0x1A] = N,  // fade the cutscene in. The castle cutscene is a framed 192x112 picture over
               // black: its layers hold nothing past the frame, so it keeps the native frame.
  [0x1B] = K,  // the cutscene, or the ending cinema
  [0x1C] = N,  // fade
  [0x1D] = K,  // load Yoshi's house (credits)
  [0x1E] = N,  // fade
  [0x1F] = K,  // Yoshi's house (credits)
  [0x20] = N,  // fade
  [0x21] = K,  // delay before the enemy roll call
  [0x22] = N,  // fade
  [0x23] = K,  // load the enemy roll call
  [0x24] = N,  // fade
  [0x25] = K,  // the enemy roll call
  [0x26] = N,  // fade
  [0x27] = K,  // load The End
  [0x28] = N,  // The End
  [0x29] = K,  // The End, idle
};

#undef N
#undef K
#undef T

SmwScreenKind SmwScreenKind_ForMode(int mode) {
  if (mode < 0 || mode >= kSmwGameModeCount)
    return kSmwScreen_Native;
  return (SmwScreenKind)kKindByMode[mode];
}

SmwScreenKind SmwScreenKind_Next(int mode, SmwScreenKind shown) {
  SmwScreenKind k = SmwScreenKind_ForMode(mode);
  if (k == kSmwScreen_Keep)
    return shown == kSmwScreen_Unclassed ? kSmwScreen_Native : shown;
  return k;
}
