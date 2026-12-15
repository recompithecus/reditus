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
  int max_w, max_h;
  size_t pitch;                  // bytes per row of every picture buffer (max_w * 4)
  // The last logic step's picture.
  SDL_Texture *step_tex;
  uint8_t *step_buf;
  bool step_dirty;               // step_buf changed since the last upload
  // The in-between picture: a base drawn unshifted and one plane per motion group.
  bool blend;                    // SMW_MOTION_BLEND=0 turns in-between pictures off
  bool stamp;                    // SMW_MOTION_STAMP=1 draws the refresh number (capture checks)
  SDL_Texture *base_tex;
  uint8_t *base_buf;
  uint8_t *map;                  // group id per canvas pixel (pitch = picture width)
  SDL_Texture *plane_tex[kMotionMaxGroups];
  uint32_t *plane_buf[kMotionMaxGroups];
  MotionTick tick;               // this refresh
  int steps_left;                // logic steps of this refresh not rendered yet
  enum { kStepPlain, kStepShifted, kStepSpoiled } step_state;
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

bool MotionInterp_Init(SDL_Renderer *renderer, double refresh_hz, int max_w, int max_h) {
  g_mi.renderer = renderer;
  g_mi.max_w = max_w;
  g_mi.max_h = max_h;
  g_mi.pitch = (size_t)max_w * 4;
  const char *blend = getenv("SMW_MOTION_BLEND");
  g_mi.blend = !blend || strcmp(blend, "0") != 0;
  g_mi.stamp = getenv("SMW_MOTION_STAMP") != NULL;
  g_mi.step_buf = calloc(g_mi.pitch, max_h);
  g_mi.base_buf = calloc(g_mi.pitch, max_h);
  g_mi.map = calloc((size_t)max_w, max_h);
  g_mi.step_tex = MakeTexture(SDL_BLENDMODE_NONE);
  g_mi.base_tex = MakeTexture(SDL_BLENDMODE_NONE);
  bool ok = g_mi.step_buf && g_mi.base_buf && g_mi.map && g_mi.step_tex && g_mi.base_tex;
  for (int i = 1; i < kMotionMaxGroups && ok; i++) {
    g_mi.plane_buf[i] = calloc(g_mi.pitch, max_h);
    g_mi.plane_tex[i] = MakeTexture(SDL_BLENDMODE_BLEND);
    ok = g_mi.plane_buf[i] && g_mi.plane_tex[i];
  }
  if (!ok) {
    fprintf(stderr, "Motion interpolation: no textures: %s\n", SDL_GetError());
    return false;
  }
  g_mi.nominal_hz = refresh_hz;
  MotionClock_Init(&g_mi.clock, SDL_GetPerformanceFrequency(), kMotionLogicHz, refresh_hz);
  return true;
}

void MotionInterp_Reset(void) {
  MotionClock_Reset(&g_mi.clock);
  g_mi.last_present = 0;
  g_mi.pace_window_count = 0;
}

MotionTick MotionInterp_BeginRefresh(void) {
  uint64_t stamp = g_mi.clock.started && g_mi.last_present ? g_mi.last_present : SDL_GetPerformanceCounter();
  MotionTick tick = MotionClock_Advance(&g_mi.clock, stamp);
  if (tick.snap)
    g_mi.snaps++;
  g_mi.tick = tick;
  g_mi.steps_left = tick.steps;
  return tick;
}

static bool CanBlend(const MotionPicture *pic, MotionTick tick) {
  g_mi.snap_reason = !g_mi.blend ? "blend-off" : tick.snap ? "clock" :
      pic->width > g_mi.max_w || pic->height > g_mi.max_h ? "too-big" : NULL;
  return g_mi.snap_reason == NULL;
}

static MotionShift ShiftFor(const MotionPicture *pic, MotionTick tick) {
  memset(g_mi.map, 0, (size_t)pic->width * pic->height);
  return (MotionShift){ tick.alpha, pic->scale, g_mi.map, pic->canvas };
}

