#pragma once

// Integer smoothstep over one second. The two seats use the same path.
static inline int Flight(int t, int from, int to) {
  if (t >= 60) return to;
  return from + (long long)(to - from) * t * t * (180 - 2 * t) / 216000;
}
