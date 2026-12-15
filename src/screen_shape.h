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

// Parses "Fill" / "Original" (any case). Returns false when the text is neither.
bool ScreenShape_ParseMode(const char *s, ScreenShapeMode *out);

#endif  // SMW_SCREEN_SHAPE_H_
