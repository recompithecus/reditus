#pragma once

enum { kProbeCount = 24, kSlowWaits = 3, kAutoMax = 12 };

typedef struct {
  unsigned minimum, current, clean;
} NetDelay;

// Nearest-rank p95 of 24 samples is the second largest, including ties.
static inline unsigned NetDelay_P95(const unsigned samples[kProbeCount]) {
  unsigned top = 0, next = 0;
  for (int i = 0; i < kProbeCount; i++) {
    unsigned n = samples[i];
    if (n >= top) { next = top; top = n; }
    else if (n > next) next = n;
  }
  return next;
}

static inline unsigned NetDelay_Min(unsigned ms, unsigned requested) {
  // ceil((RTT/2 + 4) / 16.7) + 1; keep explicit floors above the auto range.
  unsigned frames = (ms * 5 + 40 + 166) / 167 + 1;
  if (frames > kAutoMax) frames = kAutoMax;
  return frames < requested ? requested : frames;
}

// Called once per matched 120-step window. Both machines have both reports.
static inline unsigned NetDelay_Target(NetDelay *d, unsigned local, unsigned peer) {
  unsigned waits = local > peer ? local : peer;
  d->clean = waits ? 0 : d->clean + 1;
  if (waits >= kSlowWaits && d->current < kAutoMax) return d->current + 1;
  if (d->clean == 3) {
    d->clean = 0;
    if (d->current > d->minimum) return d->current - 1;
  }
  return d->current;
}
