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

// The standard camera has a 24px dead zone. Respect its scroll rates
// except when a respawn or recovery would put the actor outside the view.
static inline int FollowAxis(int cam, int at, int centre, int back, int forward,
                             int low, int high, int limit) {
  int d = at - cam - centre;
  int delta = d < -12 ? d + 12 : d > 12 ? d - 12 : 0;
  cam += delta < -back ? -back : delta > forward ? forward : delta;
  if (at - cam < low) cam = at - low;
  if (at - cam > high) cam = at - high;
  return cam < 0 ? 0 : cam > limit ? limit : cam;
}
