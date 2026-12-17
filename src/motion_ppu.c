#include "motion_ppu.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "common_rtl.h"
#include "snes/dma.h"
#include "snes/ppu.h"
#include "snes/snes.h"

extern bool g_new_ppu;
extern Snes *g_snes;

enum {
  // Line index = PPU line + kLineBase. Margin rows reach kLineBase above line 1 and as far
  // below line 224: room for a portrait 4K picture (about 480 rows at 4x).
  kLineBase = 512,
  kLines = kLineBase + 225 + 512 + 1,
  kLayers = 3,                       // BG1..BG3 (mode 1)
};

// What one logic step's render showed, per line and per OAM entry.
typedef struct StepRecord {
  bool valid;
  uint8_t game_mode;
  int picture_w, picture_h;
  bool unsafe;                       // mode 7, mosaic or a fade on some line
  bool have_origin;
  intptr_t origin;                   // canvas offset of view pixel (0, line 1): moves when
  uint32_t pitch;                    //   the picture slides against a level bound
  bool seen[kLines];
  uint8_t bgmode[kLines];
  bool bg3_docked[kLines];           // BG3 is the status bar on this line (fixed in the canvas)
  uint16_t h[kLines][kLayers], v[kLines][kLayers];
  int16_t obj_x[128], obj_y[128];    // 9-bit X (plus the docked HUD's move), 8-bit Y as in OAM
  int16_t seat_x, seat_y;            // netplay: the local camera's offset from the shared one (layer 1's shift)
  int16_t obj_off[128];              // the screen shape's X offset in obj_x (docked HUD, netplay seat)
  uint8_t obj_big[128];
  MotionOwners owners;
} StepRecord;

// Everything a render reads or writes: the PPU (registers, CGRAM and OAM; VRAM is the
// struct's last field and a render never writes it: HDMA and the IRQ handler write
// registers and CGRAM through RtlPpuWrite into g_ppu), DMA (HDMA tables), the SNES state
// (IRQ line) and RAM (the IRQ handler writes flags).
enum { kPpuStateBytes = offsetof(Ppu, vram) };
typedef struct RenderState {
  uint8_t ppu[kPpuStateBytes];
  Dma dma;
  Snes snes;
  uint8_t ram[0x20000];
} RenderState;

typedef struct LineShift {
  int16_t ih[kLayers], iv[kLayers];  // whole game pixels added to the registers
  int8_t sx[kLayers], sy[kLayers];   // screen-pixel shift of the layer on this line
  uint16_t saved_h[kLayers], saved_v[kLayers];
} LineShift;

static struct {
  StepRecord rec[2];
  int cur;                           // rec[cur] = last step, rec[cur ^ 1] = the one before
  MotionOwnerFunc *owner_func;
  int mode;                          // kRecord | kShift while a render runs
  bool line_shifted;                 // the current line's registers are shifted
  bool spoiled;                      // a step render stopped shifting part way
  bool oam_shifted;
  uint16_t oam_saved[0x100];
  uint8_t high_oam_saved[0x20];
  // Shift state.
  double alpha;
  int scale;
  uint8_t *map;
  uint8_t *const *canvas;
  LineShift line;
  int slide_x;                       // canvas columns the picture slid since the previous step
  int8_t obj_sx[128], obj_sy[128];
  int cobj_ix, cobj_sx, cobj_sy;      // the canvas object's shift (MotionPpu_CanvasObject)
  double view_dx;                    // native view's offset on the last render (MotionPpu_NativeViewShift)
  int16_t obj_ix[128], obj_iy[128];  // whole game pixels each OAM entry was moved by
  uint8_t group_of[16][16][16];      // [prio][sx + 8][sy + 8] -> group id (0 = none yet)
  MotionGroup groups[kMotionMaxGroups];
  int group_count;
  const char *snap_reason;
  int obj_pixels;                    // sprite pixels in the last shifted picture (blink check)
  int16_t layer_ih[kLayers], layer_iv[kLayers];  // line 112's whole-pixel shift per layer
  int8_t layer_sx[kLayers], layer_sy[kLayers];   // and its screen-pixel rest
  int debug[8];                      // line 120 BG1, line 100 BG2: current H, previous H, whole px, screen px
  // The state before the last step's render (an in-between render starts from it) and
  // the state after it (restored after an in-between render).
  RenderState pre, post;
} g_mp;

enum {
  kRecord = 1,  // a logic step's render: record the lines and OAM
  kShift = 2,   // draw at alpha: shift layers and sprites, map pixels to groups
};

static int Wrap(int d, int period) {
  d &= period - 1;
  return d >= period / 2 ? d - period : d;
}

