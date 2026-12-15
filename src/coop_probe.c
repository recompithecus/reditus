#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "coop.h"
#include "funcs.h"
#include "variables.h"

// Like SMW_TEST_WARP: stage a reproducible *world* contact. Do not assign
// inventory, rider, collision result, exit or save bytes from a test.
static void Place(uint8 id, int x, int y) {
  uint8 k = FindFreeNormalSpriteSlot_HighPriority();
  if (k >= 12) {
    fprintf(stderr, "pair fixture: no free sprite slot\n");
    return;
  }
  spr_spriteid[k] = id;
  spr_current_status[k] = 1;
  SetSprXPos(k, x);
  SetSprYPos(k, y);
  InitializeNormalSpriteRAMTables(k);
  fprintf(stderr, "pair fixture: sprite=%02x slot=%u at %d,%d\n", id, k, x, y);
}

void Coop_Probe(unsigned tick, int x, int y, int power, int reserve, int riding) {
  static const char *fixture;
  static bool armed;
  if (!armed) {
    fixture = getenv("SMW_TEST_COOP");
    armed = true;
  }
  if (!fixture) return;
  if (tick % 10 == 1)
    fprintf(stderr, "pair state %u power=%d:%d reserve=%d:%d mount=%d:%d midpoint=%d locks=%d\n",
            tick, player_current_power_up, power, player_current_item_box, reserve,
            player_riding_yoshi_flag, riding, flag_got_midpoint, flag_sprites_locked);
  if (!strcmp(fixture, "power")) {
    if (tick == 8 || tick == 80) Place(0x74, x, y + 16);
  } else if (!strcmp(fixture, "mount")) {
    if (tick == 8) Place(0x35, x, y + 16);
  } else if (!strcmp(fixture, "goal")) {
    if (tick == 8) Place(0x4a, x, y + 16);
  }
}
