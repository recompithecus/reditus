// Achievements (Achievements, AchievementSet): RetroAchievements' own condition format,
// evaluated locally by the rcheevos runtime (third_party/rcheevos, MIT) against the
// memory map RetroAchievements uses for the SNES: $000000-$01FFFF is WRAM ($7E0000-
// $7FFFFF), $020000 on is the cartridge RAM (SRAM). So a set file of RetroAchievements'
// game data (the "PatchData" response, as RetroArch caches it) for this hack or for SMW
// loads and runs unchanged (AchievementSet = its path), next to our own set (kLocalSet
// below, the same format).
//
// Unlocks are per save file, in the sidecar ("unlock ID"), with a toast. They are checked
// only while a file is played (from the file select or Continue on), and the runtime
// starts over when a file is chosen, so loading a save never counts as reaching it.
//
// No network, no account, no submission: unlocking on RetroAchievements would act in the
// player's name. EXTENSION POINT: g_qol_achievement_submit (NULL here) is where a
// client with the player's own login would hand an unlock on; nothing sets it.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "smw_qol.h"
#include "common_rtl.h"
#include "rc_runtime.h"
#include "rc_api_runtime.h"
#include "variables.h"

void (*g_qol_achievement_submit)(uint32 id, bool hardcore);

// Our own achievements, in RetroAchievements' game data format. IDs 900000+ stay clear of
// RetroAchievements' own. Addresses: $0100 game mode, $1420 dragon coins this level,
// $1490 star power, $187A riding Yoshi, $0019 power-up, $1F2E exits found.
static const char kLocalSet[] =
  "{\"Success\":true,\"PatchData\":{\"ID\":0,\"Title\":\"reditus local set\",\"ConsoleID\":3,"
  "\"Achievements\":["
  "{\"ID\":900001,\"Title\":\"First Exit\",\"Description\":\"Find your first exit\",\"Flags\":3,\"Points\":5,"
  "\"MemAddr\":\"d0xH001f2e=0_0xH001f2e=1\",\"Author\":\"reditus\",\"BadgeName\":\"0\",\"Created\":0,\"Modified\":0},"
  "{\"ID\":900002,\"Title\":\"Ten Exits\",\"Description\":\"Find ten exits\",\"Flags\":3,\"Points\":10,"
  "\"MemAddr\":\"d0xH001f2e=9_0xH001f2e=10\",\"Author\":\"reditus\",\"BadgeName\":\"0\",\"Created\":0,\"Modified\":0},"
  "{\"ID\":900003,\"Title\":\"Every Exit\",\"Description\":\"Find all 59 exits\",\"Flags\":3,\"Points\":50,"
  "\"MemAddr\":\"d0xH001f2e=58_0xH001f2e=59\",\"Author\":\"reditus\",\"BadgeName\":\"0\",\"Created\":0,\"Modified\":0},"
  "{\"ID\":900004,\"Title\":\"Dragon Hoard\",\"Description\":\"Take five dragon coins in one level\",\"Flags\":3,"
  "\"Points\":10,\"MemAddr\":\"0xH000100=20_d0xH001420=4_0xH001420=5\",\"Author\":\"reditus\",\"BadgeName\":\"0\","
  "\"Created\":0,\"Modified\":0},"
  "{\"ID\":900005,\"Title\":\"Dino Rider\",\"Description\":\"Ride Yoshi\",\"Flags\":3,\"Points\":5,"
  "\"MemAddr\":\"0xH000100=20_d0xH00187a=0_0xH00187a!=0\",\"Author\":\"reditus\",\"BadgeName\":\"0\",\"Created\":0,"
  "\"Modified\":0},"
  "{\"ID\":900006,\"Title\":\"Starman\",\"Description\":\"Get star power\",\"Flags\":3,\"Points\":5,"
  "\"MemAddr\":\"0xH000100=20_d0xH001490=0_0xH001490>0\",\"Author\":\"reditus\",\"BadgeName\":\"0\",\"Created\":0,"
  "\"Modified\":0},"
  "{\"ID\":900007,\"Title\":\"Caped\",\"Description\":\"Get the cape\",\"Flags\":3,\"Points\":5,"
  "\"MemAddr\":\"0xH000100=20_d0xH000019!=2_0xH000019=2\",\"Author\":\"reditus\",\"BadgeName\":\"0\",\"Created\":0,"
  "\"Modified\":0}"
  "],\"Leaderboards\":[]}}";