static int Round(double v) {
  return (int)floor(v + 0.5);
}

// ---- Recording (a logic step's render) ----

static void RecordOam(StepRecord *r, const Ppu *ppu);
static void StartSprites(Ppu *ppu);

static void RecordLine(Ppu *ppu, int line) {
  int i = line + kLineBase;
  if (i < 0 || i >= kLines)
    return;
  StepRecord *r = &g_mp.rec[g_mp.cur];
  if (!r->have_origin) {
    // First line: the screen shape has placed the picture and docked the HUD.
    r->have_origin = true;
    r->origin = (intptr_t)(ppu->renderBuffer - *g_mp.canvas) + (intptr_t)ppu->extraLeftRight * 4;
    r->pitch = ppu->renderPitch;
    RecordOam(r, ppu);
    if (g_mp.mode & kShift)
      StartSprites(ppu);
  }
  r->seen[i] = true;
  r->bgmode[i] = ppu->bgmode & 7;
  r->bg3_docked[i] = ppu->bg3ClipToView;
  for (int l = 0; l < kLayers; l++) {
    r->h[i][l] = (uint16_t)(ppu->hScroll[l] + ppu->layerShiftX[l]);
    r->v[i][l] = (uint16_t)(ppu->vScroll[l] + ppu->layerShiftY[l]);
  }
  bool mosaic = PPU_mosaicSize(ppu) > 1 && (ppu->mosaic & 0xf);
  bool fade = !PPU_forcedBlank(ppu) && PPU_brightness(ppu) != 15;
  if (r->bgmode[i] == 7 || mosaic || fade) {
    static int probe = -1, last;
    if (probe < 0)
      probe = getenv("SMW_MOTION_PROBE_DRAWN") != NULL;
    if (probe && !r->unsafe && last != snes_frame_counter) {
      last = snes_frame_counter;
      fprintf(stderr, "unsafe-probe f=%d line=%d mode7=%d mosaic=%02x size=%d brightness=%d blank=%d\n", snes_frame_counter, line,
              r->bgmode[i] == 7, ppu->mosaic, PPU_mosaicSize(ppu), PPU_brightness(ppu), PPU_forcedBlank(ppu));
    }
    r->unsafe = true;
  }
}

static void RecordOam(StepRecord *r, const Ppu *ppu) {
  bool ext = ppu->extended && !ppu->objViewOnly;
  for (int e = 0; e < 128; e++) {
    uint16_t w = ppu->oam[e * 2];
    int hi = ppu->highOam[e >> 2] >> ((e & 3) * 2);
    r->obj_off[e] = (int16_t)(ext ? ppu->objOffsetX[e] : 0);
    r->obj_x[e] = (int16_t)(((w & 0xff) | (hi & 1) << 8) + r->obj_off[e]);
    r->obj_y[e] = (int16_t)(w >> 8);
    r->obj_big[e] = (hi >> 1) & 1;
  }
  r->seat_x = (int16_t)ppu->layerShiftX[0];
  r->seat_y = (int16_t)ppu->layerShiftY[0];
}

// ---- In-between render ----

static uint8_t GroupFor(int prio, int sx, int sy, int x, int y) {
  if (sx == 0 && sy == 0)
    return 0;
  uint8_t *slot = &g_mp.group_of[prio & 15][(sx + 8) & 15][(sy + 8) & 15];
  if (*slot == 0) {
    if (g_mp.group_count >= kMotionMaxGroups)
      return 0;  // out of planes: draw it unshifted
    *slot = (uint8_t)g_mp.group_count;
    g_mp.groups[g_mp.group_count++] = (MotionGroup){ (int8_t)sx, (int8_t)sy, (uint8_t)prio, (int16_t)x, (int16_t)y, (int16_t)x, (int16_t)y };
  }
  MotionGroup *g = &g_mp.groups[*slot];
  if (x < g->x0) g->x0 = (int16_t)x;
  if (x >= g->x1) g->x1 = (int16_t)(x + 1);
  if (y < g->y0) g->y0 = (int16_t)y;
  if (y >= g->y1) g->y1 = (int16_t)(y + 1);
  return *slot;
}

