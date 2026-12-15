#include "motion_interp.h"

#include <stdlib.h>
#include <string.h>

#include "frame_pacer.h"

enum {
  kPaceWindow = 120,  // presents per check of whether vsync blocks
};

static struct {
  SDL_Renderer *renderer;
  SDL_Texture *step_tex;       // the last logic step's picture
  int max_w, max_h;
  uint8_t *step_buf;
  size_t step_pitch;
  bool step_dirty;             // step_buf changed since the last upload
  MotionClock clock;
  double nominal_hz;
  FramePacer pacer;
  bool paced;
  uint64_t last_present;
  uint64_t pace_window_start;
  int pace_window_count;
  uint32_t snaps;
  MotionLogInfo log;
} g_mi;

static uint64_t PacerNow(void *ctx) { return SDL_GetPerformanceCounter(); }
static void PacerSleepMs(void *ctx, uint32_t ms) { SDL_Delay(ms); }
static void PacerYield(void *ctx) { SDL_Delay(0); }

static double TicksToMs(uint64_t t) {
  return (double)t * 1000.0 / (double)SDL_GetPerformanceFrequency();
}

bool MotionInterp_Init(SDL_Renderer *renderer, double refresh_hz, int max_w, int max_h) {
  g_mi.renderer = renderer;
  g_mi.max_w = max_w;
  g_mi.max_h = max_h;
  g_mi.step_pitch = (size_t)max_w * 4;
  g_mi.step_buf = calloc(g_mi.step_pitch, max_h);
  g_mi.step_tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, max_w, max_h);
  if (!g_mi.step_buf || !g_mi.step_tex) {
    fprintf(stderr, "Motion interpolation: no texture: %s\n", SDL_GetError());
    return false;
  }
  g_mi.nominal_hz = refresh_hz;
  MotionClock_Init(&g_mi.clock, SDL_GetPerformanceFrequency(), kMotionLogicHz, refresh_hz);
  return true;
}

void MotionInterp_Reset(void) {
  MotionClock_Reset(&g_mi.clock);
  g_mi.last_present = 0;
  g_mi.pace_window_count = 0;
}

MotionTick MotionInterp_BeginRefresh(void) {
  uint64_t stamp = g_mi.clock.started && g_mi.last_present ? g_mi.last_present : SDL_GetPerformanceCounter();
  MotionTick tick = MotionClock_Advance(&g_mi.clock, stamp);
  if (tick.snap)
    g_mi.snaps++;
  return tick;
}

uint8_t *MotionInterp_StepBuffer(size_t *pitch) {
  *pitch = g_mi.step_pitch;
  return g_mi.step_buf;
}

void MotionInterp_StepRendered(const MotionPicture *pic) {
  g_mi.step_dirty = true;
}

// Vsync that does not block (a compositor that never throttles) would spin; then a frame
// pacer at the display mode's rate (or 60 Hz) times the refreshes instead. The check uses
// the raw present-to-present time over a window, not the clock's estimate.
static void CheckPacing(uint64_t now) {
  if (g_mi.paced)
    return;
  if (g_mi.pace_window_count++ == 0) {
    g_mi.pace_window_start = now;
    return;
  }
  if (g_mi.pace_window_count <= kPaceWindow)
    return;
  double mean_ms = TicksToMs(now - g_mi.pace_window_start) / kPaceWindow;
  g_mi.pace_window_count = 0;
  double limit_ms = g_mi.nominal_hz > 0 ? 0.6 * 1000.0 / g_mi.nominal_hz : 2.0;
  if (mean_ms >= limit_ms)
    return;
  uint32_t rate = g_mi.nominal_hz > 0 ? (uint32_t)(g_mi.nominal_hz + 0.5) : 60;
  fprintf(stderr, "Motion interpolation: vsync does not block (%.2f ms per present); pacing at %u Hz\n",
          mean_ms, rate);
  FramePacer_Init(&g_mi.pacer, (FramePacerClock){ PacerNow, PacerSleepMs, PacerYield, NULL, SDL_GetPerformanceFrequency() }, rate);
  g_mi.paced = true;
}

void MotionInterp_Present(const MotionPicture *pic, MotionTick tick, MotionRenderFunc *render) {
  uint64_t t0 = SDL_GetPerformanceCounter();
  SDL_Rect src = { 0, 0, pic->width, pic->height };
  if (g_mi.step_dirty) {
    SDL_UpdateTexture(g_mi.step_tex, &src, g_mi.step_buf, (int)g_mi.step_pitch);
    g_mi.step_dirty = false;
  }
  SDL_SetRenderDrawColor(g_mi.renderer, 0, 0, 0, 255);
  SDL_RenderClear(g_mi.renderer);
  SDL_RenderCopy(g_mi.renderer, g_mi.step_tex, &src, &pic->dst);
  uint64_t t1 = SDL_GetPerformanceCounter();
  SDL_RenderPresent(g_mi.renderer);
  if (g_mi.paced)
    FramePacer_Wait(&g_mi.pacer);
  uint64_t t2 = SDL_GetPerformanceCounter();
  g_mi.last_present = t2;
  CheckPacing(t2);
  g_mi.log = (MotionLogInfo){
    .present_ms = TicksToMs(t2 - t1),
    .interp_ms = TicksToMs(t1 - t0),
    .presented_at = t2,
    .snaps = g_mi.snaps,
    .paced = g_mi.paced,
    .refresh_hz = MotionClock_RefreshHz(&g_mi.clock),
  };
}

MotionLogInfo MotionInterp_LogInfo(void) {
  return g_mi.log;
}

const MotionClock *MotionInterp_Clock(void) {
  return &g_mi.clock;
}
