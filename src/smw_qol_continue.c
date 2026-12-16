// Continue (recomp baseline B2): with Continue on, the launch goes from "Nintendo
// Presents" straight to the overworld of the newest save, with no input.
//
// It calls the routines the game itself runs on the way there, in their order, on RAM
// between two frames (SmwQol_ApplyRecorded, so the ROM cross-check and a replay see the
// same RAM):
//   GameMode01_ShowNintendoPresents' end   GraphicsDecompressionRoutines_DecompressGFX32And33
//   GameMode07 InitializeFileSelect        ResetSpritesFunc, HDMA off, InitializeSaveData
//   GameMode08_FileSelect (file chosen)    GameMode08_FileSelect_LoadFile
//   GameMode0A_PlayerSelect (1 player)     LoadSaveBufferData, LoadOverworldLayer2AndEventsTilemaps,
//                                          GameMode0A_PlayerSelect_Entry2
// Entry2 leaves game mode 0x0B (fade to the overworld), the same mode the player select
// leaves, so from there on the game runs as it does after a player's own choice. No
// button press is made or faked. With no save in any file the title runs as usual.
#include <stdio.h>
#include <string.h>

#include "smw_qol.h"
#include "common_rtl.h"
#include "funcs.h"
#include "smw_rtl.h"
#include "variables.h"

void ResetSpritesFunc(int wh);

enum {
  kModeShowNintendoPresents = 0x01,
  kModeShowOverworld = 0x0e,
  kSaveExitCount = 140,  // the file's exit count, shown in the file select
};

static enum { kPending, kLoading, kDone } g_state;
static int g_file = -1;

// The file the game saved last (sidecar), else the file with the most exits, else -1.
int SmwQolContinue_NewestFile(void) {
  int best = -1, best_exits = -1;
  for (int k = 0; k < kQolFiles; k++) {
    uint16 first = BufferFileSelectText_009DB5((uint8)k).first;
    if (first == 0xffff)
      continue;
    if (k == g_qol_save.last_file)
      return k;
    int exits = g_sram[first + kSaveExitCount];
    if (exits > best_exits)
      best = k, best_exits = exits;
  }
  return best;
}

static void LoadNewest(void *ctx) {
  uint8 file = *(uint8 *)ctx;
  GraphicsDecompressionRoutines_DecompressGFX32And33();
  ResetSpritesFunc(0);
  mirror_hdmaenable = 0;
  misc_intro_level_flag = 0xe9;
  InitializeSaveData();
  GameMode08_FileSelect_LoadFile(file);
  flag_two_player_game = 0;
  LoadSaveBufferData();
  LoadOverworldLayer2AndEventsTilemaps();
  GameMode0A_PlayerSelect_Entry2();
}

void SmwQolContinue_BeforeFrame(void) {
  if (g_state != kPending || misc_game_mode != kModeShowNintendoPresents)
    return;
  g_file = SmwQolContinue_NewestFile();
  if (g_file < 0) {
    fprintf(stderr, "qol: continue: no save; the title runs as usual\n");
    g_state = kDone;
    return;
  }
  uint8 file = (uint8)g_file;
  SmwQol_ApplyRecorded(&LoadNewest, &file);
  fprintf(stderr, "qol: continue: file %c loaded at frame %d\n", 'A' + g_file, snes_frame_counter);
  g_state = kLoading;
}

void SmwQolContinue_AfterFrame(void) {
  if (g_state == kLoading && misc_game_mode == kModeShowOverworld) {
    fprintf(stderr, "qol: continue: overworld of file %c at frame %d (%.2f s of game time)\n", 'A' + g_file,
            snes_frame_counter, snes_frame_counter / 60.0988);
    g_state = kDone;
  }
}