// Before a line: blend each layer's scroll between the two steps on this line.
static void ShiftLine(Ppu *ppu, int line) {
  LineShift *s = &g_mp.line;
  memset(s, 0, sizeof(*s));
  int i = line + kLineBase;
  const StepRecord *prev = &g_mp.rec[g_mp.cur ^ 1];
  bool have_prev = i >= 0 && i < kLines && prev->seen[i] && prev->bgmode[i] == (ppu->bgmode & 7);
  double back = 1.0 - g_mp.alpha;
  for (int l = 0; l < kLayers; l++) {
    s->saved_h[l] = ppu->hScroll[l];
    s->saved_v[l] = ppu->vScroll[l];
    if (!have_prev)
      continue;
    // Content sits at origin - scroll in the canvas, so a picture that slid moves it too;
    // the docked status bar does not move with the picture.
    int slide = l == 2 && ppu->bg3ClipToView ? 0 : g_mp.slide_x;
    // The screen shape's layer shift (parallax that follows the slide) is part of the
    // scroll the layer is drawn with.
    int dh = Wrap(ppu->hScroll[l] + ppu->layerShiftX[l] - prev->h[i][l], 1024) - slide;
    int dv = Wrap(ppu->vScroll[l] + ppu->layerShiftY[l] - prev->v[i][l], 1024);
    if (abs(dh) > kMotionMaxJump || abs(dv) > kMotionMaxJump)
      continue;
    // Scroll at alpha: current - (1 - alpha) * delta. Content moves against the scroll.
    double oh = -back * dh, ov = -back * dv;
    int ih = Round(oh), iv = Round(ov);
    s->ih[l] = (int16_t)ih;
    s->iv[l] = (int16_t)iv;
    s->sx[l] = (int8_t)Round(-(oh - ih) * g_mp.scale);
    if ((line == 120 && l == 0) || (line == 100 && l == 1)) {
      int *d = g_mp.debug + l * 4;
      d[0] = ppu->hScroll[l];
      d[1] = prev->h[i][l];
      d[2] = ih;
      d[3] = s->sx[l];
    }
    s->sy[l] = (int8_t)Round(-(ov - iv) * g_mp.scale);
    if (line == 112) {
      // The middle line's shift stands for the layer (overlays drawn after the PPU).
      g_mp.layer_ih[l] = ih, g_mp.layer_iv[l] = iv;
      g_mp.layer_sx[l] = s->sx[l], g_mp.layer_sy[l] = s->sy[l];
    }
    ppu->hScroll[l] = (uint16_t)((ppu->hScroll[l] + ih) & 0x3ff);
    ppu->vScroll[l] = (uint16_t)((ppu->vScroll[l] + iv) & 0x3ff);
  }
}

// After a line: restore the registers and give each pixel the group of its winner.
static void MapLine(Ppu *ppu, int line) {
  LineShift *s = &g_mp.line;
  for (int l = 0; l < kLayers; l++) {
    ppu->hScroll[l] = s->saved_h[l];
    ppu->vScroll[l] = s->saved_v[l];
  }
  int left = -(int)ppu->extraLeftCur, right = 256 + ppu->extraRightCur;
  const uint8_t *row = ppu->renderBuffer + ((ptrdiff_t)line - 1) * (ptrdiff_t)ppu->renderPitch;
  ptrdiff_t first = (row + ((ptrdiff_t)ppu->extraLeftRight + left) * 4 - *g_mp.canvas) / 4;
  int w = (int)(ppu->renderPitch / 4);
  int cy = (int)(first / w), cx0 = (int)(first % w);
  if (first < 0)
    return;
  uint8_t *map = g_mp.map + first;
  int n = right - left;
  if (PPU_forcedBlank(ppu) || !g_new_ppu) {
    memset(map, 0, n);
    return;
  }
  const PpuZbufType *z = ppu->bgBuffers[0].data + ppu->bufOffset + left;
  const PpuZbufType *zsub = ppu->bgBuffers[1].data + ppu->bufOffset + left;
  const uint8_t *oi = ppu->objIndex + ppu->bufOffset + left;
  // Where the main screen shows the backdrop and color math adds the sub screen (SMW puts
  // some backgrounds there), the picture is the sub screen's pixel: move it with its layer.
  // Same condition as PpuDrawWholeLine's sub screen render.
  bool sub = PPU_preventMathMode(ppu) != 3 && PPU_addSubscreen(ppu) && (PPU_mathEnabled(ppu) & 0x20) &&
      ppu->screenEnabled[1] != 0;
  for (int x = 0; x < n; x++) {
    PpuZbufType zz = z[x];
    if (sub && ((zz >> 8) & 0xf) == 5 && (zsub[x] & 0xff) != 0)
      zz = zsub[x];
    int layer = (zz >> 8) & 0xf, prio = zz >> 12;
    int sx = 0, sy = 0;
    if (layer < kLayers) {
      sx = s->sx[layer];
      sy = s->sy[layer];
    } else if (layer == 4 || layer == 6) {
      sx = g_mp.obj_sx[oi[x] & 127];
      sy = g_mp.obj_sy[oi[x] & 127];
    }
    map[x] = GroupFor(prio, sx, sy, cx0 + x, cy);
    g_mp.obj_pixels += layer == 4 || layer == 6;
  }
}

