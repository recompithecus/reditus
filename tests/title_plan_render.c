// Offline render of the title's screen shape plan (layout.md "Offline render first").
// Writes one PPM per window size and camera case: black window, grey picture (the demo
// level), white outline for the native 256x224 view where the camera puts it, and the
// title's BG3 frame (logo, copyright, file and player menus) in yellow where the plan
// centres it, with its menu block (rows 120-176, the MARIO A..ERASE DATA list) in orange.
//   cc -I. -o title_plan_render tests/title_plan_render.c src/screen_shape.c && ./title_plan_render OUTDIR
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "src/screen_shape.h"

enum { kCapX = 1 << 16, kCapY = 1 << 16, kMenuTop = 120, kMenuBottom = 176, kMenuLeft = 64, kMenuRight = 200 };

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

// camera: 0 = title start (level's left and bottom bound: RTDL's title camera is 0,192 in
// a 3072x432 level), 1 = mid-demo, 2 = demo end (right bound), 3 = top of the level.
static int Render(const char *dir, int w, int h, int camera) {
  static const int kCamX[] = { 0, 1500, 3072 - 256, 1900 }, kCamY[] = { 192, 120, 192, 0 };
  ScreenShape s;
  ScreenShape_Solve(w, h, kCapX, kCapY, kScreenShape_Fill, &s);
  int ex = s.extra_x, ey = s.extra_y;
  int left = ScreenShape_PlaceMargin(ex, kCamX[camera], 256, 0, 3072), right = 2 * ex - left;
  int top = ScreenShape_PlaceMargin(ey, kCamY[camera], 224, 0, 432), bottom = 2 * ey - top;
  int dx = ScreenShape_CentreOffset(left, right), dy = ScreenShape_CentreOffset(top, bottom);
  g_w = w, g_h = h;
  g_img = calloc((size_t)w * h, 3);
  int k = s.scale, px = s.dst_x, py = s.dst_y;
  Fill(px, py, px + s.dst_w, py + s.dst_h, 70, 70, 70);
  int vx = px + left * k, vy = py + top * k;
  Outline(vx, vy, vx + 256 * k, vy + 224 * k, k, 255, 255, 255);
  int bx = vx + dx * k, by = vy + dy * k;
  Outline(bx, by, bx + 256 * k, by + 224 * k, k, 240, 210, 40);
  Fill(bx + kMenuLeft * k, by + kMenuTop * k, bx + kMenuRight * k, by + kMenuBottom * k, 240, 140, 40);
  int clipped = bx < px || by < py || bx + 256 * k > px + s.dst_w || by + 224 * k > py + s.dst_h;
  if (clipped)
    fprintf(stderr, "CLIPPED %dx%d camera %d\n", w, h, camera);
  char path[512];
  static const char *kNames[] = { "start", "mid", "end", "top" };
  snprintf(path, sizeof(path), "%s/title-%dx%d-%s.ppm", dir, w, h, kNames[camera]);
  FILE *f = fopen(path, "wb");
  if (!f) {
    fprintf(stderr, "cannot write %s\n", path);
    exit(1);
  }
  fprintf(f, "P6\n%d %d\n255\n", w, h);
  fwrite(g_img, 3, (size_t)w * h, f);
  fclose(f);
  free(g_img);
  return clipped;
}

int main(int argc, char **argv) {
  static const int kSizes[][2] = { {1920, 1080}, {2688, 1216}, {1600, 1200}, {1240, 1080}, {2560, 1080},
                                   {5120, 1440}, {640, 480}, {3840, 2160}, {1080, 1920}, {1337, 777} };
  const char *dir = argc > 1 ? argv[1] : ".";
  int clipped = 0;
  for (size_t i = 0; i < sizeof(kSizes) / sizeof(kSizes[0]); i++)
    for (int camera = 0; camera < 4; camera++)
      clipped += Render(dir, kSizes[i][0], kSizes[i][1], camera);
  printf("%s\n", clipped ? "CLIPPED" : "ok: the title frame is inside the picture at every size");
  return clipped != 0;
}
