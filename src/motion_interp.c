#include "netplay.h"
#include "motion_interp.h"

#include <stdlib.h>
#include <string.h>

#include "frame_pacer.h"
#include "motion_ppu.h"

enum {
  kPaceWindow = 120,  // presents per check of whether vsync blocks
};

static struct {
  SDL_Renderer *renderer;
  int max_w, max_h;              // buffer and texture size; grows with the picture
  size_t pitch;                  // bytes per row of every picture buffer (max_w * 4)
  // The last logic step's picture.
  SDL_Texture *step_tex;
  uint8_t *step_buf;
  bool step_dirty;               // step_buf changed since the last upload
  // The in-between picture: drawn unshifted, then its shifted runs again (DrawLayered).
  bool blend;                    // SMW_MOTION_BLEND=0 turns in-between pictures off
  bool stamp;                    // SMW_MOTION_STAMP=1 draws the refresh number (capture checks)
  SDL_Texture *base_tex;
  uint8_t *base_buf;
  uint8_t *map;                  // group id per canvas pixel (pitch = picture width)
  struct Run *runs;              // shifted runs and their quads (grown as needed)
  int runs_cap;
  SDL_Vertex *verts;
  int verts_cap;
  int *indices;
  int indices_cap;
  MotionTick tick;               // this refresh
  int steps_left;                // logic steps of this refresh not rendered yet
  enum { kStepPlain, kStepShifted, kStepSpoiled } step_state;
  MotionPicture step_pic;        // the picture the last step was rendered for
  bool window_changed;           // since the last step: no in-between pictures until the next
  MotionGroup step_groups[kMotionMaxGroups];
  int step_group_count;
  int planes_drawn;              // last refresh: planes drawn, -1 = the step picture as is
  const char *snap_reason;       // why the last refresh drew the step picture
  uint64_t t_render, t_planes, t_draw;  // last in-between picture: ticks per part
  // Clock and pacing.
  MotionClock clock;
  double nominal_hz;
  FramePacer pacer;
  bool paced;
  uint64_t last_present;
  uint64_t pace_window_start;
  uint64_t pace_window_present;  // ticks spent inside the present call this window
  int pace_window_count;
  uint32_t snaps;
  MotionLogInfo log;
} g_mi;

static uint64_t PacerNow(void *ctx) { return SDL_GetPerformanceCounter(); }
static void PacerSleepMs(void *ctx, uint32_t ms) { SDL_Delay(ms); }
static void PacerYield(void *ctx) { SDL_Delay(0); }

static double TicksToMs(uint64_t t) {
  return (double)t * 1000.0 / (double)SDL_GetPerformanceFrequency();
}

static SDL_Texture *MakeTexture(SDL_BlendMode blend) {
  SDL_Texture *t = SDL_CreateTexture(g_mi.renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
                                     g_mi.max_w, g_mi.max_h);
  if (t)
    SDL_SetTextureBlendMode(t, blend);
  return t;
}

// Grows the picture buffers and textures to hold w x h (they never shrink). The pictures
// in them are lost; a picture that grew snaps anyway (picture-size).
static bool EnsureCapacity(int w, int h) {
  if (w <= g_mi.max_w && h <= g_mi.max_h && g_mi.step_tex)
    return true;
  int nw = w > g_mi.max_w ? (w + 63) & ~63 : g_mi.max_w;
  int nh = h > g_mi.max_h ? (h + 63) & ~63 : g_mi.max_h;
  free(g_mi.step_buf);
  free(g_mi.base_buf);
  free(g_mi.map);
  if (g_mi.step_tex) SDL_DestroyTexture(g_mi.step_tex);
  if (g_mi.base_tex) SDL_DestroyTexture(g_mi.base_tex);
  g_mi.max_w = nw;
  g_mi.max_h = nh;
  g_mi.pitch = (size_t)nw * 4;
  g_mi.step_buf = calloc(g_mi.pitch, nh);
  g_mi.base_buf = calloc(g_mi.pitch, nh);
  g_mi.map = calloc((size_t)nw, nh);
  g_mi.step_tex = MakeTexture(SDL_BLENDMODE_NONE);
  g_mi.base_tex = MakeTexture(SDL_BLENDMODE_NONE);
  g_mi.step_dirty = true;
  g_mi.step_state = kStepPlain;
  bool ok = g_mi.step_buf && g_mi.base_buf && g_mi.map && g_mi.step_tex && g_mi.base_tex;
  if (!ok) {
    fprintf(stderr, "Motion interpolation: no %dx%d picture buffers: %s\n", nw, nh, SDL_GetError());
    g_mi.max_w = g_mi.max_h = 0;
  }
  return ok;
}

