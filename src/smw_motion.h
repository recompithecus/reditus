#ifndef SMW_SMW_MOTION_H_
#define SMW_SMW_MOTION_H_

#include "motion_ppu.h"

// SMW's own sprite data for motion interpolation: which normal sprite (slot, sprite
// number, level load index) drew each OAM entry, where it is in the level, and the camera.
void SmwMotion_Owners(MotionOwners *out);

#endif  // SMW_SMW_MOTION_H_
