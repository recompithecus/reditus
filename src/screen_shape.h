#ifndef SMW_SCREEN_SHAPE_H_
#define SMW_SCREEN_SHAPE_H_

#include <stdbool.h>

// Integer-scale screen shape solver. Pure: no SDL, no game state.
//
// k = max(1, floor(min(W / 256, H / 224))). The canvas is floor(W / k) x floor(H / k)
// game pixels. The game keeps its native 256x224 view in the middle; whole, symmetric
// margins grow it, capped per axis by what the engine can fill. Everything else is black.

enum {
  kScreenShapeNativeWidth = 256,
  kScreenShapeNativeHeight = 224,
};

typedef enum ScreenShapeMode {
  kScreenShape_Fill = 0,      // more world, same pixels
  kScreenShape_Original = 1,  // native 256x224 at integer scale, centred
} ScreenShapeMode;

typedef struct ScreenShape {
  int scale;            // k, window pixels per game pixel
  int canvas_width;     // floor(W / k), game pixels
  int canvas_height;    // floor(H / k), game pixels
  int extra_x;          // margin columns per side that the game fills
  int extra_y;          // margin rows per side that the game fills
  int picture_width;    // 256 + 2 * extra_x, game pixels
  int picture_height;   // 224 + 2 * extra_y, game pixels
  int dst_x, dst_y;     // window position of the picture's top-left corner (centred)
  int dst_w, dst_h;     // picture size in window pixels (picture * k)
} ScreenShape;

// Solves the shape for a drawable of w x h. cap_x / cap_y bound the margin per side.
// Returns false (and leaves *out unchanged) when w or h is not usable, such as a
// minimised window; the caller then keeps its last shape.
bool ScreenShape_Solve(int w, int h, int cap_x, int cap_y, ScreenShapeMode mode, ScreenShape *out);

// The shared simulation spans both views on each axis, bounded as in Fill.
int ScreenShape_UnionMargin(int a, int b, int native);

// Places the native view inside a wider picture on one axis. The picture is
// view + 2 * extra pixels; normally the view sits in the middle (returns extra). Near a
// level bound the picture slides so it shows level instead of black: the margin before
// the view is min(extra, distance from the camera to the bound), and the margin after it
// takes the rest. A level smaller than the picture is centred in it (black around).
// cam is the view's start, [lo, hi) the level's extent. Returns the margin before the
// view, in [0, 2 * extra].
int ScreenShape_PlaceMargin(int extra, int cam, int view, int lo, int hi);

// Docked HUD. The status bar is split at named column runs of the native 256 px view;
// the left group docks to the picture's left edge and the right group to its right edge,
// both `inset` pixels in; the centre group stays centred in the picture. Groups keep their
// pixel size.
enum {
  kHudGroup_Left,
  kHudGroup_Centre,
  kHudGroup_Right,
  kHudGroup_Count,
};
typedef struct HudGroupPlace {
  int x0, x1;   // source columns in the native view
  int shift;    // canvas offset, relative to the view
} HudGroupPlace;
typedef struct HudGroupSpec {
  int x0, x1;   // source columns in the native view
  int anchor;   // -1 left edge, 0 picture centre, +1 right edge
} HudGroupSpec;
// left_margin / right_margin: picture columns before and after the native view.
void ScreenShape_PlanHud(const HudGroupSpec *spec, int n, int left_margin, int right_margin, int inset,
                         HudGroupPlace *out);

// A native-frame piece (the title's logo and menus) centred in the picture: its offset
// from the native view on one axis, given the picture's margins before and after the
// view. The piece stays fully inside the picture for any margins >= 0.
int ScreenShape_CentreOffset(int before, int after);

// Parses "Fill" / "Original" (any case). Returns false when the text is neither.
bool ScreenShape_ParseMode(const char *s, ScreenShapeMode *out);

#endif  // SMW_SCREEN_SHAPE_H_