bool MotionInterp_Init(SDL_Renderer *renderer, double refresh_hz) {
  g_mi.renderer = renderer;
  const char *blend = getenv("SMW_MOTION_BLEND");
  g_mi.blend = !blend || strcmp(blend, "0") != 0;
  g_mi.stamp = getenv("SMW_MOTION_STAMP") != NULL;
  if (!EnsureCapacity(256, 224))
    return false;
  g_mi.nominal_hz = refresh_hz;
  MotionClock_Init(&g_mi.clock, SDL_GetPerformanceFrequency(), kMotionLogicHz, refresh_hz);
  return true;
}

void MotionInterp_StateRestored(void) {
  MotionPpu_StateRestored();
  g_mi.step_state = kStepSpoiled;  // the next picture renders the restored state, plain
}

void MotionInterp_Reset(void) {
  MotionClock_Reset(&g_mi.clock);
  g_mi.last_present = 0;
  g_mi.pace_window_count = 0;
}

bool MotionInterp_MayStep(MotionTick *tick, int done) {
  enum { kMotionMaxHoldMs = 250 };
  static uint64_t held_since;
  if (!net_active || Net_StepReady()) {
    held_since = 0;
    return true;
  }
  uint64_t now = SDL_GetPerformanceCounter();
  if (!held_since)
    held_since = now;
  if ((now - held_since) * 1000 / SDL_GetPerformanceFrequency() >= kMotionMaxHoldMs)
    return true;
  MotionClock_Hold(&g_mi.clock, tick->steps - done);
  tick->steps = done;
  tick->alpha = 1;
  return false;
}

MotionTick MotionInterp_BeginRefresh(void) {
  uint64_t stamp = g_mi.clock.started && g_mi.last_present ? g_mi.last_present : SDL_GetPerformanceCounter();
  // A blocking input wait is not time we can win back with a second
  // blocking step. At 60+ Hz show the first step if no second pad is queued.
  if (net_active)
    g_mi.clock.max_steps = g_mi.nominal_hz >= 59 && !Net_CanCatchUp() ? 1 : 2;
  MotionTick tick = MotionClock_Advance(&g_mi.clock, stamp);
  if (tick.snap)
    g_mi.snaps++;
  g_mi.tick = tick;
  g_mi.steps_left = tick.steps;
  return tick;
}

static bool CanBlend(const MotionPicture *pic, MotionTick tick) {
  g_mi.snap_reason = !g_mi.blend ? "blend-off" : tick.snap ? "clock" : g_mi.window_changed ? "window-changed" :
      !EnsureCapacity(pic->width, pic->height) ? "no-memory" : NULL;
  return g_mi.snap_reason == NULL;
}

static MotionShift ShiftFor(const MotionPicture *pic, MotionTick tick) {
  memset(g_mi.map, 0, (size_t)pic->width * pic->height);
  return (MotionShift){ tick.alpha, pic->scale, g_mi.map };
}

uint8_t *MotionInterp_StepBuffer(const MotionPicture *pic, size_t *pitch) {
  EnsureCapacity(pic->width, pic->height);
  *pitch = g_mi.pitch;
  // The last step of a refresh is drawn at this refresh's alpha in the same render.
  bool last = --g_mi.steps_left <= 0;
  MotionShift shift;
  bool blend = last && CanBlend(pic, g_mi.tick);
  if (blend)
    shift = ShiftFor(pic, g_mi.tick);
  MotionPpu_BeginStep(pic->width, pic->height, blend ? &shift : NULL);
  return g_mi.step_buf;
}

void MotionInterp_StepRendered(const MotionPicture *pic) {
  const MotionGroup *groups;
  int r = MotionPpu_EndStep(&groups, &g_mi.step_group_count);
  g_mi.step_state = r > 0 ? kStepShifted : r < 0 ? kStepSpoiled : kStepPlain;
  g_mi.step_pic = *pic;
  g_mi.window_changed = false;
  if (r > 0)
    memcpy(g_mi.step_groups, groups, sizeof(MotionGroup) * g_mi.step_group_count);
  g_mi.step_dirty = true;
}