enum { kMaxAchievements = 512, kSettleFrames = 2 };

typedef struct Achievement {
  uint32 id;
  char title[64];
} Achievement;

static rc_runtime_t g_runtime;
static Achievement g_list[kMaxAchievements];
static char *g_defs[kMaxAchievements];
static int g_count;
static bool g_ready;
static int g_file = -1, g_settle;

static void AddSet(const char *json, const char *name) {
  rc_api_fetch_game_data_response_t r;
  int rc = rc_api_process_fetch_game_data_response(&r, json);
  if (rc != RC_OK) {
    fprintf(stderr, "qol: achievements: %s is not RetroAchievements game data (%d)\n", name, rc);
    rc_api_destroy_fetch_game_data_response(&r);
    return;
  }
  for (uint32 i = 0; i < r.num_achievements && g_count < kMaxAchievements; i++) {
    const rc_api_achievement_definition_t *a = &r.achievements[i];
    Achievement *e = &g_list[g_count];
    e->id = a->id;
    snprintf(e->title, sizeof(e->title), "%s", a->title ? a->title : "");
    g_defs[g_count] = strdup(a->definition);
    g_count++;
  }
  fprintf(stderr, "qol: achievements: %u from %s (\"%s\", console %u)\n", r.num_achievements, name,
          r.title ? r.title : "", r.console_id);
  rc_api_destroy_fetch_game_data_response(&r);
}

static void Init(void) {
  if (g_ready)
    return;
  g_ready = true;
  rc_runtime_init(&g_runtime);
  AddSet(kLocalSet, "the local set");
  if (g_qol.achievement_set[0]) {
    FILE *f = fopen(g_qol.achievement_set, "rb");
    if (!f) {
      fprintf(stderr, "qol: achievements: cannot open %s\n", g_qol.achievement_set);
      return;
    }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = n > 0 && n < (8 << 20) ? malloc((size_t)n + 1) : NULL;
    if (buf && fread(buf, 1, (size_t)n, f) == (size_t)n) {
      buf[n] = 0;
      AddSet(buf, g_qol.achievement_set);
    }
    free(buf);
    fclose(f);
  }
}

static bool Unlocked(int file, uint32 id) {
  const QolFileState *s = &g_qol_save.file[file];
  for (int i = 0; i < s->unlocks; i++)
    if (s->unlock_id[i] == id)
      return true;
  return false;
}

// The runtime holds the achievements this file has not unlocked, from a clean start.
static void Activate(int file) {
  rc_runtime_destroy(&g_runtime);
  rc_runtime_init(&g_runtime);
  for (int i = 0; i < g_count; i++) {
    if (Unlocked(file, g_list[i].id))
      continue;
    int rc = rc_runtime_activate_achievement(&g_runtime, g_list[i].id, g_defs[i], NULL, 0);
    if (rc != RC_OK)
      fprintf(stderr, "qol: achievements: %u \"%s\" does not parse (%d)\n", g_list[i].id, g_list[i].title, rc);
  }
  g_settle = kSettleFrames;
}

void SmwQolAchievements_OnFileChosen(uint8 file, bool has_save) {
  if (file >= kQolFiles)
    return;
  Init();
  if (!has_save)
    g_qol_save.file[file].unlocks = 0;  // a new game: an old record there is stale
  g_file = file;
  Activate(file);
}

