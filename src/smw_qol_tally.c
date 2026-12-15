// Skip the Course Clear tally (SkipTally): the goal sequence ends right after the tape.
//
// Nothing in the game's level end changes. From the frame the goal tape (or goal sphere)
// starts the level end ($1493 set) until the game leaves the level, the frontend runs the
// game's own frames back to back without drawing or pacing them (SmwQol_WantFastForward):
// the walk, the victory pose, COURSE CLEAR, the time bonus counted into the score, the
// bonus stars and the 1-up check all happen in the game's own code, frame by frame, so the
// score, stars and coins come out as they would. The ROM cross-check runs every one of
// those frames as usual. What the player sees: the tape frame, then the fade to the map.
// Boss rooms and switch palaces (their own end cutscene or message) are left alone.
#include <stdio.h>
#include <stdlib.h>

#include "smw_qol.h"
#include "common_rtl.h"
#include "variables.h"

enum {
  kModeInLevel = 0x14,
};

bool SmwQol_WantFastForward(void) {
  return g_qol.skip_tally && misc_game_mode == kModeInLevel && timer_end_level != 0 &&
         !misc_currently_active_boss_end_cutscene && !misc_color_of_palace_switch_pressed1;
}

// Test aid, off unless set: SMW_QOL_LOG_LEVEL_END=1 logs the score, bonus stars, coins and
// lives when the game leaves a level after its level end began (with SkipTally on or off).
void SmwQolTally_AfterFrame(void) {
  static int enabled = -1;
  static bool ending;
  if (enabled < 0)
    enabled = getenv("SMW_QOL_LOG_LEVEL_END") != NULL;
  if (!enabled)
    return;
  if (misc_game_mode == kModeInLevel) {
    ending |= timer_end_level != 0;
    return;
  }
  if (!ending)
    return;
  ending = false;
  uint32 score = (uint32)player_mario_score_hi << 16 | *(uint16 *)&player_mario_score_lo;
  fprintf(stderr, "qol: level end: frame %d mode %02X exit %d score %u0 stars %d coins %d lives %d\n", snes_frame_counter,
          misc_game_mode, misc_exit_level_action, score, player_mario_bonus_stars, player_current_coin_count,
          player_current_life_count + 1);
}
