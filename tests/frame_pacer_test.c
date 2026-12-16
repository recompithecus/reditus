// Unit tests for the frame pacer with a fake clock.
//   cc -I. -o frame_pacer_test tests/frame_pacer_test.c src/frame_pacer.c && ./frame_pacer_test
#include <stdio.h>

#include "src/frame_pacer.h"

static int g_failures;
#define EXPECT(c) do { if (!(c)) { printf("%s:%d: %s\n", __FILE__, __LINE__, #c); g_failures++; } } while (0)

// Fake clock in nanosecond ticks. Sleeping oversleeps by `oversleep` ns, like a real OS.
typedef struct Fake { uint64_t t, oversleep, yields; } Fake;
static uint64_t Now(void *c) { return ((Fake *)c)->t; }
static void SleepMs(void *c, uint32_t ms) { Fake *f = c; f->t += (uint64_t)ms * 1000000 + f->oversleep; }
static void Yield(void *c) { Fake *f = c; f->t += 20000; f->yields++; }  // 20 us per yield

static FramePacer Make(Fake *f) {
  FramePacer p;
  FramePacerClock clock = { Now, SleepMs, Yield, f, 1000000000ull };
  FramePacer_Init(&p, clock, 60);
  return p;
}

static void TestEvenBeatNoDrift(void) {
  Fake f = { 1000, 900000, 0 };  // 0.9 ms oversleep
  FramePacer p = Make(&f);
  uint64_t start = f.t, prev = f.t, min = ~0ull, max = 0;
  for (int i = 0; i < 6000; i++) {
    f.t += 3000000;  // 3 ms of game work
    FramePacer_Wait(&p);
    uint64_t iv = f.t - prev;
    prev = f.t;
    if (iv < min) min = iv;
    if (iv > max) max = iv;
  }
  // 6000 frames at 60 Hz is exactly 100 s; the spin lands within one yield of each deadline.
  uint64_t total = f.t - start;
  EXPECT(total >= 100000000000ull && total < 100000000000ull + 20000);
  EXPECT(min > 16666666 - 20000 && max < 16666667 + 20000);
  EXPECT(p.resyncs == 0);
}

static void TestSmallLatenessCatchesUp(void) {
  Fake f = { 0, 0, 0 };
  FramePacer p = Make(&f);
  f.t += 20000000;  // a 20 ms frame: late by 3.3 ms
  EXPECT(FramePacer_Wait(&p) == 0);
  f.t += 1000000;   // next frame is short and lands back on the beat
  FramePacer_Wait(&p);
  EXPECT(f.t >= 33333333 && f.t < 33333333 + 20000);
  EXPECT(p.resyncs == 0);
}

static void TestLongStallResyncs(void) {
  Fake f = { 0, 0, 0 };
  FramePacer p = Make(&f);
  f.t += 60000000;  // a 60 ms load
  FramePacer_Wait(&p);
  EXPECT(p.resyncs == 1);
  uint64_t after = f.t;
  f.t += 2000000;
  FramePacer_Wait(&p);
  // New beat from the stall's end: one period later, no burst of catch-up frames.
  EXPECT(f.t >= after + 16666666 && f.t < after + 16666667 + 20000);
}

int main(void) {
  TestEvenBeatNoDrift();
  TestSmallLatenessCatchesUp();
  TestLongStallResyncs();
  if (g_failures) { printf("FAIL: %d\n", g_failures); return 1; }
  printf("ok\n");
  return 0;
}
