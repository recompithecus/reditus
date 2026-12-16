#pragma once
#include <stdbool.h>

// Integer smoothstep over one second. The two seats use the same path.
static inline int Flight(int t, int from, int to) {
  if (t >= 60) return to;
  return from + (long long)(to - from) * t * t * (180 - 2 * t) / 216000;
}

// Half-box plus six-pixel tail; leave two pixels at the very edge.
static inline int MarkerCenter(int at, int start, int end) {
  return at < start + 18 ? start + 18 : at > end - 18 ? end - 18 : at;
}

static inline bool ShowPartner(bool network, bool guest, int seat) {
  return !network || seat == (guest ? 1 : 2);
}
