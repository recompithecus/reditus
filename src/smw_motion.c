// SMW's own objects for motion interpolation (motion_ppu.h): which object drew each OAM
// tile, where that object is, and the camera.
//
// The screen shape's ownership module (smw_oam_owner.h) records, as the game draws, which
// object wrote each OAM entry and where that object was relative to the camera. Each
// tile's owner position comes from there. The live normal sprites (identity: slot, sprite
// number, level load index, so a slot reused by another sprite never blends into the one
// before it) and the player are also listed with an id: a tile whose owner sits exactly
// at one of them gets that id. Other owners (extended, minor extended, cluster, bounce,
// score and smoke sprites) have a position but no id.
#include "smw_motion.h"

#include "smw_oam_owner.h"
#include "smw_rtl.h"
#include "variables.h"

enum { kPlayerId = 0xffffffffu };

static void AddOwner(MotionOwners *out, uint32 id, int x, int y) {
  if (out->count < kMotionMaxOwners)
    out->owner[out->count++] = (MotionOwner){ .id = id, .x = (int16)x, .y = (int16)y };
}

void SmwMotion_Owners(MotionOwners *out, const uint16_t *oam, const uint8_t *high_oam) {
  (void)oam, (void)high_oam;
  out->count = 0;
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
  for (int e = 0; e < 128; e++) {
    const OamOwner *oo = OamOwner_Get(e);
    out->of_entry[e] = -1;
    out->has_pos[e] = oo->valid;
    out->pos_x[e] = oo->x;
    out->pos_y[e] = oo->y;
    if (!oo->valid)
      continue;
    for (int o = 0; o < out->count; o++) {
      if ((int16)(out->owner[o].x - cam_x) == oo->x && (int16)(out->owner[o].y - cam_y) == oo->y) {
        out->of_entry[e] = (int8_t)o;
        break;
      }
    }
  }
}
