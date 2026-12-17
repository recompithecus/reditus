// Exit any level from pause (ExitAnywhere): Start, then Select, leaves any level, not only
// a beaten one, with the game's own outcome for that exit (no progress credited).
//
// The game's pause code (GameMode14_InLevel) leaves a level when it is paused, Select is
// held, the level's tile is beaten ($1EA2 bit 7) and no exit is pending: it sets the exit
// action 0x80 (no event), counts the roll call and sets mode 0x0B (fade to the map). For a
// level that is not beaten, the same three writes are made between frames, recorded
// (SmwQol_ApplyRecorded), so the ROM cross-check runs both sides from the same RAM. A
// beaten level keeps the game's own path. The map then does what it does after any such
// exit (a reached midway point is kept, as the game keeps it).
#include <stdio.h>

#include "smw_qol.h"
#include "smw_rtl.h"
#include "variables.h"

enum {
  kModeFadeToOverworld = 0x0b,
  kModeInLevel = 0x14,
  kButtonSelect = 0x20,  // io_controller_hold1
  kTileBeaten = 0x80,
  kExitNoEvent = 0x80,
};

static void ExitLevel(void *ctx) {
  // As GameMode14_InLevel's paused Start+Select exit.
  misc_exit_level_action = kExitNoEvent;
  ++counter_enemy_rollcall_screen;
  misc_game_mode = kModeFadeToOverworld;
}

void SmwQolExit_BeforeFrame(void) {
  if (misc_game_mode != kModeInLevel || !flag_pause || !(io_controller_hold1 & kButtonSelect) ||
      (ow_level_tile_settings[ow_level_number_lo] & kTileBeaten) || (int8)misc_exit_level_action > 0 ||
      misc_intro_level_flag)
    return;
  SmwQol_ApplyRecorded(&ExitLevel, NULL);
  fprintf(stderr, "qol: left level %02X from pause at frame %d\n", ow_level_number_lo, snes_frame_counter);
}
