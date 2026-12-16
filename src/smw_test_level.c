// Test aids for reaching boss rooms and castle scenes. Off unless set.
//
// SMW_TEST_LEVEL=N (hex level number, as Lunar Magic numbers them): the first level entered
// from the overworld (game mode 11) loads level N instead. C code only: run without the ROM cross-check
// (the ROM loads the map's level), then save a snapshot in the room for checked runs.
// SMW_TEST_CUTSCENE=N@F: at logic frame F, starts boss-end cutscene N (1-7: a castle or
// fortress falls; 8: the ending) as beating a boss does (RAM $13C6 = N, game mode 18).
// Both the C code and the ROM see it.
// SMW_TEST_LIST_LEVELS=1: at the first level load, prints every level's header mode, its
// special flags and the first sprites of its sprite list, then goes on.
#include "smw_test_level.h"

#include <stdio.h>
#include <stdlib.h>

#include "funcs.h"
#include "smw_rtl.h"
#include "variables.h"
#include "assets/smw_assets.h"

static void ListLevels(void) {
  LongPtr saved = ptr_sprite_list_data;
  for (int n = 0; n < 0x200; n++) {
    const uint8 *hdr = kLevelData_Layer1(n).ptr;
    if (!hdr)
      continue;
    uint8 mode = hdr[1] & 0x1f;
    ptr_sprite_list_data = (LongPtr){ .bank = kLmSpritePtrBankByte[n], .addr = kLoadLevel_SpriteDataPtrs[n] };
    const uint8 *s = GetSpriteListPtr();
    char ids[64];
    int len = 0;
    for (int i = 0; i < 8 && s[1 + i * 3] != 0xff; i++)
      len += snprintf(ids + len, sizeof(ids) - len, " %02x", s[1 + i * 3 + 2]);
    ids[len] = 0;
    fprintf(stderr, "level %03x screens=%d mode=%02x layer2_is_bg=%d sprites:%s\n", n, (hdr[0] & 0x1f) + 1, mode,
            kLevelData_Layer2_IsBg[n], ids);
  }
  ptr_sprite_list_data = saved;
}

uint16 SmwTest_LevelOverride(uint16 level) {
  static int listed;
  if (!listed && getenv("SMW_TEST_LIST_LEVELS"))
    listed = 1, ListLevels();
  static int used;
  const char *v = getenv("SMW_TEST_LEVEL");
  if (used || !v || misc_game_mode != 0x11)  // not the title's own level (loaded in game mode 03)
    return level;
  used = 1;
  uint16 n = (uint16)strtol(v, NULL, 16);
  fprintf(stderr, "test-level: level %03x replaced by %03x\n", level, n);
  return n;
}

void SmwTest_BeforeFrame(void) {
  static int n = -2, at;
  if (n == -2) {
    n = -1;
    const char *v = getenv("SMW_TEST_CUTSCENE");
    if (!v || sscanf(v, "%d@%d", &n, &at) != 2)
      n = -1;
  }
  if (n > 0 && snes_frame_counter == at) {
    misc_currently_active_boss_end_cutscene = (uint8)n;
    misc_game_mode = 0x18;
  }
}
