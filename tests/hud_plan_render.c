// Offline render of the screen shape and HUD plan (layout.md "Offline render first").
// Writes one PPM per window size and camera case: black window, grey picture, white
// outline for the native 256x224 view, and the status bar groups (red left, green
// centre, blue right) where the plan docks them.
//   cc -I. -o hud_plan_render tests/hud_plan_render.c src/screen_shape.c && ./hud_plan_render OUTDIR
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "src/screen_shape.h"

static const HudGroupSpec kGroups[3] = { {16, 112, -1}, {112, 144, 0}, {144, 240, +1} };
enum { kCapX = 1 << 16, kCapY = 1 << 16, kInset = 16, kStatusTop = 8, kStatusBottom = 40 };

static unsigned char *g_img;
static int g_w, g_h;

static void Fill(int x0, int y0, int x1, int y1, int r, int g, int b) {
  for (int y = y0 < 0 ? 0 : y0; y < y1 && y < g_h; y++)
    for (int x = x0 < 0 ? 0 : x0; x < x1 && x < g_w; x++) {
      unsigned char *p = g_img + 3 * ((size_t)y * g_w + x);
      p[0] = r, p[1] = g, p[2] = b;
    }
}

static void Outline(int x0, int y0, int x1, int y1, int t, int r, int g, int b) {
  Fill(x0, y0, x1, y0 + t, r, g, b);
  Fill(x0, y1 - t, x1, y1, r, g, b);
  Fill(x0, y0, x0 + t, y1, r, g, b);
  Fill(x1 - t, y0, x1, y1, r, g, b);
}

// camera: 0 = mid-level (symmetric), 1 = level start (left bound), 2 = level end.
static void Render(const char *dir, int w, int h, int camera) {
  ScreenShape s;
  ScreenShape_Solve(w, h, kCapX, kCapY, kScreenShape_Fill, &s);
  int ex = s.extra_x, level_w = 4096, cam = camera == 0 ? 2000 : camera == 1 ? 0 : level_w - 256;
  int left = ScreenShape_PlaceMargin(ex, cam, 256, 0, level_w), right = 2 * ex - left;
  HudGroupPlace hud[3];
  ScreenShape_PlanHud(kGroups, 3, left, right, kInset, hud);
  g_w = w, g_h = h;
  g_img = calloc((size_t)w * h, 3);
  int k = s.scale, px = s.dst_x, py = s.dst_y;
  Fill(px, py, px + s.dst_w, py + s.dst_h, 70, 70, 70);
  int vx = px + left * k, vy = py + s.extra_y * k;  // native view (rows symmetric here)
  Outline(vx, vy, vx + 256 * k, vy + 224 * k, k, 255, 255, 255);
  static const int colors[3][3] = { {220, 40, 40}, {40, 200, 40}, {60, 90, 240} };
  for (int i = 0; i < 3; i++) {
    int x0 = vx + (hud[i].x0 + hud[i].shift) * k, x1 = vx + (hud[i].x1 + hud[i].shift) * k;
    Fill(x0, py + kStatusTop * k, x1, py + kStatusBottom * k, colors[i][0], colors[i][1], colors[i][2]);
    // A group must stay inside the picture.
    if (x0 < px || x1 > px + s.dst_w)
      fprintf(stderr, "CLIPPED %dx%d cam %d group %d\n", w, h, camera, i);
  }
  char path[512];
  snprintf(path, sizeof(path), "%s/hud-%dx%d-%s.ppm", dir, w, h, camera == 0 ? "mid" : camera == 1 ? "start" : "end");
  FILE *f = fopen(path, "wb");
  fprintf(f, "P6\n%d %d\n255\n", w, h);
  fwrite(g_img, 3, (size_t)w * h, f);
  fclose(f);
  free(g_img);
  printf("%s k=%d picture=%dx%d left=%d right=%d rows=%d\n", path, k, s.picture_width, s.picture_height, left, right, s.extra_y);
}

int main(int argc, char **argv) {
  static const int kSizes[][2] = {
    {1920, 1080}, {2688, 1216}, {1600, 1200}, {1240, 1080}, {2560, 1080}, {5120, 1440}, {640, 480},
    {3840, 2160}, {1080, 1920}, {1337, 777}, {1500, 1001},
  };
  const char *dir = argc > 1 ? argv[1] : ".";
  for (size_t i = 0; i < sizeof(kSizes) / sizeof(kSizes[0]); i++)
    for (int c = 0; c < 3; c++)
      Render(dir, kSizes[i][0], kSizes[i][1], c);
  return 0;
}