// The step picture without any shift (for a refresh that snaps after a shifted render).
static void EnsurePlainStep(MotionRenderFunc *render) {
  if (g_mi.step_state == kStepPlain)
    return;
  MotionPpu_BeginPlain();
  render(g_mi.step_buf, g_mi.pitch);
  MotionPpu_EndPlain();
  g_mi.step_state = kStepPlain;
  g_mi.step_dirty = true;
}

// Vsync that does not block (a compositor that never throttles) would spin; then a frame
// pacer at the display mode's rate (or 60 Hz) times the refreshes instead. The display
// mode's rate is not trusted for this: a nested compositor reports 60 Hz (XWayland RandR)
// while it delivers frames at the panel's 144. Vsync blocks when the present call itself
// waits: the check is the share of time spent inside it over a window (under 10 % means
// it returns at once; under vsync that only happens when the game misses refreshes
// anyway), plus a refresh rate no panel has (over 1000 Hz).
static void CheckPacing(uint64_t now, uint64_t present_ticks) {
  if (g_mi.paced)
    return;
  if (g_mi.pace_window_count++ == 0) {
    g_mi.pace_window_start = now;
    g_mi.pace_window_present = 0;
    return;
  }
  g_mi.pace_window_present += present_ticks;
  if (g_mi.pace_window_count <= kPaceWindow)
    return;
  double mean_ms = TicksToMs(now - g_mi.pace_window_start) / kPaceWindow;
  double present_ms = TicksToMs(g_mi.pace_window_present) / kPaceWindow;
  g_mi.pace_window_count = 0;
  bool blocks = present_ms >= 0.1 * mean_ms && mean_ms >= 1.0;
  if (blocks)
    return;
  uint32_t rate = g_mi.nominal_hz > 0 ? (uint32_t)(g_mi.nominal_hz + 0.5) : 60;
  fprintf(stderr, "Motion interpolation: vsync does not block (%.2f ms per refresh, %.2f in the present); pacing at %u Hz\n",
          mean_ms, present_ms, rate);
  FramePacer_Init(&g_mi.pacer, (FramePacerClock){ PacerNow, PacerSleepMs, PacerYield, NULL, SDL_GetPerformanceFrequency() }, rate);
  g_mi.paced = true;
}

static void DrawStep(const MotionPicture *pic) {
  SDL_Rect src = { 0, 0, pic->width, pic->height };
  if (g_mi.step_dirty) {
    SDL_UpdateTexture(g_mi.step_tex, &src, g_mi.step_buf, (int)g_mi.pitch);
    g_mi.step_dirty = false;
  }
  SDL_RenderCopy(g_mi.renderer, g_mi.step_tex, &src, &pic->dst);
}

// Runs of a group's pixels on one row of the map.
typedef struct Run { int16_t x, y, len; uint8_t group; } Run;

static bool Reserve(void **buf, int *cap, int need, size_t size) {
  if (need <= *cap)
    return true;
  int n = *cap ? *cap : 4096;
  while (n < need)
    n *= 2;
  void *p = realloc(*buf, (size_t)n * size);
  if (!p)
    return false;
  *buf = p;
  *cap = n;
  return true;
}

// Finds every run of shifted pixels (group != 0) in the map, row by row.
static int FindRuns(const MotionPicture *pic, const MotionGroup *groups, int n) {
  int y0 = pic->height, y1 = 0, count = 0;
  for (int g = 1; g < n; g++) {
    if (groups[g].y0 < y0) y0 = groups[g].y0;
    if (groups[g].y1 > y1) y1 = groups[g].y1;
  }
  int w = pic->width;
  for (int y = y0; y < y1; y++) {
    const uint8_t *m = g_mi.map + (size_t)y * w;
    for (int x = 0; x < w;) {
      uint8_t g = m[x];
      int start = x;
      while (++x < w && m[x] == g) {}
      if (!g)
        continue;
      if (!Reserve((void **)&g_mi.runs, &g_mi.runs_cap, count + 1, sizeof(Run)))
        return count;
      g_mi.runs[count++] = (Run){ (int16_t)start, (int16_t)y, (int16_t)(x - start), g };
    }
  }
  return count;
}

