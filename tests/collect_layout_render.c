// Offline render of the collectibles layout (layout.md "Offline render first"). For each
// window size: the screen shape's picture (grey) with the native view outlined (white),
// then
//   <name>-list.ppm: the checklist plan: title and label rows (grey bands), each row's
//     name (white), coin pips (gold) and marks (blue), the cursor row outlined;
//   <name>-hud.ppm: the status bar's coin slots where the docked HUD puts them (gold,
//     left group red outline; the compact count in the four coin slots) and the overworld banner centred on the picture (the
//     game's block and the marks; split onto two rows where one does not fit).
// Item count 57 (RTDL's overworld levels).
//   cc -I. -o collect_layout_render tests/collect_layout_render.c src/collect_layout.c src/screen_shape.c
//   ./collect_layout_render OUTDIR
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "src/collect_layout.h"
#include "src/screen_shape.h"

static unsigned char *g_img;
static int g_w, g_h, g_k, g_ox, g_oy;  // window size; scale and picture corner in window px

static void Fill(int x0, int y0, int x1, int y1, int r, int g, int b) {
  for (int y = y0 < 0 ? 0 : y0; y < y1 && y < g_h; y++)
    for (int x = x0 < 0 ? 0 : x0; x < x1 && x < g_w; x++) {
      unsigned char *p = g_img + 3 * ((size_t)y * g_w + x);
      p[0] = r, p[1] = g, p[2] = b;
    }
}

// A box in picture pixels.
static void Box(int x0, int y0, int x1, int y1, int r, int g, int b) {
  Fill(g_ox + x0 * g_k, g_oy + y0 * g_k, g_ox + x1 * g_k, g_oy + y1 * g_k, r, g, b);
}

static void Outline(int x0, int y0, int x1, int y1, int r, int g, int b) {
  int t = g_k > 1 ? g_k / 2 : 1;
  Fill(g_ox + x0 * g_k, g_oy + y0 * g_k, g_ox + x1 * g_k, g_oy + y0 * g_k + t, r, g, b);
  Fill(g_ox + x0 * g_k, g_oy + y1 * g_k - t, g_ox + x1 * g_k, g_oy + y1 * g_k, r, g, b);
  Fill(g_ox + x0 * g_k, g_oy + y0 * g_k, g_ox + x0 * g_k + t, g_oy + y1 * g_k, r, g, b);
  Fill(g_ox + x1 * g_k - t, g_oy + y0 * g_k, g_ox + x1 * g_k, g_oy + y1 * g_k, r, g, b);
}

static void Save(const char *dir, const char *name, const char *suffix) {
  char path[512];
  snprintf(path, sizeof(path), "%s/%s-%s.ppm", dir, name, suffix);
  FILE *f = fopen(path, "wb");
  if (!f) {
    perror(path);
    exit(1);
  }
  fprintf(f, "P6\n%d %d\n255\n", g_w, g_h);
  fwrite(g_img, 3, (size_t)g_w * g_h, f);
  fclose(f);
}

static void Picture(const ScreenShape *s) {
  memset(g_img, 0, (size_t)g_w * g_h * 3);
  Box(0, 0, s->picture_width, s->picture_height, 70, 70, 70);
  Outline(s->extra_x, s->extra_y, s->extra_x + 256, s->extra_y + 224, 255, 255, 255);
}

static void RenderList(const ScreenShape *s) {
  int cw = s->picture_width, ch = s->picture_height, items = 57, cursor = 20;
  ChecklistPlan p = Collect_PlanChecklist(cw, ch);
  Box(0, 0, cw, ch, 20, 20, 24);  // the veil
  Box(p.x0[0], p.header_y, p.x0[p.cols - 1] + p.row_w, p.header_y + 8, 110, 110, 110);
  Box(p.x0[0], p.header_y + kCollectRowH + 2, p.x0[p.cols - 1] + p.row_w, p.header_y + kCollectRowH + 10, 90, 90, 90);
  int first = Collect_ChecklistFirst(&p, cursor, items);
  for (int i = first; i < items && i < first + p.page; i++) {
    int col = (i - first) / p.rows, row = (i - first) % p.rows;
    int x = p.x0[col], y = p.y0 + row * kCollectRowH;
    int px = x + p.name_tiles * kCollectGlyph + kCollectGap, mx = px + kCollectPips * kCollectGlyph + kCollectGap;
    Box(x, y, x + p.name_tiles * kCollectGlyph, y + kCollectGlyph, 230, 230, 230);
    Box(px, y, px + kCollectPips * kCollectGlyph, y + kCollectGlyph, 230, 180, 40);
    Box(mx, y, mx + kCollectMarkCols * kCollectGlyph, y + kCollectGlyph, 80, 120, 230);
    if (i == cursor)
      Outline(x - 2, y - 1, x + p.row_w + 2, y + kCollectGlyph + 1, 255, 60, 60);
  }
}

