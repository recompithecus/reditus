#ifndef SMW_FRAME_PACER_H_
#define SMW_FRAME_PACER_H_

#include <stdbool.h>
#include <stdint.h>

// Paces frames on a high-resolution counter. Frame k's deadline is base + k * freq / rate,
// computed from the start each time, so rounding never accumulates. The pacer sleeps until
// about `spin_us` before the deadline, then spins (yielding) to it.
//
// A frame that ends a little late runs the next one at once (the game catches up, as
// upstream did). A frame later than `resync_frames` periods (a pause, a level load, a
// window drag) starts a new beat from now instead of bursting frames to catch up.

typedef struct FramePacerClock {
  uint64_t (*now)(void *ctx);            // counter ticks
  void (*sleep_ms)(void *ctx, uint32_t ms);
  void (*yield)(void *ctx);
  void *ctx;
  uint64_t freq;                          // ticks per second
} FramePacerClock;

typedef struct FramePacer {
  FramePacerClock clock;
  uint32_t rate;           // frames per second
  uint32_t spin_us;        // spin this long before the deadline
  uint32_t resync_frames;  // later than this many periods: new beat
  uint64_t base;
  uint64_t frame;          // frames since base
  uint32_t resyncs;        // count, for the frame log
} FramePacer;

void FramePacer_Init(FramePacer *p, FramePacerClock clock, uint32_t rate);
// Waits for the next frame's deadline. Returns the ticks slept or spun.
uint64_t FramePacer_Wait(FramePacer *p);
// Starts a new beat from now (after a pause or while frames are not paced).
void FramePacer_Reset(FramePacer *p);

#endif  // SMW_FRAME_PACER_H_
