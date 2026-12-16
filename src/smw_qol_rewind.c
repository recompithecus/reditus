// Rewind (Rewind, RewindSeconds): hold the Rewind button (pad: left trigger L2, which the
// SNES pad has no button for; keyboard: e) to step the game back up to RewindSeconds, then
// let go to play on from there.
//
// Every kRewindEvery game frames the whole game state (RtlSaveState: RAM, PPU, DMA, CPU,
// APU and the sound driver, the snapshot format without the replay log) goes into a
// rewind buffer (rewind.c: XOR deltas, run-length coded). While the button is held, each
// shown frame loads the state before (RtlLoadState) and shows it; the game does not run.
// Both sides of the ROM cross-check load from that state (the ROM side's CPU and PPU are
// in it), so the check goes on after a rewind. Motion interpolation snaps to the loaded
// picture. When the button is let go after a rewind, the replay log starts over from that
// state (RtlClearKeyLog), so a later snapshot or replay starts from the rewound game.
//
// Collectibles are not rewound: a dragon coin taken stays remembered in the sidecar even
// when the rewind goes back to before it was taken (it is collected once, like a coin
// taken in a level that is then left).
#include <stdio.h>
#include <stdlib.h>
#include <SDL.h>

#include "smw_qol.h"
#include "common_rtl.h"
#include "rewind.h"
#include "util.h"

enum {
  kRewindEvery = 2,               // game frames between recorded states
  kRewindMaxBytes = 96 << 20,     // memory cap for the deltas
};

static Rewind g_rewind;
static ByteArray g_state;
static int g_frames;
static bool g_rewound;
// Timing (SMW_QOL_REWIND_STATS=1): per 600 recorded states, the record time.
static double g_rec_ms[600];
static int g_rec_n;

static void Init(void) {
  if (g_rewind.ring)
    return;
  int seconds = g_qol.rewind_seconds ? g_qol.rewind_seconds : 10;
  Rewind_Init(&g_rewind, seconds * 60 / kRewindEvery, kRewindMaxBytes);
}

static int CompareDouble(const void *a, const void *b) {
  double x = *(const double *)a, y = *(const double *)b;
  return x < y ? -1 : x > y;
}

static void Stats(double ms) {
  static int enabled = -1;
  if (enabled < 0)
    enabled = getenv("SMW_QOL_REWIND_STATS") != NULL;
  if (!enabled)
    return;
  g_rec_ms[g_rec_n++] = ms;
  if (g_rec_n < 600)
    return;
  qsort(g_rec_ms, g_rec_n, sizeof(double), CompareDouble);
  fprintf(stderr, "qol: rewind record: state %zu B, median %.3f ms, max %.3f ms, %d steps held, %zu B of deltas\n",
          g_rewind.state_size, g_rec_ms[g_rec_n / 2], g_rec_ms[g_rec_n - 1], Rewind_Steps(&g_rewind), g_rewind.bytes);
  g_rec_n = 0;
}

void SmwQolRewind_AfterFrame(void) {
  Init();
  if (++g_frames < kRewindEvery)
    return;
  g_frames = 0;
  uint64 t = SDL_GetPerformanceCounter();
  RtlSaveState(&g_state);
  Rewind_Push(&g_rewind, g_state.data, g_state.size);
  Stats((double)(SDL_GetPerformanceCounter() - t) * 1000.0 / (double)SDL_GetPerformanceFrequency());
}

bool SmwQolRewind_StepBack(void) {
  Init();
  const uint8 *s = Rewind_Back(&g_rewind);
  if (!s)
    return false;
  RtlLoadState(s, g_rewind.state_size);
  SmwQol_AfterStateLoad();
  g_rewound = true;
  g_frames = 0;
  return true;
}

// A new length (the options menu): the buffer starts over at that length.
void SmwQolRewind_Restart(void) {
  Rewind_Free(&g_rewind);
  g_frames = 0;
}

void SmwQolRewind_Resume(void) {
  if (!g_rewound)
    return;
  g_rewound = false;
  RtlClearKeyLog();
  fprintf(stderr, "qol: rewind: resumed at frame %d, %d steps left\n", snes_frame_counter, Rewind_Steps(&g_rewind));
}
