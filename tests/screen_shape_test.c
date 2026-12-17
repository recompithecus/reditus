// Unit tests for the screen shape solver. No game files needed.
//   cc -I. -o screen_shape_test tests/screen_shape_test.c src/screen_shape.c && ./screen_shape_test
#include <stdio.h>
#include <stdlib.h>

#include "src/screen_shape.h"

static int g_failures;

#define EXPECT_EQ(a, b) do { long _a = (long)(a), _b = (long)(b); \
  if (_a != _b) { printf("%s:%d: %s = %ld, want %ld\n", __FILE__, __LINE__, #a, _a, _b); g_failures++; } } while (0)

enum { kCapX = 128, kCapY = 64 };

static ScreenShape Solve(int w, int h, ScreenShapeMode mode) {
  ScreenShape s = {0};
  if (!ScreenShape_Solve(w, h, kCapX, kCapY, mode, &s)) {
    printf("solve %dx%d failed\n", w, h);
    g_failures++;
  }
  return s;
}

static void Test16x9Fill(void) {
  ScreenShape s = Solve(1920, 1080, kScreenShape_Fill);
  EXPECT_EQ(s.scale, 4);
  EXPECT_EQ(s.canvas_width, 480);
  EXPECT_EQ(s.canvas_height, 270);
  EXPECT_EQ(s.extra_x, 112);
  EXPECT_EQ(s.extra_y, 23);
  EXPECT_EQ(s.picture_width, 480);
  EXPECT_EQ(s.picture_height, 270);
  EXPECT_EQ(s.dst_x, 0);
  EXPECT_EQ(s.dst_y, 0);
  EXPECT_EQ(s.dst_w, 1920);
  EXPECT_EQ(s.dst_h, 1080);
}

static void TestPhoneFillHitsCap(void) {
  ScreenShape s = Solve(2688, 1216, kScreenShape_Fill);
  EXPECT_EQ(s.scale, 5);
  EXPECT_EQ(s.canvas_width, 537);
  EXPECT_EQ(s.canvas_height, 243);
  EXPECT_EQ(s.extra_x, 128);   // wants 140, capped by OAM's 9-bit X
  EXPECT_EQ(s.extra_y, 9);     // (243 - 224) / 2, odd row goes black
  EXPECT_EQ(s.picture_width, 512);
  EXPECT_EQ(s.picture_height, 242);
  EXPECT_EQ(s.dst_w, 2560);
  EXPECT_EQ(s.dst_h, 1210);
  EXPECT_EQ(s.dst_x, 64);
  EXPECT_EQ(s.dst_y, 3);
}

static void TestOriginal(void) {
  ScreenShape s = Solve(1920, 1080, kScreenShape_Original);
  EXPECT_EQ(s.scale, 4);
  EXPECT_EQ(s.extra_x, 0);
  EXPECT_EQ(s.extra_y, 0);
  EXPECT_EQ(s.dst_w, 1024);
  EXPECT_EQ(s.dst_h, 896);
  EXPECT_EQ(s.dst_x, 448);
  EXPECT_EQ(s.dst_y, 92);
}

static void TestPortraitAndTiny(void) {
  ScreenShape s = Solve(1080, 1920, kScreenShape_Fill);
  EXPECT_EQ(s.scale, 4);
  EXPECT_EQ(s.canvas_width, 270);
  EXPECT_EQ(s.canvas_height, 480);
  EXPECT_EQ(s.extra_x, 7);
  EXPECT_EQ(s.extra_y, 64);
  s = Solve(200, 100, kScreenShape_Fill);  // smaller than native: k stays 1, centred overhang
  EXPECT_EQ(s.scale, 1);
  EXPECT_EQ(s.extra_x, 0);
  EXPECT_EQ(s.extra_y, 0);
  EXPECT_EQ(s.dst_x, -28);
  EXPECT_EQ(s.dst_y, -62);
}

static void TestUnusableKeepsLast(void) {
  ScreenShape s = Solve(1920, 1080, kScreenShape_Fill);
  ScreenShape before = s;
  EXPECT_EQ(ScreenShape_Solve(0, 0, kCapX, kCapY, kScreenShape_Fill, &s), 0);
  EXPECT_EQ(ScreenShape_Solve(1920, -1, kCapX, kCapY, kScreenShape_Fill, &s), 0);
  EXPECT_EQ(s.canvas_width, before.canvas_width);
  EXPECT_EQ(s.extra_x, before.extra_x);
}

static void TestPlaceMargin(void) {
  // Mid-level: symmetric.
  EXPECT_EQ(ScreenShape_PlaceMargin(112, 1000, 256, 0, 4096), 112);
  // Level start: the picture slides right, all margin after the view.
  EXPECT_EQ(ScreenShape_PlaceMargin(112, 0, 256, 0, 4096), 0);
  EXPECT_EQ(ScreenShape_PlaceMargin(112, 40, 256, 0, 4096), 40);
  EXPECT_EQ(ScreenShape_PlaceMargin(112, 112, 256, 0, 4096), 112);
  // Level end: camera at the last position, all margin before the view.
  EXPECT_EQ(ScreenShape_PlaceMargin(112, 4096 - 256, 256, 0, 4096), 224);
  EXPECT_EQ(ScreenShape_PlaceMargin(112, 4096 - 256 - 50, 256, 0, 4096), 174);
  // Rows: 432 px tall level, 23 rows each side, camera at the bottom (y = 208).
  EXPECT_EQ(ScreenShape_PlaceMargin(23, 208, 224, 0, 432), 46);
  EXPECT_EQ(ScreenShape_PlaceMargin(23, 0, 224, 0, 432), 0);
  EXPECT_EQ(ScreenShape_PlaceMargin(23, 100, 224, 0, 432), 23);
  // Level narrower than the picture (480): centred, (480 - 300) / 2 = 90 black before.
  EXPECT_EQ(ScreenShape_PlaceMargin(112, 0, 256, 0, 300), 90);
  EXPECT_EQ(ScreenShape_PlaceMargin(112, 44, 256, 0, 300), 134);
  // Exactly as wide as the picture.
  EXPECT_EQ(ScreenShape_PlaceMargin(112, 0, 256, 0, 480), 0);
  EXPECT_EQ(ScreenShape_PlaceMargin(112, 224, 256, 0, 480), 224);
  // No margin: always 0.
  EXPECT_EQ(ScreenShape_PlaceMargin(0, 500, 256, 0, 4096), 0);
  // Camera past the bound (shake): clamped into [0, 2 * extra].
  EXPECT_EQ(ScreenShape_PlaceMargin(112, -8, 256, 0, 4096), 0);
  EXPECT_EQ(ScreenShape_PlaceMargin(112, 5000, 256, 0, 4096), 224);
}

static void TestPlanHud(void) {
  const HudGroupSpec spec[3] = { {16, 112, -1}, {112, 144, 0}, {144, 240, +1} };
  HudGroupPlace p[3];
  // Native: groups stay where the game put them (inset 16 = the game's own).
  ScreenShape_PlanHud(spec, 3, 0, 0, 16, p);
  EXPECT_EQ(p[0].shift, 0);
  EXPECT_EQ(p[1].shift, 0);
  EXPECT_EQ(p[2].shift, 0);
  // 1920x1080 mid-level: 112 each side.
  ScreenShape_PlanHud(spec, 3, 112, 112, 16, p);
  EXPECT_EQ(p[0].x0 + p[0].shift, -112 + 16);
  EXPECT_EQ(p[2].x1 + p[2].shift, 256 + 112 - 16);
  EXPECT_EQ(p[1].shift, 0);
  // Level start: all margin on the right; the picture's left edge is the view's.
  ScreenShape_PlanHud(spec, 3, 0, 224, 16, p);
  EXPECT_EQ(p[0].shift, 0);
  EXPECT_EQ(p[1].shift, 112);  // the item box stays in the middle of the picture
  EXPECT_EQ(p[2].shift, 224);
  // Level end: mirror image.
  ScreenShape_PlanHud(spec, 3, 224, 0, 16, p);
  EXPECT_EQ(p[0].shift, -224);
  EXPECT_EQ(p[1].shift, -112);
  EXPECT_EQ(p[2].shift, 0);
}

static void TestParseMode(void) {
  ScreenShapeMode m = kScreenShape_Original;
  EXPECT_EQ(ScreenShape_ParseMode("fill", &m), 1);
  EXPECT_EQ(m, kScreenShape_Fill);
  EXPECT_EQ(ScreenShape_ParseMode("ORIGINAL", &m), 1);
  EXPECT_EQ(m, kScreenShape_Original);
  EXPECT_EQ(ScreenShape_ParseMode("wide", &m), 0);
  EXPECT_EQ(ScreenShape_ParseMode(NULL, &m), 0);
}

// The title's logo and menus (a native 256x224 frame) stay centred and fully inside the
// picture at every ladder shape, with the picture slid to either bound or not at all.
static void TestCentreOffset(void) {
  static const int kSizes[][2] = { {1920, 1080}, {2688, 1216}, {1600, 1200}, {1240, 1080}, {2560, 1080},
                                   {5120, 1440}, {640, 480}, {3840, 2160}, {1080, 1920}, {1337, 777} };
  EXPECT_EQ(ScreenShape_CentreOffset(0, 0), 0);
  EXPECT_EQ(ScreenShape_CentreOffset(0, 280), 140);
  EXPECT_EQ(ScreenShape_CentreOffset(280, 0), -140);
  EXPECT_EQ(ScreenShape_CentreOffset(140, 140), 0);
  for (size_t i = 0; i < sizeof(kSizes) / sizeof(kSizes[0]); i++) {
    ScreenShape s = {0};
    ScreenShape_Solve(kSizes[i][0], kSizes[i][1], 1 << 16, 1 << 16, kScreenShape_Fill, &s);
    for (int axis = 0; axis < 2; axis++) {
      int extra = axis ? s.extra_y : s.extra_x, view = axis ? 224 : 256;
      for (int before = 0; before <= 2 * extra; before += extra ? extra : 1) {
        int after = 2 * extra - before;
        int off = ScreenShape_CentreOffset(before, after);
        // Inside the picture [-before, view + after), and centred to within a pixel.
        EXPECT_EQ(off >= -before && off + view <= view + after, 1);
        int gap_before = off + before, gap_after = after - off;
        EXPECT_EQ(abs(gap_before - gap_after) <= 1, 1);
      }
    }
  }
}

// Two independently scaled local views. The world uses the larger extent
// on each axis, not the larger physical display or the host aspect ratio.
static void TestSharedArea(void) {
  ScreenShape phone, tablet, local;
  EXPECT_EQ(ScreenShape_Solve(2688, 1216, 8192, 8192, kScreenShape_Fill, &phone), 1);
  EXPECT_EQ(ScreenShape_Solve(2560, 1600, 8192, 8192, kScreenShape_Fill, &tablet), 1);
  EXPECT_EQ(phone.picture_width, 536);
  EXPECT_EQ(phone.picture_height, 242);
  EXPECT_EQ(phone.scale, 5);
  EXPECT_EQ(tablet.picture_width, 364);
  EXPECT_EQ(tablet.picture_height, 228);
  EXPECT_EQ(tablet.scale, 7);
  int x = ScreenShape_UnionMargin(tablet.picture_width, phone.picture_width, 256);
  int y = ScreenShape_UnionMargin(phone.picture_height, tablet.picture_height, 224);
  EXPECT_EQ(x, 140);
  EXPECT_EQ(y, 9);
  EXPECT_EQ(ScreenShape_Solve(2560, 1600, x, y, kScreenShape_Fill, &local), 1);
  EXPECT_EQ(local.dst_x, 6);
  EXPECT_EQ(local.dst_y, 2);
  EXPECT_EQ(ScreenShape_Solve(3000, 1100, x, y, kScreenShape_Fill, &local), 1);
  EXPECT_EQ(local.picture_width, 536);
  EXPECT_EQ(local.picture_height, 242);
  EXPECT_EQ(local.dst_x, 428);
  EXPECT_EQ(local.dst_y, 66);
  for (int cam = 0; cam <= 4096 - 256; cam++) {
    int left = cam - ScreenShape_PlaceMargin(x, cam, 256, 0, 4096);
    int view = cam - ScreenShape_PlaceMargin(tablet.extra_x, cam, 256, 0, 4096);
    EXPECT_EQ(left <= view && view + 364 <= left + 536, 1);
  }
}

int main(void) {
  TestSharedArea();
  Test16x9Fill();
  TestPhoneFillHitsCap();
  TestOriginal();
  TestPortraitAndTiny();
  TestUnusableKeepsLast();
  TestParseMode();
  TestPlaceMargin();
  TestPlanHud();
  TestCentreOffset();
  if (g_failures) {
    printf("FAIL: %d\n", g_failures);
    return 1;
  }
  printf("ok\n");
  return 0;
}
