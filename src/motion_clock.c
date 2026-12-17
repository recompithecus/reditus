#include "motion_clock.h"

#include <math.h>

enum {
  // The first presents after a start fill the swapchain and return at once; the period is
  // measured over the refreshes after them.
  kWarmupRefreshes = 8,
  kBootstrapRefreshes = 16,  // refreshes measured before the loop takes over
  kMultipleWindow = 32,      // refreshes without a single 1-period gap: the period is too short
};
// Phase-locked loop gains: each refresh, the display time moves kPhaseGain of its error
// toward the counter and the period kPeriodGain of it. Present jitter (+-0.3 ms) then moves
// alpha by well under 0.1 %, and a changed refresh rate is followed within a few dozen
// refreshes.
static const double kPhaseGain = 0.05, kPeriodGain = 0.002;
// An error over this many periods is a miscounted refresh: fold it in at once.
static const double kResyncPeriods = 0.75;

void MotionClock_Init(MotionClock *c, uint64_t freq, double logic_hz, double refresh_hz) {
  *c = (MotionClock){ 0 };
  c->freq = freq;
  c->logic_period = (double)freq / logic_hz;
  c->nominal_period = refresh_hz > 0 ? (double)freq / refresh_hz : 0;
  c->period = c->nominal_period > 0 ? c->nominal_period : c->logic_period;
  c->max_steps = 2;
  c->stall_refreshes = 8;
}

void MotionClock_Reset(MotionClock *c) {
  c->started = false;
}

static void Restart(MotionClock *c, uint64_t now) {
  c->started = true;
  c->last = c->anchor = now;
  c->anchor_refreshes = 0;
  c->display = 0;
  c->acc = 0;
  c->phase = 0;
  c->window = 0;
  c->window_min_n = 0;
}

// The loop can lock onto a fraction of the true period (every gap then counts as 2 or 3
// refreshes). A whole window without a 1-refresh gap means that: scale the period up.
static void CheckMultiple(MotionClock *c, int n) {
  if (c->window == 0 || n < c->window_min_n)
    c->window_min_n = n;
  if (++c->window < kMultipleWindow)
    return;
  if (c->window_min_n > 1) {
    c->period *= c->window_min_n;
    c->multiples++;
  }
  c->window = 0;
}

MotionTick MotionClock_Advance(MotionClock *c, uint64_t now) {
  if (!c->started) {
    Restart(c, now);
    c->steps++;
    return (MotionTick){ .steps = 1, .alpha = 1, .refreshes = 1, .snap = true };
  }
  double dt = (double)(now - c->last);
  c->last = now;
  int n = (int)floor(dt / c->period + 0.5);
  if (n < 1) {
    n = 1;  // returned early: vsync did not block this time
    c->short_presents++;
  }
  if (n > c->stall_refreshes) {
    // A pause, a load or a window drag: start a new beat instead of catching up.
    c->stalls++;
    c->refreshes += n;
    Restart(c, now);
    c->steps++;
    return (MotionTick){ .steps = 1, .alpha = 1, .refreshes = n, .snap = true };
  }
  c->refreshes += n;
  c->anchor_refreshes += n;
  double step = n * c->period;
  c->display += step;
  double err = (double)(now - c->anchor) - c->display;
  if (c->phase == 0 && c->anchor_refreshes >= kWarmupRefreshes) {
    // Swapchain full: measure from here.
    c->phase = 1;
    c->anchor = now;
    c->anchor_refreshes = 0;
    c->display = 0;
  } else if (c->phase == 1 && c->anchor_refreshes >= kBootstrapRefreshes) {
    // The display mode's rate can be wrong (a headless output, a 143.98 Hz panel).
    c->phase = 2;
    c->period = (double)(now - c->anchor) / (double)c->anchor_refreshes;
    step += err;
    c->display += err;
  } else if (fabs(err) > c->period * kResyncPeriods) {
    c->resyncs++;
    step += err;
    c->display += err;
  } else {
    step += kPhaseGain * err;
    c->display += kPhaseGain * err;
    c->period += kPeriodGain * err;
  }
  if (c->phase == 2)
    CheckMultiple(c, n);
  c->acc += step;
  if (c->acc < 0)
    c->acc = 0;

  int steps = (int)floor(c->acc / c->logic_period);
  if (steps > c->max_steps) {
    c->dropped_steps += steps - c->max_steps;
    c->acc -= (steps - c->max_steps) * c->logic_period;
    steps = c->max_steps;
  }
  c->acc -= steps * c->logic_period;
  c->steps += steps;
  double alpha = c->acc / c->logic_period;
  if (alpha < 0) alpha = 0;
  if (alpha > 1) alpha = 1;
  return (MotionTick){ .steps = steps, .alpha = alpha, .refreshes = n, .snap = false };
}

void MotionClock_Hold(MotionClock *c, int unrun) {
  c->steps -= unrun;
  c->holds++;
  c->acc = c->logic_period;  // at the newest step; the next refresh moves on from there
}

double MotionClock_RefreshHz(const MotionClock *c) {
  return (double)c->freq / c->period;
}