// RetroAchievements' SNES map: WRAM, then the cartridge RAM. Little-endian.
static uint32_t Peek(uint32_t address, uint32_t num_bytes, void *ud) {
  uint32_t v = 0;
  for (uint32_t i = 0; i < num_bytes; i++) {
    uint32_t a = address + i;
    uint8 b = a < 0x20000 ? g_ram[a] : (a - 0x20000 < (uint32_t)g_sram_size ? g_sram[a - 0x20000] : 0);
    v |= (uint32_t)b << (8 * i);
  }
  return v;
}

static const char *Title(uint32 id) {
  for (int i = 0; i < g_count; i++)
    if (g_list[i].id == id)
      return g_list[i].title;
  return "";
}

static void OnEvent(const rc_runtime_event_t *e) {
  if (e->type != RC_RUNTIME_EVENT_ACHIEVEMENT_TRIGGERED || g_file < 0)
    return;
  rc_runtime_deactivate_achievement(&g_runtime, e->id);
  QolFileState *s = &g_qol_save.file[g_file];
  if (s->unlocks < kQolMaxUnlocks && !Unlocked(g_file, e->id))
    s->unlock_id[s->unlocks++] = e->id;
  SmwQol_WriteSidecar();
  const char *title = Title(e->id);
  fprintf(stderr, "qol: achievement unlocked: %u \"%s\" (file %c, frame %d)\n", e->id, title, 'A' + g_file,
          snes_frame_counter);
  char toast[25];
  int n = 0;
  for (const char *p = title; *p && n < 24; p++)
    toast[n++] = (*p >= 'a' && *p <= 'z') ? (char)(*p - 32) : *p;
  toast[n] = 0;
  SmwQolToast_Show(toast);
  if (g_qol_achievement_submit)
    g_qol_achievement_submit(e->id, false);
}

// After a rewind: the deltas start over from the loaded state (nothing unlocks from the jump).
void SmwQolAchievements_Restart(void) {
  g_settle = kSettleFrames;
}

void SmwQolAchievements_AfterFrame(void) {
  if (g_file < 0)
    return;
  if (g_settle > 0) {
    g_settle--;
    rc_runtime_reset(&g_runtime);
    return;
  }
  rc_runtime_do_frame(&g_runtime, &OnEvent, &Peek, NULL, NULL);
}

// The achievements of the current file for a list: count, and per index title and state.
int SmwQolAchievements_List(int max, const char **titles, bool *unlocked) {
  int n = 0;
  for (int i = 0; i < g_count && n < max; i++, n++) {
    titles[n] = g_list[i].title;
    unlocked[n] = g_file >= 0 && Unlocked(g_file, g_list[i].id);
  }
  return n;
}

// The checklist's achievements section (SmwCollect_ChecklistAddProvider): a count, then
// "* TITLE" unlocked or "- TITLE" not yet, in the checklist font (A-Z, 0-9, space and
// . , - !; other characters become a space).
int SmwQolAchievements_ChecklistLines(char out[][32], int max) {
  if (g_file < 0 || max < 1)
    return 0;
  int have = 0;
  for (int i = 0; i < g_count; i++)
    have += Unlocked(g_file, g_list[i].id);
  snprintf(out[0], 32, "ACHIEVEMENTS %d OF %d", have, g_count);
  int n = 1;
  for (int i = 0; i < g_count && n < max; i++, n++) {
    char *o = out[n];
    o[0] = Unlocked(g_file, g_list[i].id) ? '*' : '-';
    o[1] = ' ';
    int k = 2;
    for (const char *p = g_list[i].title; *p && k < 31; p++) {
      char ch = *p >= 'a' && *p <= 'z' ? (char)(*p - 32) : *p;
      bool ok = (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '.' || ch == ',' || ch == '-' || ch == '!';
      o[k++] = ok ? ch : ' ';
    }
    o[k] = 0;
  }
  return n;
}
