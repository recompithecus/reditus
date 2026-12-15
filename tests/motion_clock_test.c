// Unit tests for the motion clock with a fake vsync.
//   cc -I. -o motion_clock_test tests/motion_clock_test.c src/motion_clock.c -lm && ./motion_clock_test
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "src/motion_clock.h"

static int g_failures;
#define EXPECT(c) do { if (!(c)) { printf("%s:%d: %s\n", __FILE__, __LINE__, #c); g_failures++; } } while (0)

enum { kFreq = 1000000000 };  // nanosecond ticks
static const double kLogicHz = 60.0988;

// Small deterministic jitter (+-jitter ns) for the moment the present returns.
static uint64_t g_seed = 12345;
static int64_t Jitter(int64_t jitter) {
  if (!jitter) return 0;
  g_seed = g_seed * 6364136223846793005ull + 1442695040888963407ull;
  return (int64_t)((g_seed >> 33) % (uint64_t)(2 * jitter + 1)) - jitter;
}

typedef struct Run {
  uint64_t steps, refreshes, snaps;
  int max_steps_per_refresh;
  double min_alpha_step, max_alpha_step;  // alpha increase between refreshes without a step
} Run;

// Simulates `seconds` of a display at true_hz (mode says mode_hz), present returns jittered.
static Run Simulate(double true_hz, double mode_hz, double seconds, int64_t jitter_ns) {
  MotionClock c;
  MotionClock_Init(&c, kFreq, kLogicHz, mode_hz);
  Run r = { 0, 0, 0, 0, 1e9, -1e9 };
  double period = kFreq / true_hz;
  long n = (long)(seconds * true_hz);
  double prev_alpha = -1;
  for (long i = 0; i <= n; i++) {
    uint64_t now = (uint64_t)(1000000 + i * period + Jitter(jitter_ns));
    MotionTick t = MotionClock_Advance(&c, now);
    if (i == 0) { r.snaps += t.snap; continue; }  // the first refresh starts the beat
    r.steps += t.steps;
    r.refreshes++;
    r.snaps += t.snap;
    if (t.steps > r.max_steps_per_refresh) r.max_steps_per_refresh = t.steps;
    // Display time between refreshes is the same, so alpha + steps moves by a constant.
    if (prev_alpha >= 0 && i > 200) {
      double d = t.alpha + t.steps - prev_alpha;
      if (d < r.min_alpha_step) r.min_alpha_step = d;
      if (d > r.max_alpha_step) r.max_alpha_step = d;
    }
    prev_alpha = t.alpha;
  }
  return r;
}

static void TestRates(void) {
  static const double kRates[] = { 60, 75, 120, 144, 165, 240 };
  for (size_t i = 0; i < sizeof(kRates) / sizeof(kRates[0]); i++) {
    double hz = kRates[i];
    Run r = Simulate(hz, hz, 60.0, 300000);  // +-0.3 ms jitter
    double expect = kLogicHz * 60.0;
    if (fabs((double)r.steps - expect) > 2)
      printf("rate %.0f: steps %llu, expected %.1f\n", hz, (unsigned long long)r.steps, expect);
    EXPECT(fabs((double)r.steps - expect) <= 2);  // no drift over 60 s
    EXPECT(r.refreshes == (uint64_t)(60.0 * hz));
    EXPECT(r.snaps == 1);
    EXPECT(r.max_steps_per_refresh <= (hz < kLogicHz ? 2 : 1) || hz == 60);
    // Even motion: each refresh advances alpha by logic_hz / refresh_hz.
    double want = kLogicHz / hz;
    EXPECT(fabs(r.min_alpha_step - want) < 0.002 && fabs(r.max_alpha_step - want) < 0.002);
  }
}

// The display mode reports 60 Hz but the panel runs at 144: the measurement takes over.
static void TestWrongModeConverges(void) {
  Run r = Simulate(144, 60, 60.0, 200000);
  EXPECT(fabs((double)r.steps - kLogicHz * 60.0) <= 3);
}

// Display mode unknown (0): the clock measures from the logic rate.
static void TestUnknownMode(void) {
  Run r = Simulate(144, 0, 60.0, 200000);
  EXPECT(fabs((double)r.steps - kLogicHz * 60.0) <= 3);
}

static void TestMissedRefreshAndStall(void) {
  MotionClock c;
  MotionClock_Init(&c, kFreq, kLogicHz, 144);
  double p = kFreq / 144.0;
  uint64_t t = 1000;
  MotionClock_Advance(&c, t);
  for (int i = 0; i < 300; i++)
    MotionClock_Advance(&c, t += (uint64_t)p);
  double acc_before = c.acc;
  uint64_t steps_before = c.steps;
  // One refresh missed: two periods pass, counted as two refreshes, no snap.
  MotionTick m = MotionClock_Advance(&c, t += (uint64_t)(2 * p));
  EXPECT(m.refreshes == 2 && !m.snap);
  EXPECT(fabs((c.acc + (c.steps - steps_before) * c.logic_period) - (acc_before + 2 * p)) < p * 0.01);
  // A 200 ms stall restarts the beat with a snap and one step.
  MotionTick s = MotionClock_Advance(&c, t += (uint64_t)(kFreq / 5));
  EXPECT(s.snap && s.steps == 1);
  // Reset (pause) also snaps on the next refresh.
  MotionClock_Reset(&c);
  MotionTick r = MotionClock_Advance(&c, t += (uint64_t)p);
  EXPECT(r.snap && r.steps == 1);
}

// A headless output asked for 144 Hz ticks every 6 ms (166.7 Hz), and the first presents
// fill the swapchain at once. The clock measures 166.7 Hz.
static void TestWarmupAndWrongMode(void) {
  MotionClock c;
  MotionClock_Init(&c, kFreq, kLogicHz, 144);
  uint64_t t = 1000;
  for (int i = 0; i < 4; i++)
    MotionClock_Advance(&c, t += 400000);  // 0.4 ms: not blocking yet
  for (int i = 0; i < 2000; i++)
    MotionClock_Advance(&c, t += 6000000 + Jitter(200000));
  EXPECT(fabs(MotionClock_RefreshHz(&c) - 1000.0 / 6.0) < 0.5);
  EXPECT(c.multiples == 0);
}

// A loop locked onto half the period (every gap counted as 2) scales back up.
static void TestHalfPeriodLock(void) {
  MotionClock c;
  MotionClock_Init(&c, kFreq, kLogicHz, 125);
  uint64_t t = 1000;
  for (int i = 0; i < 100; i++)
    MotionClock_Advance(&c, t += 8000000);
  c.period = 4000000;  // as if bootstrapped on half the period
  for (int i = 0; i < 200; i++)
    MotionClock_Advance(&c, t += 8000000 + Jitter(200000));
  EXPECT(fabs(MotionClock_RefreshHz(&c) - 125) < 0.5);
  EXPECT(c.multiples == 1);
}

int main(void) {
  TestWarmupAndWrongMode();
  TestHalfPeriodLock();
  TestRates();
  TestWrongModeConverges();
  TestUnknownMode();
  TestMissedRefreshAndStall();
  if (g_failures) {
    printf("%d failures\n", g_failures);
    return 1;
  }
  printf("motion_clock_test: all passed\n");
  return 0;
}
