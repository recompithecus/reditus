// Retry (Retry): after a death the level starts again at once, from its start or from the
// midway point (whichever the game would use), with no walk back over the overworld.
//
// The game's own death (PlayerState09_Death) still runs: the death jump, and a life lost
// (the game's rule). It ends by setting game mode 0x0B (fade to the overworld). Let the
// normal fade finish with the old level still intact. At the boundary before the
// overworld load, prepare re-entry and resume at the already faded level load:
//   GameMode0C_LoadOverworld        ClearOverworldAndCutsceneRAM, LoadOverworldLayer1AndEvents;
//                                   players_* from player_current_*
//   OwProcess00_OverworldEntry...   the midway point into the level's tile ($1EA2 bit 6)
//   the overworld's level entry     player_current_* from players_*; exit action 0; music fade
// The level load then picks the start or the midway entrance from that tile bit, as it does
// after the overworld. RAM changes are recorded (SmwQol_ApplyRecorded), so the ROM
// cross-check runs both sides from the same RAM. Game over, time up and two-player games
// keep the game's own path.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "smw_qol.h"
#include "funcs.h"
#include "smw_rtl.h"
#include "variables.h"

enum {
  kModeFadeToOverworld = 0x0b,
  kModeLoadOverworld = 0x0c,
  kModeLevelStart = 0x10,
  kModeInLevel = 0x14,
  kPlayerStateDeath = 9,
  kExitDeath = 0x80,
  kTileMidway = 0x40,
};

static uint8 g_prev_mode;

static void RestartLevel(void *ctx) {
  uint8 c = player_current_character;
  // GameMode0C_LoadOverworld: the level's RAM goes, the player's state is kept per player.
  bool midway = flag_got_midpoint != 0;
  ClearOverworldAndCutsceneRAM();
  // As in GameMode0C_LoadOverworld: forget death's $ff. Otherwise the
  // header preserves bit 7 and the level loader skips its music request.
  misc_music_register_backup = 0;
  // The overworld's layer 1 and its level number per tile ($7E:D000, which the level's
  // Map16 overwrote): the level load reads the level to enter from it.
  LoadOverworldLayer1AndEvents();
  players_lives[c] = player_current_life_count;
  players_power_up[c] = player_current_power_up;
  players_coins[c] = player_current_coin_count;
  players_has_yoshi[c] = yoshi_carry_over_levels_flag ? yoshi_current_yoshi_color : 0;
  players_item_box[c] = player_current_item_box;
  // OwProcess00_OverworldEntryInitialization: a death after the midway point marks the
  // level's tile, so the next entry starts there.
  if (midway)
    ow_level_tile_settings[ow_level_number_lo] |= kTileMidway;
  flag_got_midpoint = 0;
  // The overworld's level entry (GameMode0E, standing on a level tile, A pressed).
  player_current_coin_count = players_coins[c];
  player_current_life_count = players_lives[c];
  player_current_power_up = players_power_up[c];
  yoshi_carry_over_levels_flag = players_has_yoshi[c];
  yoshi_current_yoshi_color = yoshi_carry_over_levels_flag;
  player_riding_yoshi_flag = yoshi_carry_over_levels_flag;
  player_current_item_box = players_item_box[c];
  misc_exit_level_action = 0;
  timer_keep_game_mode_active = 2;
  io_music_ch1 = 0x80;
  // The overworld's mosaic fade into a level (0x0F) leaves the mosaic at its largest; the
  // level's fade-in (0x13) takes it down by 0x10 a frame to none. The fade to the overworld
  // (0x0B) before this is a brightness fade only, so without this the fade-in wrapped
  // from 0 and stopped at size 2: the whole level after a Retry was drawn 2x2 mosaic.
  mirror_mosaic_size_and_bgenable = 0xf0;
  misc_game_mode = kModeLevelStart;
}

static void Kill(void *ctx) {
  if (getenv("SMW_TEST_DIE_MIDWAY"))
    flag_got_midpoint = 1;  // as the midway tape does
  DamagePlayer_Kill();
}

// Test aid, off unless set: SMW_TEST_DIE_AT=F[,F...] kills the player in a level at logic
// frame F through the game's own DamagePlayer_Kill (between frames, recorded); with
// SMW_TEST_DIE_MIDWAY=1 the midway point counts as reached first.
void SmwQolRetry_TestAid(void) {
  static const char *at;
  static bool read;
  if (!read)
    read = true, at = getenv("SMW_TEST_DIE_AT");
  for (const char *w = at; w && *w; w = strchr(w, ',') ? strchr(w, ',') + 1 : "") {
    if (atoi(w) == snes_frame_counter && misc_game_mode == kModeInLevel && player_current_state != kPlayerStateDeath) {
      SmwQol_ApplyRecorded(&Kill, NULL);
      fprintf(stderr, "qol: test aid: player killed at frame %d\n", snes_frame_counter);
    }
  }
}

void SmwQolRetry_BeforeFrame(void) {
  uint8 prev = g_prev_mode;
  g_prev_mode = misc_game_mode;
  if (misc_game_mode != kModeLoadOverworld || prev != kModeFadeToOverworld)
    return;
  // Only a death with lives left (not a game over, a time-up message or a pause exit) in
  // a one-player game.
  if (player_current_state != kPlayerStateDeath || misc_exit_level_action != kExitDeath ||
      (int8)player_current_life_count < 0 || flag_show_continue_and_end || flag_two_player_game)
    return;
  uint8 level = ow_level_number_lo;
  bool midway = flag_got_midpoint != 0;
  SmwQol_ApplyRecorded(&RestartLevel, NULL);
  g_prev_mode = misc_game_mode;
  fprintf(stderr, "qol: retry level %02X from the %s at frame %d, lives %d\n", level, midway ? "midway point" : "start",
          snes_frame_counter, player_current_life_count + 1);
}
