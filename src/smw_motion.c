// SMW's own objects for motion interpolation (motion_ppu.h): which object drew each OAM
// tile, where that object is in the level, and the camera.
//
// The objects are the live normal sprites (identity: slot, sprite number, level load
// index, so a slot reused by another sprite never blends into the one before it) and the
// player. Each visible OAM tile goes to the nearest object, matched by position as the
// screen shape decodes tiles (OAM holds the low 8 bits of X and Y against the camera, plus
// a high X bit): the value nearest the object, with an agreeing high bit. Unlike the screen
// shape's hints, which only need some nearby sprite, a tile here must sit within
// kOwnerReach of its object, and the player is a candidate, so the player's tiles never
// move with a sprite beside him.
//
// Only OAM entries 64-127 ($0300, where the player and normal sprites draw) can have an
// owner. Entries 0-63 ($0200) belong to score, extended, minor extended, smoke, bounce
// and cluster sprites (their OAM index tables): those have no owner and move by their own
// OAM motion, so a score popup never follows the player.
#include "smw_motion.h"

#include <stdlib.h>

#include "smw_rtl.h"
#include "variables.h"

enum {
  kOwnerReach = 48,            // px from an object's position to its tile's corner, per axis
  kPlayerId = 0xffffffffu,
};

static int WrapDiff(int d, int period) {
  d %= period;
  if (d < -period / 2) d += period;
  if (d >= period / 2) d -= period;
  return d;
}

static void AddOwner(MotionOwners *out, uint32 id, int x, int y) {
  if (out->count < kMotionMaxOwners)
    out->owner[out->count++] = (MotionOwner){ .id = id, .x = (int16)x, .y = (int16)y };
}

void SmwMotion_Owners(MotionOwners *out, const uint16_t *oam, const uint8_t *high_oam) {
  out->count = 0;
  for (int e = 0; e < 128; e++)
    out->of_entry[e] = -1;
  int cam_x = (int16)mirror_current_layer1_xpos, cam_y = (int16)mirror_current_layer1_ypos;
  out->cam_x = (int16)cam_x;
  out->cam_y = (int16)cam_y;
  for (int k = 0; k < 12; k++) {
    if (spr_current_status[k] == 0)
      continue;
    AddOwner(out, (1u + k) | (uint32)spr_spriteid[k] << 8 | (uint32)spr_load_status_table_index[k] << 16,
             (int16)GetSprXPos(k), (int16)GetSprYPos(k));
  }
  AddOwner(out, kPlayerId, (int16)player_xpos, (int16)player_ypos);
  for (int e = 64; e < 128; e++) {
    int y8 = oam[e * 2] >> 8;
    if (y8 == 0xf0)
      continue;
    int x8 = oam[e * 2] & 0xff;
    int hi = (high_oam[e >> 2] >> ((e & 3) * 2)) & 1;
    int best = -1, best_cost = 1 << 30;
    for (int o = 0; o < out->count; o++) {
      int rx = out->owner[o].x - cam_x, ry = out->owner[o].y - cam_y;
      int x = rx + WrapDiff(x8 - rx, 256), y = ry + WrapDiff(y8 - ry, 256);
      if (abs(x - rx) >= kOwnerReach || abs(y - ry) >= kOwnerReach)
        continue;
      if (x >= -256 && x < 512 && hi != (x < 0 || x >= 256))
        continue;  // a different object 256 px away
      int cost = abs(x - rx) + abs(y - ry);
      if (cost < best_cost)
        best_cost = cost, best = o;
    }
    out->of_entry[e] = (int8_t)best;
  }
}
