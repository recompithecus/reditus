#ifndef SMW_MOTION_CLOCK_H_
#define SMW_MOTION_CLOCK_H_

#include <stdbool.h>
#include <stdint.h>

// Display-locked clock for motion interpolation. Pure: no SDL, no game state.
//
// The caller presents once per display refresh (vsync) and calls MotionClock_Advance with
// the counter value read right after each present returned. The clock counts refreshes
// (a gap of about n periods is n refreshes), keeps a display time that advances by whole
// refresh periods, and runs the game logic on its own accumulator in that display time:
// 0, 1 or rarely 2 logic steps per refresh. Alpha is how far the display is between the
// previous and the current logic step.
//
// The refresh period starts from the display mode, is measured over the first refreshes,
// and is then tracked by a phase-locked loop: the display time and period move a small
// part of their error toward the counter each refresh, so present jitter does not reach
// alpha and logic never drifts from wall time. An error over 0.75 periods (a miscounted
// refresh) is folded in at once (a resync).

typedef struct MotionTick {
  int steps;         // logic steps to run before this refresh's picture
  double alpha;      // 0..1: display position between the previous and current step
  int refreshes;     // refreshes since the last call (1 = on time, more = missed)
  bool snap;         // start, stall or resync: draw the current step as is
} MotionTick;

typedef struct MotionClock {
  uint64_t freq;           // counter ticks per second
  double logic_period;     // ticks per logic step
  double nominal_period;   // ticks per refresh from the display mode (0 = unknown)
  double period;           // ticks per refresh, measured
  int max_steps;           // logic steps per refresh at most; more are dropped
  int stall_refreshes;     // a gap longer than this many refreshes restarts the clock
  bool started;
  int phase;               // 0 warm-up, 1 measuring the period, 2 locked
  int window, window_min_n;
  uint64_t last;           // counter at the last call
  uint64_t anchor;         // counter at the last restart
  uint64_t anchor_refreshes;
  double display;          // display time since the anchor, ticks
  double acc;              // display time into the current logic step, ticks
  // Counters for the frame log.
  uint64_t refreshes, steps;
  uint32_t resyncs, stalls, dropped_steps, short_presents, multiples, holds;
} MotionClock;

void MotionClock_Init(MotionClock *c, uint64_t freq, double logic_hz, double refresh_hz);
// The next Advance starts a new beat (after a pause, turbo or a mode change).
void MotionClock_Reset(MotionClock *c);
// Call once per refresh, with the counter read right after the present returned.
MotionTick MotionClock_Advance(MotionClock *c, uint64_t now);
// Gives back logic steps the caller did not run (their inputs were not there yet): the
// display holds at the newest step (alpha 1) instead of catching up later, so presentation
// time slips rather than jumps.
void MotionClock_Hold(MotionClock *c, int unrun);
// Refresh rate in Hz as measured (or nominal before the first measurement).
double MotionClock_RefreshHz(const MotionClock *c);

#endif  // SMW_MOTION_CLOCK_H_
