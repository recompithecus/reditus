#ifndef SNES_PPU_MODE7_H_
#define SNES_PPU_MODE7_H_

#include <stdbool.h>
#include <stdint.h>

#include "ppu.h"

void PpuDrawMode7Spans(Ppu *ppu, uint y, bool sub, PpuZbufType z, const int16_t *edges, int nr, int bits);

#endif  // SNES_PPU_MODE7_H_
