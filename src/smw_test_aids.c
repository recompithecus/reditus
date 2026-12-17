// Test aids that need the game's own routines. Off unless their variable is set.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "funcs.h"
#include "smw_rtl.h"
#include "variables.h"

// SMW_TEST_SPAWN=F:ID:X:Y[,...] spawns normal sprite ID (hex) at level X, Y at frame F,
// as the level loader would (status 1, init on its first frame).
void SmwTestAids_BeforeFrame(int frame) {
  const char *spec = getenv("SMW_TEST_SPAWN");
  for (const char *w = spec; w && *w; w = strchr(w, ',') ? strchr(w, ',') + 1 : "") {
    int f, id, x, y;
    if (sscanf(w, "%d:%x:%d:%d", &f, &id, &x, &y) != 4 || f != frame)
      continue;
    uint8 k = FindFreeNormalSpriteSlot_HighPriority();
    if (k & 0x80)
      continue;
    spr_current_status[k] = 1;
    spr_spriteid[k] = (uint8)id;
    SetSprXYPos(k, (uint16)x, (uint16)y);
    InitializeNormalSpriteRAMTables(k);
    fprintf(stderr, "test-spawn f=%d slot=%d id=%02x at %d,%d\n", frame, k, id, x, y);
  }
}