static void LineHook(Ppu *ppu, int line, bool after) {
  if (after) {
    if (g_mp.line_shifted)
      MapLine(ppu, line);
    g_mp.line_shifted = false;
    return;
  }
  if (g_mp.mode & kRecord)
    RecordLine(ppu, line);
  if (!(g_mp.mode & kShift))
    return;
  if ((g_mp.mode & kRecord) && g_mp.rec[g_mp.cur].unsafe) {
    // Mode 7, mosaic or a fade began part way down: the lines above are already shifted.
    g_mp.spoiled = true;
    g_mp.mode &= ~kShift;
    return;
  }
  ShiftLine(ppu, line);
  g_mp.line_shifted = true;
}

// How far an OAM entry moved on the canvas between the two steps. False: draw it where
// it is now (hidden, spawned, its slot reused, changed size).
static bool EntryMotion(const StepRecord *cur, const StepRecord *prev, int e, int *dx, int *dy) {
  if (cur->obj_y[e] == 0xf0)
    return false;
  bool raw = prev->obj_y[e] != 0xf0 && cur->obj_big[e] == prev->obj_big[e];
  int rx = Wrap(cur->obj_x[e] - prev->obj_x[e], 512) + g_mp.slide_x;
  int ry = Wrap(cur->obj_y[e] - prev->obj_y[e], 256);
  // Owner positions are against the shared camera; in netplay each peer draws them against
  // its own camera (the tiles move by the seat offset's change too).
  int sx = -(cur->seat_x - prev->seat_x), sy = -(cur->seat_y - prev->seat_y);
  int o = cur->owners.of_entry[e];
  if (o < 0 && cur->owners.has_pos[e]) {
    // An owner without an id: its position change, if this entry had an owner before.
    if (!prev->owners.has_pos[e] || prev->owners.of_entry[e] >= 0)
      return false;
    *dx = (int16_t)(cur->owners.pos_x[e] - prev->owners.pos_x[e]) + g_mp.slide_x + sx;
    *dy = (int16_t)(cur->owners.pos_y[e] - prev->owners.pos_y[e]) + sy;
    return true;
  }
  if (o < 0) {
    // No owner: by OAM slot, and never against a slot an owner had.
    if (!raw || prev->owners.has_pos[e])
      return false;
    *dx = rx, *dy = ry;
    return true;
  }
  // Every tile of an owner moves with the owner, rigidly: a tile's own OAM motion includes
  // animation offsets (a running pose moves the legs against the head), and blending those
  // per tile tore the object apart between steps (a double image at speed).
  const MotionOwner *a = &cur->owners.owner[o];
  for (int i = 0; i < prev->owners.count; i++) {
    const MotionOwner *b = &prev->owners.owner[i];
    if (b->id != a->id)
      continue;
    *dx = (int16_t)(a->x - b->x) - (int16_t)(cur->owners.cam_x - prev->owners.cam_x) + g_mp.slide_x + sx;
    *dy = (int16_t)(a->y - b->y) - (int16_t)(cur->owners.cam_y - prev->owners.cam_y) + sy;
    return true;
  }
  return false;  // spawned, or its slot reused: draw it where it is now
}

// Sprites: blend each OAM entry's position between the two steps (EntryMotion). An entry
// that jumped too far draws where it is now.
static void ShiftSprites(Ppu *ppu) {
  const StepRecord *cur = &g_mp.rec[g_mp.cur], *prev = &g_mp.rec[g_mp.cur ^ 1];
  double back = 1.0 - g_mp.alpha;
  memcpy(g_mp.oam_saved, ppu->oam, sizeof(g_mp.oam_saved));
  memcpy(g_mp.high_oam_saved, ppu->highOam, sizeof(g_mp.high_oam_saved));
  g_mp.oam_shifted = true;
  for (int e = 0; e < 128; e++) {
    g_mp.obj_sx[e] = g_mp.obj_sy[e] = 0;
    g_mp.obj_ix[e] = g_mp.obj_iy[e] = 0;
    int dx, dy;
    if (!EntryMotion(cur, prev, e, &dx, &dy))
      continue;
    if (abs(dx) > kMotionMaxJump || abs(dy) > kMotionMaxJump || (dx == 0 && dy == 0))
      continue;
    double ox = -back * dx, oy = -back * dy;
    int ix = Round(ox), iy = Round(oy);
    int y = (cur->obj_y[e] + iy) & 0xff;
    if (y == 0xf0)
      iy += iy < 0 ? 1 : -1, y = (cur->obj_y[e] + iy) & 0xff;  // 0xf0 would hide it
    // OAM holds the game's X: the screen shape adds its offset again when it draws.
    int x = (cur->obj_x[e] - cur->obj_off[e] + ix) & 0x1ff;
    ppu->oam[e * 2] = (uint16_t)((x & 0xff) | y << 8);
    uint8_t *hi = &ppu->highOam[e >> 2];
    int bit = (e & 3) * 2;
    *hi = (uint8_t)((*hi & ~(1 << bit)) | ((x >> 8) & 1) << bit);
    g_mp.obj_ix[e] = (int16_t)ix, g_mp.obj_iy[e] = (int16_t)iy;
    g_mp.obj_sx[e] = (int8_t)Round((ox - ix) * g_mp.scale);
    g_mp.obj_sy[e] = (int8_t)Round((oy - iy) * g_mp.scale);
  }
}