// One quad per run: cut from the picture's texture, drawn at its group's shift. Groups go
// lowest priority first, so where shifted runs overlap the right one ends on top.
static int BuildQuads(const MotionPicture *pic, const MotionGroup *groups, int n, int runs) {
  int order[kMotionMaxGroups], count = 0;
  for (int g = 1; g < n; g++) {
    int i = count++;
    while (i > 0 && groups[order[i - 1]].prio > groups[g].prio) {
      order[i] = order[i - 1];
      i--;
    }
    order[i] = g;
  }
  if (!Reserve((void **)&g_mi.verts, &g_mi.verts_cap, runs * 4, sizeof(SDL_Vertex)) ||
      !Reserve((void **)&g_mi.indices, &g_mi.indices_cap, runs * 6, sizeof(int)))
    return 0;
  float k = (float)pic->scale, tw = (float)g_mi.max_w, th = (float)g_mi.max_h;
  SDL_Color white = { 255, 255, 255, 255 };
  int q = 0;
  for (int i = 0; i < count; i++) {
    int g = order[i];
    float ox = pic->dst.x + groups[g].sx, oy = pic->dst.y + groups[g].sy;
    for (int r = 0; r < runs; r++) {
      const Run *run = &g_mi.runs[r];
      if (run->group != g)
        continue;
      float x0 = ox + run->x * k, x1 = x0 + run->len * k, y0 = oy + run->y * k, y1 = y0 + k;
      float u0 = run->x / tw, u1 = (run->x + run->len) / tw, v0 = run->y / th, v1 = (run->y + 1) / th;
      SDL_Vertex *v = g_mi.verts + q * 4;
      v[0] = (SDL_Vertex){ { x0, y0 }, white, { u0, v0 } };
      v[1] = (SDL_Vertex){ { x1, y0 }, white, { u1, v0 } };
      v[2] = (SDL_Vertex){ { x1, y1 }, white, { u1, v1 } };
      v[3] = (SDL_Vertex){ { x0, y1 }, white, { u0, v1 } };
      int *ix = g_mi.indices + q * 6;
      ix[0] = q * 4; ix[1] = q * 4 + 1; ix[2] = q * 4 + 2;
      ix[3] = q * 4; ix[4] = q * 4 + 2; ix[5] = q * 4 + 3;
      q++;
    }
  }
  return q;
}

// The in-between picture: the whole picture unshifted (it fills the sub-pixel gaps), then
// every shifted run again from the same texture at its group's shift. One upload.
static void DrawLayered(const MotionPicture *pic, const MotionGroup *groups, int n, const uint8_t *base) {
  SDL_Rect src = { 0, 0, pic->width, pic->height };
  uint64_t t0 = SDL_GetPerformanceCounter();
  int runs = FindRuns(pic, groups, n);
  int quads = BuildQuads(pic, groups, n, runs);
  uint64_t t1 = SDL_GetPerformanceCounter();
  g_mi.t_planes = t1 - t0;
  SDL_UpdateTexture(g_mi.base_tex, &src, base, (int)g_mi.pitch);
  SDL_RenderSetClipRect(g_mi.renderer, &pic->dst);
  SDL_RenderCopy(g_mi.renderer, g_mi.base_tex, &src, &pic->dst);
  if (quads)
    SDL_RenderGeometry(g_mi.renderer, g_mi.base_tex, g_mi.verts, quads * 4, g_mi.indices, quads * 6);
  SDL_RenderSetClipRect(g_mi.renderer, NULL);
  g_mi.planes_drawn = n - 1;
  g_mi.t_draw = SDL_GetPerformanceCounter() - t1;
}

// Draws the picture at alpha between the last two steps; false when it must snap.
static bool DrawInBetween(const MotionPicture *pic, MotionTick tick, MotionRenderFunc *render) {
  if (!CanBlend(pic, tick))
    return false;
  uint64_t t0 = SDL_GetPerformanceCounter();
  MotionShift shift = ShiftFor(pic, tick);
  if (!MotionPpu_BeginInBetween(&shift)) {
    g_mi.snap_reason = MotionPpu_SnapReason();
    return false;
  }
  render(g_mi.base_buf, g_mi.pitch);
  const MotionGroup *groups;
  int n = MotionPpu_EndInBetween(&groups);
  g_mi.t_render = SDL_GetPerformanceCounter() - t0;
  DrawLayered(pic, groups, n, g_mi.base_buf);
  return true;
}

