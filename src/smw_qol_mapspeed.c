// Faster map walking (MapSpeed = 1-4): while Mario walks between overworld tiles, each
// shown game frame runs MapSpeed game frames.
//
// The game's own walk (OwProcess04_PlayerIsMoving) is not changed: the frontend runs the
// extra frames before each normal one, unseen (SmwQol_ExtraFrames), with the same input,
// so the path, the events and the tile Mario stops on are the game's. The ROM cross-check
// runs every frame as usual. Everything on the map moves at that speed during the walk
// (water, clouds, map sprites); it returns to normal on the frame Mario stands still.
#include "smw_qol.h"
#include "smw_rtl.h"
#include "variables.h"

enum {
  kModeShowOverworld = 0x0e,
  kOwProcessPlayerIsMoving = 4,
};

int SmwQolMapSpeed_ExtraFrames(void) {
  if (g_qol.map_speed <= 1 || misc_game_mode != kModeShowOverworld ||
      pointer_current_overworld_process != kOwProcessPlayerIsMoving)
    return 0;
  return g_qol.map_speed - 1;
}
