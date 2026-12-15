#ifndef SMW_SMW_MOTION_H_
#define SMW_SMW_MOTION_H_

#include "motion_ppu.h"

// SMW's own objects for motion interpolation: which normal sprite (slot, sprite number,
// level load index) or the player drew each OAM tile, where it is in the level, and the
// camera. oam / high_oam: the OAM the step's render will draw.
void SmwMotion_Owners(MotionOwners *out, const uint16_t *oam, const uint8_t *high_oam);

#endif  // SMW_SMW_MOTION_H_