uint8_t *MotionInterp_StepBuffer(const MotionPicture *pic, size_t *pitch) {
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
// pacer at the display mode's rate (or 60 Hz) times the refreshes instead. The check uses
// the raw present-to-present time over a window, not the clock's estimate.
static void CheckPacing(uint64_t now) {
  if (g_mi.paced)
    return;
  if (g_mi.pace_window_count++ == 0) {
    g_mi.pace_window_start = now;
    return;
  }
  if (g_mi.pace_window_count <= kPaceWindow)
    return;
  double mean_ms = TicksToMs(now - g_mi.pace_window_start) / kPaceWindow;
  g_mi.pace_window_count = 0;
  double limit_ms = g_mi.nominal_hz > 0 ? 0.6 * 1000.0 / g_mi.nominal_hz : 2.0;
  if (mean_ms >= limit_ms)
    return;
  uint32_t rate = g_mi.nominal_hz > 0 ? (uint32_t)(g_mi.nominal_hz + 0.5) : 60;
  fprintf(stderr, "Motion interpolation: vsync does not block (%.2f ms per present); pacing at %u Hz\n",
          mean_ms, rate);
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

// Copies each group's pixels into its plane (opaque) inside the group's box; the rest of
// the box is transparent.
static void BuildPlanes(const MotionPicture *pic, const MotionGroup *groups, int n, const uint8_t *base) {
  int w = pic->width;
  int y0 = pic->height, y1 = 0;
  for (int g = 1; g < n; g++) {
    const MotionGroup *gr = &groups[g];
    for (int y = gr->y0; y < gr->y1; y++)
      memset(g_mi.plane_buf[g] + (size_t)y * g_mi.max_w + gr->x0, 0, (size_t)(gr->x1 - gr->x0) * 4);
    if (gr->y0 < y0) y0 = gr->y0;
    if (gr->y1 > y1) y1 = gr->y1;
  }
  for (int y = y0; y < y1; y++) {
    const uint8_t *m = g_mi.map + (size_t)y * w;
    const uint32_t *src = (const uint32_t *)(base + (size_t)y * g_mi.pitch);
    for (int x = 0; x < w; x++) {
      if (m[x])
        g_mi.plane_buf[m[x]][(size_t)y * g_mi.max_w + x] = src[x] | 0xff000000;
    }
  }
}

// The in-between picture: the base unshifted (it fills the sub-pixel gaps), then each
// group's plane at its screen shift, lowest priority first.
static void DrawLayered(const MotionPicture *pic, const MotionGroup *groups, int n, const uint8_t *base) {
  SDL_Rect src = { 0, 0, pic->width, pic->height };
  uint64_t t0 = SDL_GetPerformanceCounter();
  BuildPlanes(pic, groups, n, base);
  uint64_t t1 = SDL_GetPerformanceCounter();
  g_mi.t_planes = t1 - t0;
  SDL_UpdateTexture(g_mi.base_tex, &src, base, (int)g_mi.pitch);
  SDL_RenderSetClipRect(g_mi.renderer, &pic->dst);
  SDL_RenderCopy(g_mi.renderer, g_mi.base_tex, &src, &pic->dst);
  int order[kMotionMaxGroups], count = 0;
  for (int g = 1; g < n; g++) {
    int i = count++;
    while (i > 0 && groups[order[i - 1]].prio > groups[g].prio) {
      order[i] = order[i - 1];
      i--;
    }
    order[i] = g;
  }
  int k = pic->scale;
  for (int i = 0; i < count; i++) {
    int g = order[i];
    const MotionGroup *gr = &groups[g];
    SDL_Rect box = { gr->x0, gr->y0, gr->x1 - gr->x0, gr->y1 - gr->y0 };
    SDL_UpdateTexture(g_mi.plane_tex[g], &box,
                      g_mi.plane_buf[g] + (size_t)box.y * g_mi.max_w + box.x, (int)g_mi.pitch);
    SDL_Rect dst = { pic->dst.x + box.x * k + gr->sx, pic->dst.y + box.y * k + gr->sy, box.w * k, box.h * k };
    SDL_RenderCopy(g_mi.renderer, g_mi.plane_tex[g], &box, &dst);
  }
  SDL_RenderSetClipRect(g_mi.renderer, NULL);
  g_mi.planes_drawn = count;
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

void MotionInterp_Present(const MotionPicture *pic, MotionTick tick, MotionRenderFunc *render) {
  uint64_t t0 = SDL_GetPerformanceCounter();
  SDL_SetRenderDrawColor(g_mi.renderer, 0, 0, 0, 255);
  SDL_RenderClear(g_mi.renderer);
  g_mi.planes_drawn = -1;
  g_mi.t_render = g_mi.t_planes = g_mi.t_draw = 0;
  if (tick.steps > 0 && g_mi.step_state == kStepShifted) {
    // This refresh's step render was drawn at alpha already.
    g_mi.snap_reason = NULL;
    DrawLayered(pic, g_mi.step_groups, g_mi.step_group_count, g_mi.step_buf);
  } else if (!DrawInBetween(pic, tick, render)) {
    EnsurePlainStep(render);
    DrawStep(pic);
  }
  if (g_mi.stamp)
    DrawStamp(pic);
  uint64_t t1 = SDL_GetPerformanceCounter();
  SDL_RenderPresent(g_mi.renderer);
  if (g_mi.paced)
    FramePacer_Wait(&g_mi.pacer);
  uint64_t t2 = SDL_GetPerformanceCounter();
  g_mi.last_present = t2;
  CheckPacing(t2);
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
