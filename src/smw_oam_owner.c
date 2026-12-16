#include "smw_oam_owner.h"
#include <stdio.h>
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
// Brackets nest: the player's draw holds Yoshi's (PlayerGFXRt_01EA70 draws the stray
// Yoshi). An entry an inner bracket claimed stays its owner's when the outer one ends.
enum { kMaxDepth = 4 };
typedef struct Bracket {
  uint8 oam[kOamBytes];
  uint8 size[128];
  int id;
} Bracket;
static Bracket g_stack[kMaxDepth];
static int g_depth, g_next_id;
static int g_claimed_by[128];  // id of the bracket that last assigned the entry

void OamOwner_Clear(void) {
  memset(g_owner, 0, sizeof(g_owner));
  memset(g_claimed_by, 0, sizeof(g_claimed_by));
  g_depth = 0;
}

void OamOwner_Begin(void) {
  if (g_depth == kMaxDepth)
    return;
  memcpy(g_stack[g_depth].oam, g_ram + 0x200, kOamBytes);
  memcpy(g_stack[g_depth].size, g_ram + kSizeBufOffset, 128);
  g_stack[g_depth].id = ++g_next_id;
  g_depth++;
}

static void EndWith(OamOwner owner) {
  if (g_depth == 0)
    return;
  const uint8 *oam = g_ram + 0x200, *size = g_ram + kSizeBufOffset;
  const Bracket *s = &g_stack[--g_depth];
  for (int i = 0; i < 128; i++) {
    if (memcmp(oam + i * 4, s->oam + i * 4, 4) == 0 && size[i] == s->size[i])
      continue;
    if (g_claimed_by[i] > s->id)
      continue;  // an inner bracket (begun after this one) owns it
    // SMW_PROBE_CLOBBER: an object overwrote a visible tile another object drew this frame
    // (OAM slots shared between sprite slots).
    static int probe = -1;
    if (probe < 0)
      probe = getenv("SMW_PROBE_CLOBBER") != NULL;
    if (probe && g_claimed_by[i] && s->oam[i * 4 + 1] != 0xf0)
      fprintf(stderr, "oam-clobber f=%d oam=%d was %d,%d now %d,%d slot=%d id=%02x\n", snes_frame_counter, i,
              g_owner[i].x, g_owner[i].y, owner.x, owner.y, spr_current_slotid, spr_spriteid[spr_current_slotid % 12]);
    g_owner[i] = owner;
    g_claimed_by[i] = s->id;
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
