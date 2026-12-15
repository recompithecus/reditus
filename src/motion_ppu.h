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

typedef struct MotionGroup {
  int8_t sx, sy;       // screen-pixel shift
  uint8_t prio;        // PPU priority level (draw order, low first)
  int16_t x0, y0, x1, y1;  // canvas bounding box [x0, x1) x [y0, y1)
} MotionGroup;

// A logic step's render starts and ends; picture_w/h is the canvas size it drew.
void MotionPpu_BeginStep(void);
void MotionPpu_EndStep(int picture_w, int picture_h);

// Prepares an in-between render at alpha (0 = previous step, 1 = current) for `scale`
// window pixels per game pixel. map receives a group id per canvas pixel; canvas is the
// buffer the PPU draws into. Returns false when this refresh must show the step picture
// as is (MotionPpu_SnapReason says why).
bool MotionPpu_BeginInBetween(double alpha, int scale, uint8_t *map, const uint8_t *canvas);
// Restores the state after the in-between render. Returns the groups (index = id).
int MotionPpu_EndInBetween(const MotionGroup **groups);
const char *MotionPpu_SnapReason(void);
// Line 120, BG1, last in-between render: current H scroll, previous H, whole px, screen px.
const int *MotionPpu_Debug(void);

#endif  // SMW_MOTION_PPU_H_
