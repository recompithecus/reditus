#include "smw_oam_owner.h"
#include "smw_screen_shape.h"

#include <stdlib.h>
#include <string.h>

#include "funcs.h"
#include "smw_rtl.h"
#include "variables.h"

enum {
  kOamBytes = 0x200,       // $0200: 128 entries of X, Y, tile, flags
  kSizeBufOffset = 0x420,  // $0420: per-entry size and X high bit, before compression
};

static OamOwner g_owner[128];
static uint8 g_before_oam[kOamBytes];
static uint8 g_before_size[128];

void OamOwner_Clear(void) {
  memset(g_owner, 0, sizeof(g_owner));
}

void OamOwner_Begin(void) {
  memcpy(g_before_oam, g_ram + 0x200, kOamBytes);
  memcpy(g_before_size, g_ram + kSizeBufOffset, 128);
}

static void EndWith(OamOwner owner) {
  const uint8 *oam = g_ram + 0x200, *size = g_ram + kSizeBufOffset;
  for (int i = 0; i < 128; i++) {
    if (memcmp(oam + i * 4, g_before_oam + i * 4, 4) == 0 && size[i] == g_before_size[i])
      continue;
    g_owner[i] = owner;
  }
}

void OamOwner_End(int x, int y) {
  EndWith((OamOwner){ true, (int16)x, (int16)y });
}

// The value v + 256 * n nearest to `near`.
static int NearestWrap256(int v, int near) {
  int d = (v - near) & 255;
  return near + (d >= 128 ? d - 256 : d);
}

void OamOwner_EndNearObjects(uint8 xlo, uint8 ylo) {
  uint16 cx = mirror_current_layer1_xpos, cy = mirror_current_layer1_ypos;
  int rx = (uint8)(xlo - cx), ry = (uint8)(ylo - cy);  // what the game drew from
  int best = 1 << 30, bx = rx, by = ry;
  for (int k = -1; k < 12; k++) {
    if (k >= 0 && !spr_current_status[k])
      continue;
    int ox = (int16)((k < 0 ? player_xpos : GetSprXPos(k)) - cx);
    int oy = (int16)((k < 0 ? player_ypos : GetSprYPos(k)) - cy);
    int x = NearestWrap256(rx, ox), y = NearestWrap256(ry, oy);
    int cost = abs(x - ox) + abs(y - oy);
    // A wrap outside the picture cannot be seen; an object 512 px away lines up exactly.
    if (x < -SmwSpriteMarginLeft() - 16 || x >= 256 + SmwSpriteMarginRight())
      cost += 4096;
    if (cost < best)
      best = cost, bx = x, by = y;
  }
  EndWith((OamOwner){ true, (int16)bx, (int16)by });
}

void OamOwner_EndAt(uint16 x, uint16 y) {
  OamOwner_End((int16)(x - mirror_current_layer1_xpos), (int16)(y - mirror_current_layer1_ypos));
}

const OamOwner *OamOwner_Get(int i) {
  return &g_owner[i & 127];
}
