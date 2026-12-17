#include "screen_shape.h"

#include <ctype.h>
#include <stddef.h>

static int MinInt(int a, int b) { return a < b ? a : b; }
static int MaxInt(int a, int b) { return a > b ? a : b; }

bool ScreenShape_Solve(int w, int h, int cap_x, int cap_y, ScreenShapeMode mode, ScreenShape *out) {
  if (w <= 0 || h <= 0)
    return false;
  ScreenShape s;
  s.scale = MaxInt(1, MinInt(w / kScreenShapeNativeWidth, h / kScreenShapeNativeHeight));
  s.canvas_width = w / s.scale;
  s.canvas_height = h / s.scale;
  if (mode == kScreenShape_Fill) {
    // An odd spare pixel goes black: margins are whole and symmetric.
    s.extra_x = MaxInt(0, MinInt((s.canvas_width - kScreenShapeNativeWidth) / 2, cap_x));
    s.extra_y = MaxInt(0, MinInt((s.canvas_height - kScreenShapeNativeHeight) / 2, cap_y));
  } else {
    s.extra_x = 0;
    s.extra_y = 0;
  }
  s.picture_width = kScreenShapeNativeWidth + 2 * s.extra_x;
  s.picture_height = kScreenShapeNativeHeight + 2 * s.extra_y;
  s.dst_w = s.picture_width * s.scale;
  s.dst_h = s.picture_height * s.scale;
  // A window smaller than 256x224 still gets k = 1; the picture then overhangs and is
  // centred, so the clipped part is shared by both sides.
  s.dst_x = (w - s.dst_w) / 2;
  s.dst_y = (h - s.dst_h) / 2;
  *out = s;
  return true;
}

static bool EqualsNoCase(const char *a, const char *b) {
  for (; *a && *b; a++, b++)
    if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
      return false;
  return *a == *b;
}

bool ScreenShape_ParseMode(const char *s, ScreenShapeMode *out) {
  if (s == NULL)
    return false;
  if (EqualsNoCase(s, "Fill")) {
    *out = kScreenShape_Fill;
    return true;
  }
  if (EqualsNoCase(s, "Original")) {
    *out = kScreenShape_Original;
    return true;
  }
  return false;
}

int ScreenShape_UnionMargin(int a, int b, int native) {
  return (MaxInt(a, b) - native) / 2;
}

int ScreenShape_PlaceMargin(int extra, int cam, int view, int lo, int hi) {
  if (extra <= 0)
    return 0;
  int span = view + 2 * extra;
  int level = hi - lo;
  int start;
  if (level >= span)
    start = MaxInt(lo, MinInt(cam - extra, hi - span));
  else
    start = lo - (span - level) / 2;  // centred; an odd pixel goes after the level
  return MaxInt(0, MinInt(cam - start, 2 * extra));
}

int ScreenShape_CentreOffset(int before, int after) {
  return (after - before) / 2;
}

void ScreenShape_PlanHud(const HudGroupSpec *spec, int n, int left_margin, int right_margin, int inset,
                         HudGroupPlace *out) {
  for (int i = 0; i < n; i++) {
    out[i].x0 = spec[i].x0;
    out[i].x1 = spec[i].x1;
    if (spec[i].anchor < 0)
      out[i].shift = -left_margin + inset - spec[i].x0;
    else if (spec[i].anchor > 0)
      out[i].shift = kScreenShapeNativeWidth + right_margin - inset - spec[i].x1;
    else
      out[i].shift = (right_margin - left_margin) / 2;  // centred in the picture
  }
}