static void SaveState(RenderState *s) {
  memcpy(s->ppu, g_ppu, kPpuStateBytes);
  memcpy(&s->dma, g_dma, sizeof(Dma));
  memcpy(&s->snes, g_snes, sizeof(Snes));
  memcpy(s->ram, g_ram, sizeof(s->ram));
}

// Copies a saved state back, keeping where the PPU draws (the frontend sets that).
static void LoadState(const RenderState *s) {
  // The output and the line buffers stay the PPU's current ones: a render may have grown
  // (reallocated) the line buffers since the state was saved.
  uint8_t *buffer = g_ppu->renderBuffer, *obj_index = g_ppu->objIndex;
  uint32_t pitch = g_ppu->renderPitch;
  PpuPixelPrioBufs bg0 = g_ppu->bgBuffers[0], bg1 = g_ppu->bgBuffers[1], obj = g_ppu->objBuffer;
  int32_t buf_offset = g_ppu->bufOffset;
  memcpy(g_ppu, s->ppu, kPpuStateBytes);
  g_ppu->renderBuffer = buffer;
  g_ppu->renderPitch = pitch;
  g_ppu->bgBuffers[0] = bg0;
  g_ppu->bgBuffers[1] = bg1;
  g_ppu->objBuffer = obj;
  g_ppu->objIndex = obj_index;
  g_ppu->bufOffset = buf_offset;
  memcpy(g_dma, &s->dma, sizeof(Dma));
  memcpy(g_snes, &s->snes, sizeof(Snes));
  memcpy(g_ram, s->ram, sizeof(s->ram));
}

// How far the picture moved in the canvas between two steps (rows, columns).
static void Slide(const StepRecord *cur, const StepRecord *prev, int *rows, int *cols) {
  intptr_t d = cur->origin - prev->origin, pitch = (intptr_t)cur->pitch;
  intptr_t r = d >= 0 ? (d + pitch / 2) / pitch : -((-d + pitch / 2) / pitch);
  *rows = (int)r;
  *cols = (int)((d - r * pitch) / 4);
}

static void RestoreOam(Ppu *ppu) {
  if (!g_mp.oam_shifted)
    return;
  memcpy(ppu->oam, g_mp.oam_saved, sizeof(g_mp.oam_saved));
  memcpy(ppu->highOam, g_mp.high_oam_saved, sizeof(g_mp.high_oam_saved));
  g_mp.oam_shifted = false;
}

static void SetupShift(const MotionShift *shift) {
  g_mp.alpha = shift->alpha;
  g_mp.scale = shift->scale;
  g_mp.map = shift->map;
  memset(g_mp.group_of, 0, sizeof(g_mp.group_of));
  g_mp.group_count = 1;  // id 0: unshifted
  g_mp.obj_pixels = 0;
  memset(g_mp.layer_ih, 0, sizeof(g_mp.layer_ih));
  memset(g_mp.layer_iv, 0, sizeof(g_mp.layer_iv));
  memset(g_mp.layer_sx, 0, sizeof(g_mp.layer_sx));
  memset(g_mp.layer_sy, 0, sizeof(g_mp.layer_sy));
}

// ---- Interface ----

static const char *SnapReasonBeforeRender(void);

void MotionPpu_BeginStep(int picture_w, int picture_h, const MotionShift *shift) {
  g_mp.view_dx = 0;
  g_mp.cur ^= 1;
  StepRecord *r = &g_mp.rec[g_mp.cur];
  r->valid = false;
  r->unsafe = false;
  memset(r->seen, 0, sizeof(r->seen));
  r->game_mode = g_ram[0x100];
  r->have_origin = false;
  r->picture_w = picture_w;
  r->picture_h = picture_h;
  r->owners.count = 0;
  memset(r->owners.of_entry, -1, sizeof(r->owners.of_entry));
  memset(r->owners.has_pos, 0, sizeof(r->owners.has_pos));
  if (g_mp.owner_func)
    g_mp.owner_func(&r->owners, g_ppu->oam, g_ppu->highOam);
  SaveState(&g_mp.pre);
  g_mp.mode = kRecord;
  g_mp.spoiled = false;
  g_mp.line_shifted = false;
  g_mp.snap_reason = shift ? SnapReasonBeforeRender() : "not-last-step";
  if (!g_mp.snap_reason) {
    SetupShift(shift);
    g_mp.mode |= kShift;
  }
  g_ppu_line_hook = &LineHook;
}