static void RenderHud(const ScreenShape *s) {
  // Docked status bar (screen shape's groups) and the coin slots at columns 8-11, row 2.
  static const HudGroupSpec kGroups[3] = { {16, 112, -1}, {112, 144, 0}, {144, 240, +1} };
  HudGroupPlace hud[3];
  ScreenShape_PlanHud(kGroups, 3, s->extra_x, s->extra_x, 16, hud);
  int vx = s->extra_x;
  Outline(vx + 16 + hud[0].shift, 8, vx + 112 + hud[0].shift, 32, 255, 60, 60);
  Box(vx + 64 + hud[0].shift, 16, vx + 64 + 4 * 8 + hud[0].shift, 24, 230, 180, 40);  // "[coin]3/5"
  // Overworld banner, centred: the game's block (icon box and lives: dark red; name:
  // white) and the compact marks ("[coin]3/5": gold, the star: red), for the longest
  // (19-tile) and a 16-tile name, one under the other.
  static const int kNames[2] = { 19, 16 };
  for (int n = 0; n < 2; n++) {
    int dy = s->extra_y + n * 48;
    int block_w = (11 + kNames[n]) * 8 - 24, marks_w = 6 * 8;
    BannerPlan b = Collect_PlanBanner(s->picture_width, block_w, marks_w);
    int bx = b.block_x;
    Box(bx, dy + 8, bx + 32, dy + 40, 150, 40, 40);
    Box(bx + 32, dy + 32, bx + 48, dy + 40, 150, 40, 40);
    Box(bx + 64, dy + 32, bx + block_w, dy + 40, 230, 230, 230);
    int my = dy + b.marks_row * 8;
    Box(b.marks_x, my, b.marks_x + 4 * 8, my + 8, 230, 180, 40);
    Box(b.marks_x + 5 * 8, my, b.marks_x + marks_w, my + 8, 230, 60, 40);
  }
}

int main(int argc, char **argv) {
  if (argc < 2) {
    fprintf(stderr, "usage: collect_layout_render OUTDIR\n");
    return 1;
  }
  static const struct { const char *name; int w, h; } kLadder[] = {
    {"16x9-1920x1080", 1920, 1080}, {"phone-2688x1216", 2688, 1216}, {"4x3-1600x1200", 1600, 1200},
    {"handheld-1240x1080", 1240, 1080}, {"21x9-2560x1080", 2560, 1080}, {"32x9-5120x1440", 5120, 1440},
    {"tiny-640x480", 640, 480}, {"4k-3840x2160", 3840, 2160}, {"portrait-1080x1920", 1080, 1920},
    {"odd-1337x777", 1337, 777}, {"odd-901x613", 901, 613}, {"original-256", 256, 224},
  };
  for (size_t i = 0; i < sizeof(kLadder) / sizeof(kLadder[0]); i++) {
    ScreenShape s;
    ScreenShape_Solve(kLadder[i].w, kLadder[i].h, 1 << 16, 1 << 16, kScreenShape_Fill, &s);  // 256x224: the Original picture
    g_w = kLadder[i].w, g_h = kLadder[i].h, g_k = s.scale, g_ox = s.dst_x, g_oy = s.dst_y;
    g_img = malloc((size_t)g_w * g_h * 3);
    Picture(&s);
    RenderList(&s);
    Save(argv[1], kLadder[i].name, "list");
    Picture(&s);
    RenderHud(&s);
    Save(argv[1], kLadder[i].name, "hud");
    ChecklistPlan p = Collect_PlanChecklist(s.picture_width, s.picture_height);
    printf("%-20s k=%d picture=%dx%d checklist cols=%d rows=%d name=%d page=%d\n", kLadder[i].name, s.scale,
           s.picture_width, s.picture_height, p.cols, p.rows, p.name_tiles, p.page);
    free(g_img);
  }
  return 0;
}
