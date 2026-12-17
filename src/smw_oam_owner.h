// Which game object wrote each OAM entry this frame, and where that object is.
//
// OAM holds the low 8 bits of a tile's X and Y relative to the camera and a high X bit
// the game sets for any X outside 0..255. On a wide picture several wraps of one OAM X
// are on screen (a 537 px canvas has two places for X and X - 512). The game knows each tile's owner while it draws, so the draw loops bracket
// each object with OamOwner_Begin / OamOwner_End; the entries that changed in between
// belong to that object. The screen shape decodes each tile against its owner's real
// position, so every tile is drawn once, where its owner is.
#ifndef SMW_OAM_OWNER_H_
#define SMW_OAM_OWNER_H_

#include "types.h"

typedef struct OamOwner {
  bool valid;
  int16 x, y;  // the owner's position relative to the camera the game drew it with
} OamOwner;

// The game cleared OAM (ResetSpritesFunc): no entry has an owner.
void OamOwner_Clear(void);
// Before an object draws: remember OAM as it is.
void OamOwner_Begin(void);
// After it drew: entries that changed belong to an object at (x, y) relative to the camera.
void OamOwner_End(int x, int y);
// The same, with the owner's level position (relative to layer 1's camera).
void OamOwner_EndAt(uint16 x, uint16 y);
// Smoke sprites keep only the low bytes of their position. The owner is placed at the
// 256 px wrap of (xlo, ylo) inside the picture nearest to the player or a live normal
// sprite: smoke appears where something was hit, turned or landed.
void OamOwner_EndNearObjects(uint8 xlo, uint8 ylo);
// Owner of OAM entry i (0..127) in the last frame the game ran.
const OamOwner *OamOwner_Get(int i);

#endif  // SMW_OAM_OWNER_H_