static void ProbeDrawn(void);

int MotionPpu_EndStep(const MotionGroup **groups, int *count) {
  StepRecord *r = &g_mp.rec[g_mp.cur];
  g_ppu_line_hook = NULL;
  if (g_mp.mode & kShift)
    ProbeDrawn();
  RestoreOam(g_ppu);
  r->valid = true;
  bool shifted = (g_mp.mode & kShift) != 0;
  g_mp.mode = 0;
  *groups = g_mp.groups;
  *count = g_mp.group_count;
  if (g_mp.spoiled)
    return -1;
  return shifted ? 1 : 0;
}

void MotionPpu_StateRestored(void) {
  // The restored state is what the next pictures show until a step runs; the steps
  // recorded before it belong to another timeline, so nothing blends against them.
  SaveState(&g_mp.pre);
  g_mp.rec[0].valid = g_mp.rec[1].valid = false;
  g_mp.view_dx = 0;
}

void MotionPpu_BeginPlain(void) {
  g_mp.view_dx = 0;
  SaveState(&g_mp.post);
  LoadState(&g_mp.pre);
}

void MotionPpu_EndPlain(void) {
  LoadState(&g_mp.post);
}



// What can be checked before the current step's render: everything but its own lines.
static const char *SnapReasonBeforeRender(void) {
  const StepRecord *cur = &g_mp.rec[g_mp.cur], *prev = &g_mp.rec[g_mp.cur ^ 1];
  if (!g_new_ppu) return "old-renderer";
  if (!prev->valid) return "no-previous-step";
  if (cur->game_mode != prev->game_mode) return "game-mode";
  if (cur->picture_w != prev->picture_w || cur->picture_h != prev->picture_h) return "picture-size";
  if (prev->unsafe) return "mode7-mosaic-fade";
  if (!prev->have_origin) return "no-origin";
  return NULL;
}

// The first line of a shifted step render: the picture is placed, so sprites can move.
// A vertical slide stops the shift here (nothing is shifted yet).
static void StartSprites(Ppu *ppu) {
  const StepRecord *cur = &g_mp.rec[g_mp.cur], *prev = &g_mp.rec[g_mp.cur ^ 1];
  int rows = 1;
  if (cur->pitch == prev->pitch)
    Slide(cur, prev, &rows, &g_mp.slide_x);
  if (rows != 0) {
    g_mp.snap_reason = "picture-slid-vertically";
    g_mp.mode &= ~kShift;
    return;
  }
  g_mp.view_dx = -(1.0 - g_mp.alpha) * g_mp.slide_x;
  ShiftSprites(ppu);
  // The screen shape decoded each tile's real position (objHint) from OAM before this
  // first line, i.e. unshifted, and an extended frame draws tiles there: move those too.
  // (An in-between render shifts OAM before the decode, so it needs nothing here.)
  if (ppu->extended) {
    for (int e = 0; e < 128; e++) {
      if (ppu->objHintX[e] != kPpuNoObjHint)
        ppu->objHintX[e] = (int16_t)(ppu->objHintX[e] + g_mp.obj_ix[e]);
      if (ppu->objHintY[e] != kPpuNoObjHint)
        ppu->objHintY[e] = (int16_t)(ppu->objHintY[e] + g_mp.obj_iy[e]);
    }
  }
}

static const char *SnapReason(void) {
  const StepRecord *cur = &g_mp.rec[g_mp.cur], *prev = &g_mp.rec[g_mp.cur ^ 1];
  if (!cur->valid) return "no-previous-step";
  const char *before = SnapReasonBeforeRender();
  if (before) return before;
  if (cur->unsafe) return "mode7-mosaic-fade";
  if (!cur->have_origin || !prev->have_origin || cur->pitch != prev->pitch) return "no-origin";
  int rows, cols;
  Slide(cur, prev, &rows, &cols);
  if (rows != 0) return "picture-slid-vertically";
  return NULL;
}

