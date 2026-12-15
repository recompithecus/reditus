// SMW's sprite slots for motion interpolation (motion_ppu.h). A normal sprite's tiles
// start at OAM entry 64 + oamindex / 4 and run up to the next sprite's first entry (at most
// 8), as the screen shape's sprite hints read them. The sprite's identity is its slot, its
// sprite number and its level load index, so a slot reused by another sprite never blends
// into the one before it.
#include "smw_motion.h"

#include "smw_rtl.h"
#include "variables.h"

void SmwMotion_Owners(MotionOwners *out) {
  out->count = 0;
  for (int e = 0; e < 128; e++)
    out->of_entry[e] = -1;
  out->cam_x = (int16)mirror_current_layer1_xpos;
  out->cam_y = (int16)mirror_current_layer1_ypos;
  int starts[12], slots[12], n = 0;
  for (int k = 0; k < 12; k++) {
    if (spr_current_status[k] == 0)
      continue;
    int s = 64 + (spr_oamindex[k] >> 2), j = n++;
    while (j > 0 && starts[j - 1] > s) {
      starts[j] = starts[j - 1];
      slots[j] = slots[j - 1];
      j--;
    }
    starts[j] = s;
    slots[j] = k;
  }
  for (int i = 0; i < n && out->count < kMotionMaxOwners; i++) {
    int k = slots[i];
    int end = starts[i] + 8 < 128 ? starts[i] + 8 : 128;
    if (i + 1 < n && starts[i + 1] < end)
      end = starts[i + 1];
    int o = out->count++;
    out->owner[o] = (MotionOwner){
      .id = (1u + k) | (uint32)spr_spriteid[k] << 8 | (uint32)spr_load_status_table_index[k] << 16,
      .x = (int16)GetSprXPos(k),
      .y = (int16)GetSprYPos(k),
    };
    for (int e = starts[i]; e < end; e++)
      out->of_entry[e] = (int8_t)o;
  }
}
