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
  static bool staged;
  if (tick == 9 && !staged && (!strcmp(fixture, "door") || !strcmp(fixture, "midway")) &&
      !(misc_level_layout_flags & 1) && x < 256 && y < 400) {
    const uint16 *screens = GetLayerLayoutPtr(0, misc_level_mode_setting);
    if (!screens) return;
    unsigned idx = screens[0] + ((y + 24) >> 4) * 16 + ((x + 8) >> 4);
    if (idx >= 0x10000 || idx < 0xc800) return;
    staged = true;
    if (!strcmp(fixture, "door")) {
      // Borrow this level's real side-pipe exit for an Up-input test.
      misc_subscreen_exit_entrance_number_lo[0] = misc_subscreen_exit_entrance_number_lo[2];
      misc_subscreen_exit_properties[0] = misc_subscreen_exit_properties[2];
      g_ram[idx] = 0x20;
      g_ram[0x10000 + idx] = 0;
    } else {
      g_ram[idx] = 0x38;
      g_ram[0x10000 + idx] = 0;
    }
    fprintf(stderr, "fixture tile=%x at %x exit=%d\n", g_ram[idx], idx, misc_subscreen_exit_entrance_number_lo[0]);
  }
  if (!strcmp(fixture, "power")) {
    if (tick == 8 || tick == 80) Place(0x74, x, y + 16);
  } else if (!strcmp(fixture, "mount")) {
    if (tick == 8) Place(0x35, x, y - 8);
    if (tick % 10 == 1)
      for (int k = 0; k < 12; ++k)
        if (spr_spriteid[k] == 0x35)
          fprintf(stderr, "mount %u xy=%d,%d actor=%d,%d status=%d kind=%d carry=%d\n", tick,
                  GetSprXPos(k), GetSprYPos(k), x, y, spr_current_status[k], spr_table00c2[k], yoshi_carry_over_levels_flag);
  } else if (!strcmp(fixture, "goal")) {
    if (tick == 8) Place(0x4a, x, y + 16);
  }
}