bool MotionPpu_BeginInBetween(const MotionShift *shift) {
  g_mp.view_dx = 0;
  g_mp.snap_reason = SnapReason();
  if (g_mp.snap_reason)
    return false;
  int rows;
  Slide(&g_mp.rec[g_mp.cur], &g_mp.rec[g_mp.cur ^ 1], &rows, &g_mp.slide_x);
  SetupShift(shift);
  g_mp.view_dx = -(1.0 - g_mp.alpha) * g_mp.slide_x;
  SaveState(&g_mp.post);
  LoadState(&g_mp.pre);
  ShiftSprites(g_ppu);
  g_mp.mode = kShift;
  g_mp.line_shifted = false;
  g_ppu_line_hook = &LineHook;
  return true;
}

int MotionPpu_EndInBetween(const MotionGroup **groups) {
  g_ppu_line_hook = NULL;
  ProbeDrawn();
  g_mp.mode = 0;
  g_mp.oam_shifted = false;  // the state load below restores OAM
  LoadState(&g_mp.post);
  *groups = g_mp.groups;
  return g_mp.group_count;
}

void MotionPpu_SetCanvas(uint8_t *const *canvas) {
  g_mp.canvas = canvas;
}

void MotionPpu_SetOwnerFunc(MotionOwnerFunc *func) {
  g_mp.owner_func = func;
}

void MotionPpu_LayerScrollShift(int layer, int *dx, int *dy) {
  bool on = (g_mp.mode & kShift) && layer >= 0 && layer < kLayers;
  *dx = on ? g_mp.layer_ih[layer] : 0;
  *dy = on ? g_mp.layer_iv[layer] : 0;
}

void MotionPpu_MarkLayerBox(int layer, int x0, int y0, int x1, int y1) {
  if (!(g_mp.mode & kShift) || layer < 0 || layer >= kLayers || !g_mp.map || !g_mp.canvas)
    return;
  int w = g_mp.rec[g_mp.cur].picture_w, h = g_mp.rec[g_mp.cur].picture_h;
  int sx = g_mp.layer_sx[layer], sy = g_mp.layer_sy[layer];
  for (int y = y0 < 0 ? 0 : y0; y < y1 && y < h; y++)
    for (int x = x0 < 0 ? 0 : x0; x < x1 && x < w; x++)
      g_mp.map[(size_t)y * w + x] = GroupFor(15, sx, sy, x, y);
}

void MotionPpu_CanvasObject(int dx, int dy, int *ix, int *iy) {
  g_mp.cobj_ix = g_mp.cobj_sx = g_mp.cobj_sy = 0;
  *ix = *iy = 0;
  if (!(g_mp.mode & kShift))
    return;
  dx += g_mp.slide_x;  // as an OAM entry's motion (EntryMotion)
  if (abs(dx) > kMotionMaxJump || abs(dy) > kMotionMaxJump)
    return;
  double back = 1.0 - g_mp.alpha, ox = -back * dx, oy = -back * dy;
  *ix = Round(ox), *iy = Round(oy);
  g_mp.cobj_ix = *ix;
  g_mp.cobj_sx = Round((ox - *ix) * g_mp.scale);
  g_mp.cobj_sy = Round((oy - *iy) * g_mp.scale);
}

static bool g_overlay_follows;

void MotionPpu_OverlayFollowsObject(bool on) {
  g_overlay_follows = on;
}

bool MotionPpu_OverlayFollowing(void) {
  return g_overlay_follows;
}

void MotionPpu_MarkCanvasPixel(bool object, int x, int y) {
  if (!(g_mp.mode & kShift) || !g_mp.map || !g_mp.canvas)
    return;
  int w = g_mp.rec[g_mp.cur].picture_w, h = g_mp.rec[g_mp.cur].picture_h;
  if (x < 0 || y < 0 || x >= w || y >= h)
    return;
  g_mp.map[(size_t)y * w + x] = object ? GroupFor(15, g_mp.cobj_sx, g_mp.cobj_sy, x, y) : 0;
}

double MotionPpu_NativeViewShift(void) {
  return g_mp.view_dx;
}

int MotionPpu_ObjPixels(void) {
  return g_mp.obj_pixels;
}

const int *MotionPpu_Debug(void) {
  return g_mp.debug;
}

