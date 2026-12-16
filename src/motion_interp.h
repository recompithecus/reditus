#ifndef SMW_MOTION_INTERP_H_
#define SMW_MOTION_INTERP_H_

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <SDL.h>

#include "motion_clock.h"

// Motion interpolation (MotionInterpolation = On): the frontend presents once per display
// refresh, timed by vsync, and runs the game's logic steps on a display-locked accumulator
// (motion_clock.h). Each refresh draws the picture at alpha between the last two logic
// steps. The frontend owns input, the logic step and the PPU render; this module owns the
// clock, the presentation textures and the interpolation state.

typedef struct MotionPicture {
  SDL_Rect dst;      // picture rect in window pixels
  int scale;         // window pixels per game pixel
  int width, height; // picture size in game pixels
} MotionPicture;

// Renders the current PPU state into buf (picture-sized, 32-bit pixels).
typedef void MotionRenderFunc(uint8_t *buf, size_t pitch);

// The SNES logic rate (NTSC: 21477272 Hz master clock / (1364 * 262 - 2) per frame).
#define kMotionLogicHz 60.0988

// Sets up the clock and the first picture buffers (they grow with the picture). refresh_hz
// is the display mode's rate (0 = unknown; it is measured either way).
bool MotionInterp_Init(SDL_Renderer *renderer, double refresh_hz);
// The next refresh starts a new beat and draws without blending (after pause or turbo).
void MotionInterp_Reset(void);
// After a state restore: until the next step, pictures show the restored state (a picture
// rendered from the state before it would also relatch the screen shape's kind from it).
void MotionInterp_StateRestored(void);
// Starts a refresh: how many logic steps to run and at which alpha to draw.
MotionTick MotionInterp_BeginRefresh(void);
// Before logic step `done` of this refresh: false when it must not run now (netplay: the
// peer's input is not there yet). The refresh then presents the newest step as is (the
// clock holds, tick updated) and the step runs on a later refresh. A hold longer than
// kMotionMaxHoldMs runs the step anyway (it waits, and times out, as before).
bool MotionInterp_MayStep(MotionTick *tick, int done);
// The buffer the frontend renders a logic step into (for the picture pic), and its pitch.
uint8_t *MotionInterp_StepBuffer(const MotionPicture *pic, size_t *pitch);
// Call after each logic step's render into MotionInterp_StepBuffer.
void MotionInterp_StepRendered(const MotionPicture *pic);
// Draws this refresh's picture and presents it (blocks on vsync). render redraws the
// current PPU state for an in-between picture.
void MotionInterp_Present(const MotionPicture *pic, MotionTick tick, MotionRenderFunc *render);

// Presentation hooks (enhancement picture options): `before` runs before a refresh clears
// the window, `after` just before it presents. Unset hooks do nothing. The plain path
// (main.c) calls the same hooks.
typedef void MotionPresentHook(SDL_Renderer *renderer, const MotionPicture *pic);
void MotionInterp_SetPresentHooks(MotionPresentHook *before, MotionPresentHook *after);

// Frame log (SMW_FRAME_LOG) columns for the last refresh.
typedef struct MotionLogInfo {
  double present_ms;      // SDL_RenderPresent, ms
  double interp_ms;       // in-between render and plane build, ms
  uint64_t presented_at;  // counter right after the present returned
  uint32_t snaps;         // refreshes drawn without blending, total
  bool paced;             // vsync did not block; the frame pacer times refreshes
  double refresh_hz;      // measured
  int planes;             // shifted groups drawn over the picture; -1 = the step picture as is
  const char *snap_reason;  // when planes < 0
  // Parts of interp_ms: the in-between PPU render (with state save and restore), finding
  // the shifted runs and their quads, and uploading and drawing.
  double inbetween_render_ms, planes_ms, draw_ms;
} MotionLogInfo;
MotionLogInfo MotionInterp_LogInfo(void);
const MotionClock *MotionInterp_Clock(void);

#endif  // SMW_MOTION_INTERP_H_
