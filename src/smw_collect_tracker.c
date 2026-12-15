// Collectibles tracker (spike): with Tracker on, the checklist's state goes to a
// second-screen companion as JSON lines, "[frame] {...}", appended to a log file the
// companion follows (SMW_COLLECT_TRACKER_LOG, default saves/smw-tracker.log). One line
// when the state changes, at most twice a second. Read-only: nothing comes back.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "smw_collect.h"
#include "smw_collect_draw.h"
#include "collect_layout.h"
#include "config.h"
#include "smw_rtl.h"
#include "variables.h"

// Level name bytes (Lunar Magic's name font) as text, for the companion's own font.
static char NameChar(uint8 b) {
  if (b < 0x1a) return (char)('A' + b);
  if (b >= 0x40 && b < 0x5a) return (char)('a' + b - 0x40);
  if (b >= 0x64 && b <= 0x6c) return (char)('1' + b - 0x64);
  if (b == 0x63) return '0';
  if (b == 0x5d) return '\'';
  return ' ';
}

static size_t LevelJson(char *p, size_t cap, int t) {
  uint8 name[kCollectNameTiles] = { 0 };
  char text[kCollectNameTiles + 1];
  SmwCollect_LevelName(t, name);
  int n = 0;
  for (int i = 0; i < kCollectNameTiles; i++)
    text[n++] = NameChar(name[i]);
  while (n > 0 && text[n - 1] == ' ')
    n--;
  text[n] = 0;
  const CollectLevelInfo *info = &g_collect_info[t];
  CollectMarks m = SmwCollect_MarksFor(t);
  char coins[kCollectLevelCoinsMax + 1];
  int slots = m.coins_total < 5 ? m.coins_total : 5;
  if (m.total_known) {
    for (int i = 0; i < slots; i++)
      coins[i] = (m.coins_done || (m.coin_mask >> i & 1)) ? '1' : '0';
  } else {
    slots = m.coins_any < 4 ? m.coins_any : 4;
    memset(coins, '1', (size_t)slots);
    coins[slots++] = '?';
  }
  coins[slots] = 0;
  // Marks: 0 the level has none, 1 missing, 2 done.
  int snprintf_n = snprintf(p, cap,
      "{\"t\":%d,\"name\":\"%s\",\"coins\":\"%s\",\"exit\":%d,\"secret\":%d,\"moon\":%d,\"oneup\":%d,\"perfect\":%d}",
      t, text, coins, info->has_normal_exit ? 1 + m.normal_done : 0, info->has_secret_exit ? 1 + m.secret_done : 0,
      info->has_moon ? 1 + m.moon_done : 0, info->has_hidden_1up ? 1 + m.hidden_1up_done : 0, m.perfect);
  return snprintf_n > 0 && (size_t)snprintf_n < cap ? (size_t)snprintf_n : 0;
}

void SmwCollect_TrackerTick(void) {
  if (!g_config.collect_tracker || g_collect_live_file < 0 || !g_collect_info_ready || snes_frame_counter % 30)
    return;
  static FILE *f;
  static char last[16384];
  static char line[16384];
  if (!f) {
    const char *path = getenv("SMW_COLLECT_TRACKER_LOG");
    f = fopen(path ? path : "saves/smw-tracker.log", "w");
    if (!f)
      return;
  }
  int items[kCollectTranslevels], count = SmwCollect_ChecklistItems(items);
  size_t n = (size_t)snprintf(line, sizeof(line), "{\"file\":%d,\"here\":%d,\"levels\":[", g_collect_live_file,
                              misc_game_mode == 0x0e ? g_collect_banner_level : ow_level_number_lo);
  for (int i = 0; i < count && n + 300 < sizeof(line); i++) {
    if (i)
      line[n++] = ',';
    n += LevelJson(line + n, sizeof(line) - n, items[i]);
  }
  n += (size_t)snprintf(line + n, sizeof(line) - n, "]}");
  if (!strcmp(line, last))
    return;
  memcpy(last, line, n + 1);
  fprintf(f, "[%d] %s\n", snes_frame_counter, line);
  fflush(f);
}
