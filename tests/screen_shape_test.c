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

static void TestParseMode(void) {
  ScreenShapeMode m = kScreenShape_Original;
  EXPECT_EQ(ScreenShape_ParseMode("fill", &m), 1);
  EXPECT_EQ(m, kScreenShape_Fill);
  EXPECT_EQ(ScreenShape_ParseMode("ORIGINAL", &m), 1);
  EXPECT_EQ(m, kScreenShape_Original);
  EXPECT_EQ(ScreenShape_ParseMode("wide", &m), 0);
  EXPECT_EQ(ScreenShape_ParseMode(NULL, &m), 0);
}

int main(void) {
  Test16x9Fill();
  TestPhoneFillHitsCap();
  TestOriginal();
  TestPortraitAndTiny();
  TestUnusableKeepsLast();
  TestParseMode();
  if (g_failures) {
    printf("FAIL: %d\n", g_failures);
    return 1;
  }
  printf("ok\n");
  return 0;
}
