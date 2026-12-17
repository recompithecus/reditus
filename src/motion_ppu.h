#ifndef SMW_MOTION_PPU_H_
#define SMW_MOTION_PPU_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// The PPU side of motion interpolation.
//
// Each logic step's render (the same render the plain path does) records, per scanline,
// the BG scroll registers as HDMA and the IRQ left them, and the OAM positions. An
// in-between picture redraws the current PPU state with each layer's scroll and each
// sprite's position blended toward the previous step: the whole-game-pixel part goes into
// the registers and OAM while the line draws, and the rest (under one game pixel) becomes
// a screen-pixel shift. Each canvas pixel gets the group of the layer or sprite that won it
// (a priority level and a shift), so the presenter can draw the groups as planes.
//
// An in-between render starts from the state saved before the step's render and ends by
// restoring the state after it (PPU, DMA, SNES, RAM), so it never changes the game.

enum {
  kMotionMaxGroups = 16,   // group 0 is "no shift"; 1..15 are drawn as planes
  kMotionMaxJump = 24,     // game pixels per step; a larger change snaps (room, pipe, wrap)
};

// Who drew each OAM entry (game-specific data, MotionPpu_SetOwnerFunc). All entries of an
// owner move together, by the owner's motion on screen, so the object stays whole between
// steps (its animation changes at the step). An owner with an id (in `owner`) must be in
// both steps with that id, or its tiles draw where they are now (spawned, slot reused). An
// owner with only a position (has_pos) moves by its position change on the same entry. An owner missing from the previous step
// (spawned, or its slot reused) draws where it is now. Entries without an owner are
// matched by OAM slot.
enum { kMotionMaxOwners = 24 };
typedef struct MotionOwner {
  uint32_t id;       // unique per object (0 = none)
  int16_t x, y;      // level position, game pixels
} MotionOwner;
typedef struct MotionOwners {
  int count;
  MotionOwner owner[kMotionMaxOwners];
  int8_t of_entry[128];  // owner with an id per OAM entry, -1 = none
  bool has_pos[128];     // the entry has an owner position (pos_x, pos_y)
  int16_t pos_x[128], pos_y[128];  // the owner's position on screen (camera-relative)
  int16_t cam_x, cam_y;  // camera (the layer sprites are placed against)
} MotionOwners;
typedef void MotionOwnerFunc(MotionOwners *out, const uint16_t *oam, const uint8_t *high_oam);
// Called at each logic step (after the game ran, before its render).
void MotionPpu_SetOwnerFunc(MotionOwnerFunc *func);

typedef struct MotionGroup {
  int8_t sx, sy;       // screen-pixel shift
  uint8_t prio;        // PPU priority level (draw order, low first)
  int16_t x0, y0, x1, y1;  // canvas bounding box [x0, x1) x [y0, y1)
} MotionGroup;

// A picture at alpha (0 = previous step, 1 = current) for `scale` window pixels per game
// pixel. map receives a group id per canvas pixel (pitch = picture width).
typedef struct MotionShift {
  double alpha;
  int scale;
  uint8_t *map;
} MotionShift;

// Where the frontend keeps its canvas pointer (the canvas the PPU draws into, 32-bit
// pixels, pitch = picture width * 4). Read at each use: the canvas grows with the picture.
void MotionPpu_SetCanvas(uint8_t *const *canvas);

// A logic step's render (the one the plain path does) starts and ends; picture_w/h is the
// canvas size. With `shift` (the last step of a refresh) the same render also draws the
// picture at alpha, so that refresh needs no second render. EndStep returns 1 when it did
// (groups valid), 0 for a plain picture, -1 when it stopped part way (mode 7, mosaic or a
// fade began down the frame): the picture then needs a plain redraw (BeginPlain).
void MotionPpu_BeginStep(int picture_w, int picture_h, const MotionShift *shift);
int MotionPpu_EndStep(const MotionGroup **groups, int *count);

// Prepares an in-between render of the last step at shift->alpha. Returns false when this
// refresh must show the step picture as is (MotionPpu_SnapReason says why).
bool MotionPpu_BeginInBetween(const MotionShift *shift);
// Restores the state after the in-between render. Returns the groups (index = id).
int MotionPpu_EndInBetween(const MotionGroup **groups);
// A plain redraw of the last step: the render between these two leaves no trace.
void MotionPpu_BeginPlain(void);
void MotionPpu_EndPlain(void);
const char *MotionPpu_SnapReason(void);
// Line 120, BG1, last in-between render: current H scroll, previous H, whole px, screen px.
const int *MotionPpu_Debug(void);
// Sprite pixels that won the main screen in the last shifted picture (a sprite that blinks
// out for one refresh shows as a dip).
int MotionPpu_ObjPixels(void);

// Overlays a game draws into the canvas after the PPU (the collectibles' ghost coins): while
// a picture is drawn at alpha, the whole pixels to add to a layer's scroll registers to sit
// where the layer was drawn (0, 0 otherwise), and a canvas box whose pixels then move with
// that layer's remaining screen-pixel shift (drawn on top of everything).
void MotionPpu_LayerScrollShift(int layer, int *dx, int *dy);
void MotionPpu_MarkLayerBox(int layer, int x0, int y0, int x1, int y1);

// An object the game side draws over the finished picture itself (not through OAM, e.g.
// the co-op partner): dx, dy is its screen motion over the step (game pixels, as drawn).
// Gives the whole pixels to add to where it is now so it sits where it was drawn on this
// picture, and makes it the canvas object that MotionPpu_MarkCanvasPixel's object pixels
// move with (by the remaining screen-pixel shift). 0, 0 when no picture is drawn at
// alpha, or when the motion is a jump (it then draws where it is now).
void MotionPpu_CanvasObject(int dx, int dy, int *ix, int *iy);
// Where the native view (the game's own 256x224 window over the level) is on the picture
// last rendered, against its place in that render's canvas: game pixels in X (window
// pixels = x MotionPicture.scale). Nonzero only while the picture slides against a level
// bound and that render was blended (the view then moves with layer 1's blend); a
// vertical slide snaps, so Y is always 0.
double MotionPpu_NativeViewShift(void);
// After a state restore (snapshot load, replay start): later pictures render the restored
// state, not the step before it, and the next step snaps.
void MotionPpu_StateRestored(void);
// Gives a canvas pixel drawn over the picture its motion: the canvas object's (object) or
// none (a still overlay, such as a HUD glyph).
void MotionPpu_MarkCanvasPixel(bool object, int x, int y);
// While on, overlay pixels drawn through Collect_Put move with the canvas object (the last
// MotionPpu_CanvasObject) instead of standing still: a bubble around the partner, a marker
// that slides along an edge with him.
void MotionPpu_OverlayFollowsObject(bool on);
bool MotionPpu_OverlayFollowing(void);
// SMW_MOTION_PROBE_DRAWN: logs where the canvas object was drawn (view x, game pixels,
// before MotionPpu_CanvasObject's whole pixels) against layer 1, as for OAM tiles.
void MotionPpu_ProbeCanvasObject(const char *name, int level_x, int view_x);
// SMW_MOTION_PROBE_DRAWN: logs where a canvas point that moves with the canvas object is
// drawn this picture (window pixels from the canvas corner, X and Y).
void MotionPpu_ProbeCanvasPoint(const char *name, int x, int y);

#endif  // SMW_MOTION_PPU_H_
