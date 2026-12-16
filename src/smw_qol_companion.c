// Companion port for SMW (CompanionPort, CompanionWrites): the game side of
// companion_port.c. Off by default; read-only until a client asks for writes and
// CompanionWrites is On.
//
// Addresses are the SNES bus: WRAM $7E0000-$7FFFFF, the cartridge RAM (SRAM) from $700000.
// "state" gives the game mode, the overworld level, the save file, lives, coins, power-up
// and the exits found against the total (the collectibles' count, SmwCollect_ExitTotals).
// Writes go to WRAM only. Before the first unlock of a session the saves (.srm, .collect,
// .qol) are copied to saves/companion-backup/<time>/; every write is logged to
// saves/companion-writes.log; writes are applied between frames and recorded in the replay
// log (SmwQol_ApplyRecorded), so the ROM cross-check runs both sides from the same RAM.
//
// Socket: $XDG_RUNTIME_DIR/reditus/<title>.sock when XDG_RUNTIME_DIR is set, else
// saves/<title>-companion.sock. TCP with pairing is the next step (docs/companion-port.md).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include "smw_qol.h"
#include "companion_port.h"
#include "common_rtl.h"
#include "smw_collect.h"
#include "smw_settings.h"
#include "variables.h"

enum {
  kWramBase = 0x7e0000, kWramSize = 0x20000,
  kSramBase = 0x700000,
};

static char g_title[32];
static bool g_backed_up;

static bool ReadMem(uint32_t addr, uint8_t *dst, uint32_t len) {
  if (addr >= kWramBase && addr + len <= kWramBase + kWramSize) {
    memcpy(dst, g_ram + (addr - kWramBase), len);
    return true;
  }
  if (addr >= kSramBase && addr + len <= kSramBase + (uint32_t)g_sram_size) {
    memcpy(dst, g_sram + (addr - kSramBase), len);
    return true;
  }
  return false;
}

static void State(char *buf, size_t cap) {
  int found = 0, total = 0;
  SmwCollect_ExitTotals(&found, &total);
  snprintf(buf, cap,
           "\"mode\":%d,\"level\":%d,\"file\":%d,\"lives\":%d,\"coins\":%d,\"power\":%d,\"exits\":{\"found\":%d,\"total\":%d}",
           misc_game_mode, ow_level_number_lo, misc_current_save_file, player_current_life_count + 1,
           player_current_coin_count, player_current_power_up, found, total);
}

static bool CopyFile(const char *from, const char *to) {
  FILE *a = fopen(from, "rb");
  if (!a)
    return true;  // nothing to back up
  FILE *b = fopen(to, "wb");
  bool ok = b != NULL;
  char buf[4096];
  size_t n;
  while (ok && (n = fread(buf, 1, sizeof(buf), a)) > 0)
    ok = fwrite(buf, 1, n, b) == n;
  fclose(a);
  if (b)
    ok &= fclose(b) == 0;
  return ok;
}

static bool UnlockWrites(char *why, size_t cap) {
  if (g_backed_up)
    return true;
  char dir[96], from[96], to[160];
  snprintf(dir, sizeof(dir), "saves/companion-backup");
  mkdir(dir, 0700);
  snprintf(dir, sizeof(dir), "saves/companion-backup/%lld", (long long)time(NULL));
  if (mkdir(dir, 0700) != 0) {
    snprintf(why, cap, "backup_failed");
    return false;
  }
  static const char *const kExt[] = { "srm", "collect", "qol" };
  for (int i = 0; i < 3; i++) {
    snprintf(from, sizeof(from), "saves/%s.%s", g_title, kExt[i]);
    snprintf(to, sizeof(to), "%s/%s.%s", dir, g_title, kExt[i]);
    if (!CopyFile(from, to)) {
      snprintf(why, cap, "backup_failed");
      return false;
    }
  }
  g_backed_up = true;
  fprintf(stderr, "companion: writes unlocked; saves backed up to %s\n", dir);
  return true;
}

static bool WriteMem(uint32_t addr, const uint8_t *src, uint32_t len) {
  if (addr < kWramBase || addr + len > kWramBase + kWramSize)
    return false;
  memcpy(g_ram + (addr - kWramBase), src, len);
  FILE *f = fopen("saves/companion-writes.log", "a");
  if (f) {
    fprintf(f, "%lld frame %d $%06X", (long long)time(NULL), snes_frame_counter, addr);
    for (uint32_t i = 0; i < len; i++)
      fprintf(f, " %02X", src[i]);
    fprintf(f, "\n");
    fclose(f);
  }
  return true;
}

static size_t SettingsList(char *out, size_t cap) { return Settings_SchemaJson(out, cap); }
static size_t SettingsGet(const char *key, char *out, size_t cap) { return Settings_ValuesJson(key, out, cap); }
static bool SettingsSet(const char *key, const char *value, const char **why) {
  return Settings_SetText(key, value, kSettingSource_Port, why);
}

// Every settings change, from any source, as a "settings" event to subscribed clients.
static void PublishSetting(const SettingEvent *e, void *ctx) {
  char json[512];
  if (Settings_EventJson(e, json, sizeof(json)))
    CompanionPort_Publish("settings", json);
}

void SmwQolCompanion_Start(const char *title) {
  snprintf(g_title, sizeof(g_title), "%s", title);
  static char game_json[128];
  snprintf(game_json, sizeof(game_json), "{\"title\":\"%s\",\"wram\":%d,\"sram\":%d,\"sram_size\":%d}", g_title,
           kWramBase, kSramBase, g_sram_size);
  CompanionGame g = { &ReadMem, &State, &UnlockWrites, &WriteMem, &SettingsList, &SettingsGet, &SettingsSet,
                      game_json, g_qol.companion_writes, g_qol.companion_settings };
  char path[200];
  const char *rt = getenv("XDG_RUNTIME_DIR");
  if (rt && rt[0] == '/') {
    snprintf(path, sizeof(path), "%s/reditus", rt);
    mkdir(path, 0700);
    snprintf(path, sizeof(path), "%s/reditus/%s.sock", rt, g_title);
  } else {
    snprintf(path, sizeof(path), "saves/%s-companion.sock", g_title);
  }
  if (CompanionPort_Start(&g, path)) {
    SmwCollect_SetTrackerPublisher(&CompanionPort_Publish);  // the tracker is a client of the port
    Settings_Subscribe(&PublishSetting, NULL);
  }
}

static void Between(void *ctx) {
  CompanionPort_Between((uint32_t)snes_frame_counter);
}

void SmwQolCompanion_BeforeFrame(void) {
  if (CompanionPort_Pending())
    SmwQol_ApplyRecorded(&Between, NULL);
}