// SMW_MOTION_PROBE_DRAWN=1: after each picture drawn at alpha, for each tile whose owner
// (with an id) did not move in the level, where the tile was drawn (window pixels, X)
// against where layer 1 put level X 0 on line 112. Constant for a level-fixed sprite.
// Also, per owner with an id: whether all its drawn tiles got the same shift this picture
// (one object, rigid): "rigid-probe" with the owner's id, tiles and distinct shifts.
static void ProbeRigid(const StepRecord *cur) {
  for (int o = 0; o < cur->owners.count; o++) {
    int n = 0, first = 0, distinct = 0;
    for (int e = 0; e < 128; e++) {
      if (cur->owners.of_entry[e] != o || g_ppu->objDrawnX[e] == kPpuNoObjHint)
        continue;
      int s = g_mp.obj_ix[e] * g_mp.scale + g_mp.obj_sx[e];
      if (n++ == 0)
        first = s, distinct = 1;
      else if (s != first)
        distinct = 2;
    }
    if (n)
      fprintf(stderr, "rigid-probe f=%d step=%d id=%x tiles=%d shift=%d %s\n", snes_frame_counter,
              (g_mp.mode & kRecord) != 0, (unsigned)cur->owners.owner[o].id, n, first, distinct > 1 ? "SPLIT" : "one");
  }
}

static void ProbeDrawn(void) {
  static int enabled = -1;
  if (enabled < 0)
    enabled = getenv("SMW_MOTION_PROBE_DRAWN") != NULL;
  const StepRecord *cur = &g_mp.rec[g_mp.cur], *prev = &g_mp.rec[g_mp.cur ^ 1];
  if (enabled && g_ppu->extended)
    ProbeRigid(cur);
  int li = 112 + kLineBase;
  if (!enabled || !g_ppu->extended || !cur->seen[li])
    return;
  int k = g_mp.scale;
  int layer0 = -(cur->h[li][0] + g_mp.layer_ih[0]) * k + g_mp.layer_sx[0];
  for (int e = 0; e < 128; e++) {
    int o = cur->owners.of_entry[e];
    if (e == 68 && cur->owners.has_pos[e] && g_ppu->objDrawnX[e] != kPpuNoObjHint) {
      // The player's first OAM entry: its owner position (where the game drew from).
      int wx = cur->owners.pos_x[e] + cur->owners.cam_x, drawn = g_ppu->objDrawnX[e] * k + g_mp.obj_sx[e];
      fprintf(stderr, "drawn-probe f=%d step=%d e=%d id=player moved=1 wx=%d tile=%d layer0=%d rel=0\n", snes_frame_counter,
              (g_mp.mode & kRecord) != 0, e, wx, drawn, layer0);
    }
    if (o < 0 || g_ppu->objDrawnX[e] == kPpuNoObjHint)
      continue;
    const MotionOwner *a = &cur->owners.owner[o];
    for (int i = 0; i < prev->owners.count; i++) {
      const MotionOwner *b = &prev->owners.owner[i];
      if (b->id == a->id) {
        int drawn = g_ppu->objDrawnX[e] * k + g_mp.obj_sx[e];
        fprintf(stderr, "drawn-probe f=%d step=%d e=%d id=%x moved=%d wx=%d tile=%d layer0=%d rel=%d\n", snes_frame_counter,
                (g_mp.mode & kRecord) != 0, e, (unsigned)a->id, b->x != a->x || b->y != a->y, a->x, drawn, layer0,
                drawn - layer0 - a->x * k);
        break;
      }
    }
  }
}

void MotionPpu_ProbeCanvasObject(const char *name, int level_x, int view_x) {
  static int enabled = -1;
  if (enabled < 0)
    enabled = getenv("SMW_MOTION_PROBE_DRAWN") != NULL;
  const StepRecord *cur = &g_mp.rec[g_mp.cur];
  int li = 112 + kLineBase;
  if (!enabled || !(g_mp.mode & kShift) || !g_ppu->extended || !cur->seen[li])
    return;
  int k = g_mp.scale;
  int layer0 = -(cur->h[li][0] + g_mp.layer_ih[0]) * k + g_mp.layer_sx[0];
  int drawn = (view_x + g_mp.cobj_ix) * k + g_mp.cobj_sx;
  fprintf(stderr, "drawn-probe f=%d step=%d e=0 id=%s moved=1 wx=%d tile=%d layer0=%d rel=0\n", snes_frame_counter,
          (g_mp.mode & kRecord) != 0, name, level_x, drawn, layer0);
}

void MotionPpu_ProbeCanvasPoint(const char *name, int x, int y) {
  static int enabled = -1;
  if (enabled < 0)
    enabled = getenv("SMW_MOTION_PROBE_DRAWN") != NULL;
  if (!enabled || !(g_mp.mode & kShift))
    return;
  int k = g_mp.scale;
  fprintf(stderr, "point-probe f=%d step=%d id=%s x=%d y=%d\n", snes_frame_counter, (g_mp.mode & kRecord) != 0, name,
          x * k + g_mp.cobj_sx, y * k + g_mp.cobj_sy);
}

const char *MotionPpu_SnapReason(void) {
  return g_mp.snap_reason;
}
