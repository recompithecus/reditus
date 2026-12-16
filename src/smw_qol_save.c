// Save after every level (SaveAfterLevel): every cleared exit, normal or secret, saves
// through the game's own SaveGame ($009BC9), with no prompt, and a toast says "SAVED".
//
// How, in two steps:
// 1. On the overworld the game handles a beaten level in OwProcess02_HandleLevelBeaten. It
//    copies the progress into the save buffer and asks for the save prompt only when the
//    player stands on a save tile (a castle, a switch palace, Lunar Magic's save flag).
//    With the setting on, a hook there treats every cleared exit as a save tile, so the
//    game itself fills the save buffer as it does before its own prompt. The ROM has no
//    hook, so that one frame runs as C only (SmwQolSave_WantMineOnly).
// 2. When the game then opens the save prompt (pointer_display_overworld_prompt = 5, set by
//    UpdateSaveBuffer once the path events are done), the prompt is replaced, between two
//    frames, by what its "save" choice does: SaveGame(). The prompt never opens. RAM
//    changes are recorded (SmwQol_ApplyRecorded); SaveGame writes saves/<title>.srm in the
//    game's own format, so the file stays byte-compatible with the game.
// 3. When no path event follows the exit (a level cleared again, an exit already found),
//    OwEventProcess00_CheckIfEventShouldRun sends the game to the save tiles' way only on
//    a save tile (exit action 0xE0, which saves at once in HandleLevelBeaten) and skips the
//    rest. A hook there takes that way for every cleared exit (that frame runs as C only
//    too). As a last resort, when Mario stands still with a save still pending
//    (flag_show_save_prompt), UpdateSaveBuffer and SaveGame run between frames.
// A death or a Start+Select exit (misc_exit_level_action not 1-127) saves nothing, as in
// the game.
#include <stdio.h>

#include "smw_qol.h"
#include "funcs.h"
#include "smw_rtl.h"
#include "variables.h"

enum {
  kModeShowOverworld = 0x0e,
  kOwProcessLevelBeaten = 2,
  kPromptSave = 5,
  kOwProcessStandingStill = 3,
};

enum { kExitSaveTile = 0xe0, kOwProcessActivateEvents = 1 };

// A cleared exit (1-127), or the save tiles' way it was sent (0xE0).
static bool ClearedExit(void) {
  return (int8)misc_exit_level_action > 0 || misc_exit_level_action == kExitSaveTile;
}

bool SmwQol_SaveEveryExit(void) {
  return g_qol.save_every_exit && ClearedExit();
}

bool SmwQolSave_WantMineOnly(void) {
  return misc_game_mode == kModeShowOverworld && ClearedExit() &&
         (pointer_current_overworld_process == kOwProcessLevelBeaten ||
          (pointer_current_overworld_process == kOwProcessActivateEvents && pointer_overworld_event_process == 0));
}

static void SaveInsteadOfPrompt(void *ctx) {
  SaveGame();
  pointer_display_overworld_prompt = 0;
}

static void SavePending(void *ctx) {
  UpdateSaveBuffer();
  SaveGame();
  pointer_display_overworld_prompt = 0;
}

void SmwQolSave_BeforeFrame(void) {
  if (misc_game_mode == kModeShowOverworld && pointer_current_overworld_process == kOwProcessStandingStill &&
      flag_show_save_prompt && !pointer_display_overworld_prompt) {
    SmwQol_ApplyRecorded(&SavePending, NULL);
    fprintf(stderr, "qol: saved file %c at frame %d (no path event)\n", 'A' + misc_current_save_file, snes_frame_counter);
    SmwQolToast_Show("SAVED");
    return;
  }
  if (misc_game_mode != kModeShowOverworld || pointer_display_overworld_prompt != kPromptSave)
    return;
  SmwQol_ApplyRecorded(&SaveInsteadOfPrompt, NULL);
  fprintf(stderr, "qol: saved file %c at frame %d (exit action %d)\n", 'A' + misc_current_save_file,
          snes_frame_counter, misc_exit_level_action);
  SmwQolToast_Show("SAVED");
}
