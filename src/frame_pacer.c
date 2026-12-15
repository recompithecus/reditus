#include "frame_pacer.h"

void FramePacer_Init(FramePacer *p, FramePacerClock clock, uint32_t rate) {
  p->clock = clock;
  p->rate = rate;
  p->spin_us = 1500;
  p->resync_frames = 2;
  p->resyncs = 0;
  FramePacer_Reset(p);
}

void FramePacer_Reset(FramePacer *p) {
  p->base = p->clock.now(p->clock.ctx);
  p->frame = 0;
}

static uint64_t Deadline(const FramePacer *p, uint64_t frame) {
  // Whole seconds plus the remainder, so frame * freq cannot overflow.
  uint64_t secs = frame / p->rate, rem = frame % p->rate;
  return p->base + secs * p->clock.freq + rem * p->clock.freq / p->rate;
}

uint64_t FramePacer_Wait(FramePacer *p) {
  uint64_t start = p->clock.now(p->clock.ctx);
  uint64_t deadline = Deadline(p, p->frame + 1);
  uint64_t period = p->clock.freq / p->rate;
  if (start > deadline + (uint64_t)p->resync_frames * period) {
    // Far behind: begin a new beat here rather than bursting frames.
    p->base = start;
    p->frame = 0;
    p->resyncs++;
    return 0;
  }
  p->frame++;
  if (start >= deadline)
    return 0;  // a little late: run the next frame at once
  uint64_t spin = p->clock.freq * p->spin_us / 1000000;
  uint64_t now = start;
  if (deadline - now > spin) {
    uint64_t sleep_ticks = deadline - now - spin;
    uint32_t ms = (uint32_t)(sleep_ticks * 1000 / p->clock.freq);
    if (ms > 0)
      p->clock.sleep_ms(p->clock.ctx, ms);
    now = p->clock.now(p->clock.ctx);
  }
  while (now < deadline) {
    p->clock.yield(p->clock.ctx);
    now = p->clock.now(p->clock.ctx);
  }
  return now - start;
}