// The refresh number as 16 squares (bit 0 at the left, white = 1) along the top-left
// edge of the picture, so a capture can be matched to the frame log.
static void DrawStamp(const MotionPicture *pic) {
  uint32_t n = (uint32_t)g_mi.clock.refreshes;
  for (int b = 0; b < 16; b++) {
    uint8_t v = (n >> b) & 1 ? 255 : 0;
    SDL_SetRenderDrawColor(g_mi.renderer, v, v, v, 255);
    SDL_Rect r = { pic->dst.x + b * 16, pic->dst.y, 16, 16 };
    SDL_RenderFillRect(g_mi.renderer, &r);
  }
}

static MotionPresentHook *g_present_before, *g_present_after;

void MotionInterp_SetPresentHooks(MotionPresentHook *before, MotionPresentHook *after) {
  g_present_before = before;
  g_present_after = after;
}

void MotionInterp_Present(const MotionPicture *pic, MotionTick tick, MotionRenderFunc *render) {
  uint64_t t0 = SDL_GetPerformanceCounter();
  if (g_present_before)
    g_present_before(g_mi.renderer, pic);
  SDL_SetRenderDrawColor(g_mi.renderer, 0, 0, 0, 255);
  SDL_RenderClear(g_mi.renderer);
  g_mi.planes_drawn = -1;
  g_mi.t_render = g_mi.t_planes = g_mi.t_draw = 0;
  bool same_shape = pic->scale == g_mi.step_pic.scale && pic->width == g_mi.step_pic.width &&
      pic->height == g_mi.step_pic.height && SDL_RectEquals(&pic->dst, &g_mi.step_pic.dst);
  if (!same_shape) {
    // The window changed since the step was drawn: draw the step again for this shape.
    // The next step snaps (picture size) and blending resumes after it.
    EnsureCapacity(pic->width, pic->height);
    g_mi.step_state = kStepSpoiled;
    EnsurePlainStep(render);
    g_mi.step_pic = *pic;
    g_mi.window_changed = true;
    g_mi.snap_reason = "window-changed";
    DrawStep(pic);
  } else if (tick.steps > 0 && g_mi.step_state == kStepShifted) {
    // This refresh's step render was drawn at alpha already.
    g_mi.snap_reason = NULL;
    DrawLayered(pic, g_mi.step_groups, g_mi.step_group_count, g_mi.step_buf);
  } else if (!DrawInBetween(pic, tick, render)) {
    EnsurePlainStep(render);
    DrawStep(pic);
  }
  if (g_present_after)  // before the stamp (never warped) and before t1 (present time)
    g_present_after(g_mi.renderer, pic);
  if (g_mi.stamp)
    DrawStamp(pic);
  uint64_t t1 = SDL_GetPerformanceCounter();
  SDL_RenderPresent(g_mi.renderer);
  if (g_mi.paced)
    FramePacer_Wait(&g_mi.pacer);
  uint64_t t2 = SDL_GetPerformanceCounter();
  g_mi.last_present = t2;
  CheckPacing(t2, t2 - t1);
  g_mi.log = (MotionLogInfo){
    .present_ms = TicksToMs(t2 - t1),
    .interp_ms = TicksToMs(t1 - t0),
    .presented_at = t2,
    .snaps = g_mi.snaps,
    .paced = g_mi.paced,
    .refresh_hz = MotionClock_RefreshHz(&g_mi.clock),
    .planes = g_mi.planes_drawn,
    .snap_reason = g_mi.planes_drawn < 0 ? g_mi.snap_reason : NULL,
    .inbetween_render_ms = TicksToMs(g_mi.t_render),
    .planes_ms = TicksToMs(g_mi.t_planes),
    .draw_ms = TicksToMs(g_mi.t_draw),
  };
}

MotionLogInfo MotionInterp_LogInfo(void) {
  return g_mi.log;
}

const MotionClock *MotionInterp_Clock(void) {
  return &g_mi.clock;
}
