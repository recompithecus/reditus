// Mode 7 background lines, moved out of ppu.c unchanged.
#include "ppu_mode7.h"

#include "ppu.h"

// The start of the mosaic block holding line or column v. The PPU's table covers the native
// picture; a wide picture's margin lines and columns (v < 0 or past the table) continue
// the same blocks.
static int MosaicStart(const Ppu *ppu, int v) {
  if (v >= 0 && v < (int)sizeof(ppu->mosaicModulo))
    return ppu->mosaicModulo[v];
  int m = PPU_mosaicSize(ppu), r = v % m;
  return v - (r < 0 ? r + m : r);
}

// Draws one Mode 7 line into the BG buffer over the window spans edges[i]..edges[i + 1]
// that `bits` does not mask. Assumes it's drawn on an empty backdrop. On a wide picture y
// and the span edges reach past the native 1..224 and 0..255 (margin lines are passed as
// negative or large y); the affine map is linear, so the plane simply continues there.
void PpuDrawMode7Spans(Ppu *ppu, uint y, bool sub, PpuZbufType z, const int16_t *edges, int nr, int bits) {
  // expand 13-bit values to signed values
  int hScroll = ((int16_t)(ppu->m7matrix[6] << 3)) >> 3;
  int vScroll = ((int16_t)(ppu->m7matrix[7] << 3)) >> 3;
  int xCenter = ((int16_t)(ppu->m7matrix[4] << 3)) >> 3;
  int yCenter = ((int16_t)(ppu->m7matrix[5] << 3)) >> 3;
  int clippedH = hScroll - xCenter;
  int clippedV = vScroll - yCenter;
  clippedH = (clippedH & 0x2000) ? (clippedH | ~1023) : (clippedH & 1023);
  clippedV = (clippedV & 0x2000) ? (clippedV | ~1023) : (clippedV & 1023);
  uint8 mosaic_enabled = PPU_mosaicEnabled(ppu, 0);
  if (mosaic_enabled)
    y = (uint)MosaicStart(ppu, (int)y);
  uint32 ry = PPU_m7yFlip(ppu) ? 255 - y : y;
  uint32 m7startX = (ppu->m7matrix[0] * clippedH & ~63) + (ppu->m7matrix[1] * ry & ~63) +
    (ppu->m7matrix[1] * clippedV & ~63) + (xCenter << 8);
  uint32 m7startY = (ppu->m7matrix[2] * clippedH & ~63) + (ppu->m7matrix[3] * ry & ~63) +
    (ppu->m7matrix[3] * clippedV & ~63) + (yCenter << 8);
  for (size_t windex = 0; windex < nr; windex++) {
    if (bits & (1 << windex))
      continue;  // layer is disabled for this window part
    int x = edges[windex], x2 = edges[windex + 1], tile;
    PpuZbufType *dstz = ppu->bgBuffers[sub].data + x + ppu->bufOffset;
    PpuZbufType *dstz_end = ppu->bgBuffers[sub].data + x2 + ppu->bufOffset;
    uint32 rx = PPU_m7xFlip(ppu) ? 255 - x : x;
    uint32 xpos = m7startX + ppu->m7matrix[0] * rx;
    uint32 ypos = m7startY + ppu->m7matrix[2] * rx;
    uint32 dx = PPU_m7xFlip(ppu) ? -ppu->m7matrix[0] : ppu->m7matrix[0];
    uint32 dy = PPU_m7xFlip(ppu) ? -ppu->m7matrix[2] : ppu->m7matrix[2];
    uint32 outside_value = PPU_m7largeField(ppu) ? 0x3ffff : 0xffffffff;
    bool char_fill = PPU_m7charFill(ppu);
    if (mosaic_enabled) {
      int w = PPU_mosaicSize(ppu) - (x - MosaicStart(ppu, x));
      do {
        w = IntMin(w, dstz_end - dstz);
        if ((uint32)(xpos | ypos) > outside_value) {
          if (!char_fill)
            continue;
          tile = 0;
        } else {
          tile = ppu->vram[(ypos >> 11 & 0x7f) * 128 + (xpos >> 11 & 0x7f)] & 0xff;
        }
        uint8 pixel = ppu->vram[tile * 64 + (ypos >> 8 & 7) * 8 + (xpos >> 8 & 7)] >> 8;
        if (pixel) {
          int i = 0;
          do dstz[i] = pixel + z; while (++i != w);
        }
      } while (xpos += dx * w, ypos += dy * w, dstz += w, w = PPU_mosaicSize(ppu), dstz_end - dstz != 0);
    } else {
      do {
        if ((uint32)(xpos | ypos) > outside_value) {
          if (!char_fill)
            continue;
          tile = 0;
        } else {
          tile = ppu->vram[(ypos >> 11 & 0x7f) * 128 + (xpos >> 11 & 0x7f)] & 0xff;
        }
        uint8 pixel = ppu->vram[tile * 64 + (ypos >> 8 & 7) * 8 + (xpos >> 8 & 7)] >> 8;
        if (pixel)
          dstz[0] = pixel + z;
      } while (xpos += dx, ypos += dy, ++dstz != dstz_end);
    }
  }
}

