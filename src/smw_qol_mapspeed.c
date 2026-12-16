// Faster map walking (MapSpeed = 1-4): while Mario walks between overworld tiles, each
// shown game frame runs MapSpeed game frames.
//
// The game's own walk (OwProcess04_PlayerIsMoving) is not changed: the frontend runs the
// extra frames before each normal one, unseen (SmwQol_ExtraFrames), with the same input,
// so the path, the events and the tile Mario stops on are the game's. The ROM cross-check
// runs every frame as usual. Everything on the map moves at that speed during the walk
// (water, clouds, map sprites); it returns to normal on the frame Mario stands still.
#include <stdio.h>
#include <stdlib.h>
#include <SDL.h>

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

// Test aid, off unless set: SMW_QOL_LOG_WALK=1 logs each walk between map tiles (the
// frames from the first in process 4 to the first after it).
void SmwQolMapSpeed_AfterFrame(void) {
  static int enabled = -1, start = -1;
  static uint32 start_ms;
  if (enabled < 0)
    enabled = getenv("SMW_QOL_LOG_WALK") != NULL;
  if (!enabled)
    return;
  bool walking = misc_game_mode == kModeShowOverworld && pointer_current_overworld_process == kOwProcessPlayerIsMoving;
  if (walking && start < 0) {
    start = snes_frame_counter;
    start_ms = SDL_GetTicks();
  } else if (!walking && start >= 0) {
    fprintf(stderr, "qol: map walk: %d game frames (frame %d to %d) in %u ms, MapSpeed %d\n", snes_frame_counter - start,
            start, snes_frame_counter, SDL_GetTicks() - start_ms, g_qol.map_speed ? g_qol.map_speed : 1);
    start = -1;
  }
}
