#include "netplay.h"
// Collectibles: per-coin memory for dragon coins, kept in a sidecar file beside the
// game's save (saves/<title>.collect; the .srm stays byte-for-byte the game's own).
//
// How coins are followed, without touching the game's code paths:
// - A room's coins are found after the game loads it, by scanning its Map16 in RAM for
//   the dragon coin's top tile above its bottom tile. A coin's identity is (overworld
//   level, room, Map16 address of the top tile).
// - A coin counts as taken when its top tile leaves Map16 in a frame where the game's
//   own dragon coin counter ($1420) moved.
// - In Ghost and Hidden modes a remembered coin is taken out of the room before the
//   room's tilemaps are built (the frame after the load), and on a fresh level entry the
//   game's counters ($1420, $1422) start at the number already remembered, so the game's
//   own code sets its all-five flag ($1F2F) when the last one is taken. These RAM writes
//   go in at the start of a frame through the replay log's patch bytes: the ROM
//   cross-check (RM_BOTH) runs both sides from the patched RAM, so they never diverge.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "smw_collect.h"
#include "common_rtl.h"
#include "config.h"
#include "consts.h"
#include "funcs.h"
#include "smw_rtl.h"
#include "variables.h"

bool SmwCollect_InSandbox(void);

SmwCollectRoom g_collect_room;
bool g_collect_on_map[kCollectTranslevels];  // levels with a tile on the overworld
CollectFile g_collect_live;
int g_collect_live_file = -1;

static CollectSave g_disk;       // the sidecar as last read or written
static char g_path[96], g_path_tmp[100], g_path_bak[100];
static bool g_loaded_this_frame, g_fresh_entry;
static uint16 g_loaded_level;
static uint8 g_prev_counter;

enum { kMaxPatches = 64, kTileBlank = 0x25, kTileCoinTop = 0x2d };
static struct { int n; uint32 addr[kMaxPatches]; uint8 val[kMaxPatches]; } g_patch;

bool SmwCollect_ParseCoinsMode(const char *s, uint8 *out) {
  static const char *const kNames[] = { "Off", "Vanilla", "Ghost", "Hidden", "Found" };
  for (int i = 0; i < 5; i++) {
    const char *a = s, *b = kNames[i];
    while (*a && *b && (*a | 32) == (*b | 32))
      a++, b++;
    if (!*a && !*b) {
      *out = (uint8)i;
      return true;
    }
  }
  return false;
}

bool SmwCollect_Active(void) {
  static int test_aid = -1;
  if (test_aid < 0)
    test_aid = getenv("SMW_TEST_COIN_TOUCH") != NULL;  // the test aid follows coins with every setting off
  return g_config.collect_coins != kCollectCoins_Off || g_config.collect_banner || g_config.collect_hud ||
         g_config.collect_marks || g_config.collect_checklist || g_config.collect_tracker || test_aid;
}

static bool RemovesCoins(void) {
  return g_config.collect_coins == kCollectCoins_Ghost || g_config.collect_coins == kCollectCoins_Hidden;
}

static void WriteSidecar(void) {
  if (net_guest) return;
  static char buf[kCollectFiles * kCollectMaxCoins * 24 + 256];
  size_t n = Collect_Serialize(&g_disk, buf, sizeof(buf));
  FILE *f = n ? fopen(g_path_tmp, "wb") : NULL;
  if (!f) {
    fprintf(stderr, "collect: unable to write %s\n", g_path_tmp);
    return;
  }
  bool ok = fwrite(buf, 1, n, f) == n;
  ok &= fclose(f) == 0;
  if (!ok) {
    fprintf(stderr, "collect: unable to write %s\n", g_path_tmp);
    return;
  }
  rename(g_path, g_path_bak);
  if (rename(g_path_tmp, g_path) != 0)
    fprintf(stderr, "collect: unable to replace %s\n", g_path);
}

void SmwCollect_Init(const char *title) {
  snprintf(g_path, sizeof(g_path), "saves/%s.collect", title);
  snprintf(g_path_tmp, sizeof(g_path_tmp), "%s.tmp", g_path);
  snprintf(g_path_bak, sizeof(g_path_bak), "%s.bak", g_path);
  memset(&g_disk, 0, sizeof(g_disk));
  if (!SmwCollect_Active())
    return;
  if (net_guest) return;
  // Build the read-only lookup tables in the existing sandbox before
  // handshake. Never run its room loader during a shared step.
  if (net_active) SmwCollect_BuildCatalog();
  FILE *f = fopen(g_path, "rb");
  if (!f)
    return;
  static char buf[kCollectFiles * kCollectMaxCoins * 24 + 256];
  size_t n = fread(buf, 1, sizeof(buf) - 1, f);
  fclose(f);
  buf[n] = 0;
  if (!Collect_Parse(buf, &g_disk))
    fprintf(stderr, "collect: %s is not a sidecar this build reads; it stays untouched until the next save\n", g_path);
}

void SmwCollect_OnLoadLevel(uint16 level) {
  if (SmwCollect_InSandbox() || !SmwCollect_Active())
    return;
  g_loaded_level = level & 0x1ff;
  g_loaded_this_frame = true;
  g_fresh_entry = counter_sublevels_entered == 0;
}

void SmwCollect_OnFileChosen(uint8 file, bool has_save) {
  if (!SmwCollect_Active() || file >= kCollectFiles)
    return;
  g_collect_live_file = file;
  // A file with no save starts empty; its old sidecar record goes at its first save.
  if (has_save)
    g_collect_live = g_disk.file[file];
  else
    Collect_Clear(&g_collect_live);
  g_collect_room.known = false;
}

void SmwCollect_OnSave(uint8 file) {
  if (!SmwCollect_Active() || file >= kCollectFiles || (int)file != g_collect_live_file)
    return;
  g_disk.file[file] = g_collect_live;
  WriteSidecar();
}

void SmwCollect_OnErase(uint8 file) {
  if (!SmwCollect_Active() || file >= kCollectFiles)
    return;
  Collect_Clear(&g_disk.file[file]);
  if ((int)file == g_collect_live_file)
    Collect_Clear(&g_collect_live);
  WriteSidecar();
}

static void QueuePatch(uint32 addr, uint8 val) {
  if (g_patch.n < kMaxPatches && g_ram[addr] != val) {
    g_patch.addr[g_patch.n] = addr;
    g_patch.val[g_patch.n++] = val;
  }
}

static int g_frames_in_room;

static void PatchWord(uint32 addr, uint16 v) {
  WORD(g_ram[addr]) = v;
  RtlRecordPatchByte(&g_ram[addr], 2);
}

// Test aid, off unless set: SMW_TEST_COIN_TOUCH=D-N-E/D-N-E/... gives one step per room
// (each load, or the room found after a snapshot load), in order. D frames into the room
// it moves the player to the room's next untaken coin, N coins one after another, so the
// game's own block code takes each. He glides there at 8 px a frame and the camera
// follows as in play, so the game streams the tilemap columns it passes (a jump of
// hundreds of pixels in one frame skips that streaming and leaves stale columns in VRAM;
// SMW_TEST_COIN_JUMP=1, or a fourth field D-N-E-1 for one step, keeps such a jump: it reproduces the stale columns, and reaches a coin the glide cannot). Then E: 0 nothing, 1 drop him
// below the level (the game's own death), 2 stand him on the room's first enterable pipe
// (Map16 0x137) for 4 s for a route to press Down, 3 end the level as the goal does, 4 go to room R given as a fifth hex
// field (D-N-4-0-1E0) the way a screen exit does, 5 glide to just below the room's coin
// number R (any state) and stay.
// The writes go into the replay log like the coin patches.
static int g_room_steps;   // rooms the aid has seen (loads and snapshot matches)
static int g_aid_taken, g_aid_done_frame;

static void AidPlace(int x, int y) {
  PatchWord(0x94, (uint16)x);
  PatchWord(0x96, (uint16)y);
  g_ram[0x1497] = 0x20;  // the game's after-hurt invulnerability: enemies on the way do not hurt him
  RtlRecordPatchByte(&g_ram[0x1497], 1);
  g_ram[0x7b] = g_ram[0x7d] = 0;
  RtlRecordPatchByte(&g_ram[0x7b], 1);
  RtlRecordPatchByte(&g_ram[0x7d], 1);
}

static int AidNextCoin(void) {
  for (int i = 0; i < g_collect_room.count; i++)
    if ((g_collect_room.state[i] == kRoomCoin_Present || g_collect_room.state[i] == kRoomCoin_Remembered) &&
        g_ram[g_collect_room.addr[i]] == kTileCoinTop)
      return i;
  return -1;
}

static int g_aid_jump;  // this step moves in one frame (fourth field 1, or SMW_TEST_COIN_JUMP)

static void AidMoveToCoin(int i) {
  int tx = g_collect_room.x[i], ty = g_collect_room.y[i] - 8;
  bool jump = g_aid_jump || getenv("SMW_TEST_COIN_JUMP");
  int dx = tx - (int)player_xpos;
  if (!jump)
    dx = dx > 8 ? 8 : dx < -8 ? -8 : dx;
  // He travels at the coin's height. Once a wall has pushed him back he takes the top of
  // the level instead, where none does, and comes down onto the coin.
  static int last_x = -1, last_coin = -1;
  static bool high;
  if (i != last_coin)
    high = false, last_coin = i;
  else if (last_x >= 0 && (int)player_xpos != last_x)
    high = true;
  int x = player_xpos + dx;
  last_x = x;
  if (!jump && x == tx && (int)player_xpos == tx && abs((int)player_ypos - ty) <= 8) {
    // Over the coin: drop him through it from just above every 20 frames, as a fall
    // does (pinned in place, some rooms never ran the coin's block code).
    if (g_frames_in_room % 20 == 0)
      AidPlace(x, ty - 16);
    return;
  }
  if (getenv("SMW_COLLECT_LOG") && g_frames_in_room % 30 == 0)
    fprintf(stderr, "collect: aid coin %d player %d,%d target %d,%d high=%d\n", i, player_xpos, player_ypos, tx, ty, high);
  int want_y = high && abs(tx - x) > 8 ? 16 : ty, dy = want_y - (int)player_ypos;
  if (!jump)
    dy = dy > 8 ? 8 : dy < -8 ? -8 : dy;  // vertically too: a jump leaves the camera behind
  AidPlace(x, player_ypos + dy);
}

static void TestTouchCoins(void) {
  const char *e = getenv("SMW_TEST_COIN_TOUCH");
  if (!e || !g_collect_room.known || misc_game_mode != 0x14 || g_room_steps < 1)
    return;
  for (int i = 1; i < g_room_steps && e; i++)
    e = (e = strchr(e, '/')) ? e + 1 : NULL;
  int delay, count, end = 0;
  unsigned goto_room = 0;
  g_aid_jump = 0;
  if (!e || sscanf(e, "%d-%d-%d-%d-%x", &delay, &count, &end, &g_aid_jump, &goto_room) < 2)
    return;
  int k = g_frames_in_room - delay;
  if (k < 0)
    return;
  if (k == 0)
    g_aid_taken = 0, g_aid_done_frame = count ? -1 : 0;
  if (g_aid_taken < count) {
    int i = AidNextCoin();
    if (i < 0) {
      g_aid_taken = count;
      g_aid_done_frame = k;
    } else {
      AidMoveToCoin(i);
    }
    return;
  }
  if (g_aid_done_frame < 0)
    g_aid_done_frame = k;
  int after = k - g_aid_done_frame;
  if (end == 1 && after == 60) {
    PatchWord(0x96, (uint16)((g_lunar_magic ? lm_level_height : 0x1b0) + 32));
    fprintf(stderr, "collect: test drop at f=%d\n", snes_frame_counter);
  } else if (end == 4 && after == 60) {
    // Into room R (fifth field, hex) as a screen exit from the player's screen does.
    int s = (misc_level_layout_flags & 1) ? HIBYTE(player_ypos) : HIBYTE(player_xpos);
    s &= 0x1f;
    misc_subscreen_exit_entrance_number_lo[s] = goto_room & 0xff;
    misc_subscreen_exit_properties[s] = 4 | ((goto_room >> 8) & 1);
    counter_sublevels_entered++;
    misc_game_mode = 15;
    RtlRecordPatchByte(&misc_subscreen_exit_entrance_number_lo[s], 1);
    RtlRecordPatchByte(&misc_subscreen_exit_properties[s], 1);
    RtlRecordPatchByte(&counter_sublevels_entered, 1);
    RtlRecordPatchByte(&misc_game_mode, 1);
    fprintf(stderr, "collect: test go to room %03X at f=%d\n", goto_room, snes_frame_counter);
  } else if (end == 5 && after >= 0 && (int)goto_room < g_collect_room.count) {
    // Glide to coin R (fifth field) of the room whatever its state, and stay there.
    int i = (int)goto_room, tx = g_collect_room.x[i], ty = g_collect_room.y[i] + 40;
    int dx = tx - (int)player_xpos, dy = ty - (int)player_ypos;
    if (!g_aid_jump) {
      dx = dx > 8 ? 8 : dx < -8 ? -8 : dx;
      dy = dy > 8 ? 8 : dy < -8 ? -8 : dy;
    }
    AidPlace(player_xpos + dx, player_ypos + dy);
    player_climbing_flag = 0x1f;  // as on a vine: the camera follows him up
    RtlRecordPatchByte(&player_climbing_flag, 1);
  } else if (end == 3 && after == 60) {
    g_ram[0x1493] = 0xff;  // timer_end_level, as SMW_TEST_GOAL_AT does
    g_ram[0x0dda] = 0xff;  // misc_music_register_backup
    RtlRecordPatchByte(&g_ram[0x1493], 1);
    RtlRecordPatchByte(&g_ram[0x0dda], 1);
    fprintf(stderr, "collect: test goal at f=%d\n", snes_frame_counter);
  } else if (end == 2 && after >= 30) {
    // Glide to the pipe, then hold him on it for 4 s.
    static int arrived;
    if (after == 30)
      arrived = -1;
    if (arrived >= 0 && after >= arrived + 240)
      return;
    for (uint32 a = 0xc800; a < 0x10000; a++) {
      int x, y;
      if (g_ram[a] == 0x37 && g_ram[0x10000 + a] == 1 && SmwCollect_AddrToPos((uint16)a, &x, &y)) {
        int dx = x + 8 - (int)player_xpos;
        AidPlace(player_xpos + (dx > 8 ? 8 : dx < -8 ? -8 : dx), abs(dx) <= 8 ? y - 32 : 16);
        if (getenv("SMW_COLLECT_LOG") && after % 60 == 30)
          fprintf(stderr, "collect: aid pipe after=%d player %d,%d target %d,%d\n", after, player_xpos, player_ypos, x + 8, y - 32);
        if (dx == 0 && arrived < 0) {
          arrived = after;
          fprintf(stderr, "collect: test pipe %04X at %d,%d f=%d\n", a, x, y, snes_frame_counter);
        }
        break;
      }
    }
  }
}

void SmwCollect_BeforeFrame(void) {
  if (net_active) return;  // no test aids, Map16 patches or counter writes
  if (SmwCollect_Active()) {
    TestTouchCoins();
    SmwCollect_FoundBeforeFrame();
  }
  for (int i = 0; i < g_patch.n; i++) {
    g_ram[g_patch.addr[i]] = g_patch.val[i];
    RtlRecordPatchByte(&g_ram[g_patch.addr[i]], 1);
  }
  g_patch.n = 0;
}

static int RememberedInLevel(int t) {
  int n = 0;
  for (int i = 0; i < g_collect_live.count; i++)
    n += g_collect_live.coins[i].translevel == t;
  return n;
}

static void SetRoomCoins(const SmwRoomScan *scan, int t, uint16 room) {
  SmwCollectRoom *r = &g_collect_room;
  memset(r, 0, sizeof(*r));
  r->known = true;
  r->layout[0] = misc_level_mode_setting, r->layout[1] = misc_screens_in_lvl;
  r->layout[2] = misc_level_layout_flags, r->layout[3] = (uint8)(lm_level_height >> 4);
  r->translevel = (uint8)t;
  r->room = room;
  r->count = scan->coins;
  for (int i = 0; i < scan->coins; i++) {
    int x = 0, y = 0;
    r->addr[i] = scan->coin_addr[i];
    // A coin outside layer 1's screens (layer 2 level data) has no position this code
    // knows: park it far away so nothing draws it (it was drawn at the level's corner).
    if (!SmwCollect_AddrToPos(r->addr[i], &x, &y))
      x = y = -30000;
    r->x[i] = (int16)x, r->y[i] = (int16)y;
  }
}

// The frame loaded a room: find its coins and take out the remembered ones.
static void OnRoomLoaded(bool is_replay) {
  SmwRoomScan scan;
  SmwCollect_ScanRoom(&scan);
  int t = ow_level_number_lo;
  if (t >= kCollectTranslevels)
    return;
  if (net_active) {
    SetRoomCoins(&scan, t, g_loaded_level);
    g_prev_counter = counter_yoshi_coins_collected;
    return;  // do not enqueue patches, even if settings change
  }
  // Found: where the game's all-coins flag ($1F2F) keeps the level's dragon coin objects
  // from being placed, put this room's catalog coins back into Map16 (both tiles), so a
  // found coin is a real coin every run.
  if (g_config.collect_coins == kCollectCoins_Found && Collect_Bit(flag_collected5_yoshi_coins, t) &&
      g_collect_info_ready && !is_replay) {
    const CollectLevelInfo *info = &g_collect_info[t];
    for (int i = 0; i < info->coin_count && scan.coins < kCollectLevelCoinsMax; i++) {
      uint16 a = info->coins[i].addr;
      if (info->coins[i].room != g_loaded_level || g_ram[a] != kTileBlank || g_ram[0x10000 + a] != 0 ||
          g_ram[a + 16u] != kTileBlank || g_ram[0x10000 + a + 16u] != 0)
        continue;
      QueuePatch(a, kTileCoinTop);
      QueuePatch(a + 16u, kTileCoinTop + 1);
      scan.coin_addr[scan.coins++] = a;
    }
  }
  SetRoomCoins(&scan, t, g_loaded_level);
  SmwCollectRoom *r = &g_collect_room;
  for (int i = 0; i < r->count; i++) {
    CollectCoin c = { (uint8_t)t, r->room, r->addr[i] };
    bool found_level = g_config.collect_coins == kCollectCoins_Found && Collect_Bit(flag_collected5_yoshi_coins, t);
    if (!Collect_Has(&g_collect_live, c) && !found_level)
      continue;
    if (RemovesCoins()) {
      r->state[i] = kRoomCoin_Removed;
      if (!is_replay) {
        QueuePatch(r->addr[i], kTileBlank);
        QueuePatch(r->addr[i] + 16u, kTileBlank);
      }
    } else {
      r->state[i] = kRoomCoin_Remembered;
    }
  }
  if (g_fresh_entry && RemovesCoins() && !is_replay) {
    int have = RememberedInLevel(t), total = g_collect_info_ready ? g_collect_info[t].coin_count : 5;
    bool game_flag = Collect_Bit(flag_collected5_yoshi_coins, t);
    if (have >= 5 || (total > 0 && have >= total)) {
      if (!game_flag)
        QueuePatch((uint32)(flag_collected5_yoshi_coins - g_ram) + (t >> 3),
                   flag_collected5_yoshi_coins[t >> 3] | (uint8)(0x80 >> (t & 7)));
    } else if (have > 0 && !game_flag) {
      QueuePatch(0x1420, (uint8)have);
      QueuePatch(0x1422, (uint8)have);
    }
  }
  g_prev_counter = counter_yoshi_coins_collected;
  if (getenv("SMW_COLLECT_LOG")) {
    fprintf(stderr, "collect: f=%d room %03X level %02X fresh=%d coins=%d remembered=%d patches=%d c1420=%d c1422=%d\n",
            snes_frame_counter, r->room, t, g_fresh_entry, r->count, RememberedInLevel(t), g_patch.n,
            counter_yoshi_coins_collected, counter_yoshi_coins_to_display);
    for (int i = 0; i < r->count; i++)
      fprintf(stderr, "collect:   coin %04X at %d,%d state %d\n", r->addr[i], r->x[i], r->y[i], r->state[i]);
  }
}

// After a snapshot load the room is not known: match the coins in RAM to a catalog room.
static void MatchRoom(void) {
  int t = ow_level_number_lo;
  if (!g_collect_info_ready || t >= kCollectTranslevels)
    return;
  SmwRoomScan scan;
  SmwCollect_ScanRoom(&scan);
  if (getenv("SMW_COLLECT_LOG")) {
    static int logged_frame = -100;
    if (snes_frame_counter - logged_frame > 120) {
      logged_frame = snes_frame_counter;
      fprintf(stderr, "collect: f=%d room not known (level %02X), coins in RAM:", snes_frame_counter, t);
      for (int k = 0; k < scan.coins; k++)
        fprintf(stderr, " %04X", scan.coin_addr[k]);
      fprintf(stderr, "\n");
    }
  }
  const CollectLevelInfo *info = &g_collect_info[t];
  for (int i = 0; i < info->coin_count; i++) {
    uint16 room = info->coins[i].room;
    int in_room = 0, matched = 0;
    for (int j = 0; j < info->coin_count; j++)
      in_room += info->coins[j].room == room;
    for (int k = 0; k < scan.coins; k++)
      for (int j = 0; j < info->coin_count; j++)
        matched += info->coins[j].room == room && info->coins[j].addr == scan.coin_addr[k];
    if (in_room == 0 || matched != scan.coins)
      continue;
    // Coins of the room missing from RAM were taken (this visit) or removed (remembered).
    SmwRoomScan all = { 0 };
    for (int j = 0; j < info->coin_count; j++)
      if (info->coins[j].room == room)
        all.coin_addr[all.coins++] = info->coins[j].addr;
    SetRoomCoins(&all, t, room);
    for (int j = 0; j < g_collect_room.count; j++) {
      bool present = false;
      for (int k = 0; k < scan.coins; k++)
        present |= scan.coin_addr[k] == g_collect_room.addr[j];
      CollectCoin c = { (uint8_t)t, room, g_collect_room.addr[j] };
      bool remembered = Collect_Has(&g_collect_live, c);
      g_collect_room.state[j] = present ? (remembered ? kRoomCoin_Remembered : kRoomCoin_Present) :
                                remembered ? kRoomCoin_Removed : kRoomCoin_Taken;
    }
    g_prev_counter = counter_yoshi_coins_collected;
    return;
  }
}

static void DetectTaken(void) {
  SmwCollectRoom *r = &g_collect_room;
  bool counter_moved = counter_yoshi_coins_collected != g_prev_counter;
  g_prev_counter = counter_yoshi_coins_collected;
  if (!counter_moved)
    return;
  for (int i = 0; i < r->count; i++) {
    if (r->state[i] == kRoomCoin_Removed || r->state[i] == kRoomCoin_Taken || g_ram[r->addr[i]] == kTileCoinTop)
      continue;
    if (r->state[i] == kRoomCoin_Remembered)
      SmwCollect_FoundTaken(i);
    r->state[i] = kRoomCoin_Taken;
    g_aid_taken++;
    CollectCoin c = { r->translevel, r->room, r->addr[i] };
    if (Collect_Add(&g_collect_live, c) && net_active)
      SmwCollect_OnSave(g_collect_live_file);  // sidecar only, never SRAM
    if (getenv("SMW_COLLECT_LOG"))
      fprintf(stderr, "collect: f=%d taken %02X %03X %04X (level now %d remembered)\n", snes_frame_counter,
              c.translevel, c.room, c.addr, RememberedInLevel(c.translevel));
  }
}

// Observe only actual exit events, not unrelated bits in $1F02. The
// sidecar is a record, not a source for the overworld or event flags.
static void ObserveExits(void) {
  bool changed = false;
  for (int i = 0; i < kCollectTranslevels; i++) {
    const CollectLevelInfo *level = &g_collect_info[i];
    if (level->has_normal_exit)
      changed |= Collect_RecordExit(&g_collect_live, ow_event_flags, level->event);
    if (level->has_secret_exit)
      changed |= Collect_RecordExit(&g_collect_live, ow_event_flags, level->event + 1);
  }
  if (changed) SmwCollect_OnSave(g_collect_live_file);
}

void SmwCollect_AfterFrame(bool is_replay) {
  if (!SmwCollect_Active())
    return;
  if (!g_collect_info_ready && !net_active)
    SmwCollect_BuildCatalog();
  uint8 mode = misc_game_mode;
  if (mode <= 0x07) {  // title and its demo
    g_collect_live_file = -1;
    g_collect_room.known = false;
    g_loaded_this_frame = false;
    return;
  }
  if (g_collect_live_file < 0 && mode >= 0x0b && misc_current_save_file < kCollectFiles) {
    // A snapshot loaded into play (F1) skips the file select: follow the file it holds.
    SmwCollect_OnFileChosen(misc_current_save_file, true);
  }
  if (g_collect_live_file < 0) {
    g_loaded_this_frame = false;
    return;
  }
  g_frames_in_room++;
  if (g_loaded_this_frame) {
    g_loaded_this_frame = false;
    g_frames_in_room = 0;
    g_room_steps++;
    OnRoomLoaded(is_replay);
  } else if (mode == 0x14 && !g_collect_room.known) {
    MatchRoom();
    if (g_collect_room.known) {  // a snapshot load: the aid starts a step here too
      g_frames_in_room = 0;
      g_room_steps++;
    }
  } else if (mode < 0x11) {
    g_collect_room.known = false;
  }
  if (mode == 0x0e) {
    if (net_active && g_collect_info_ready) ObserveExits();
    // The overworld's level numbers per tile ($7E:D000) exist only while it is shown.
    for (int i = 0; i < 0x800; i++)
      if (ow_level_number_of_each_tiletbl[i] < kCollectTranslevels)
        g_collect_on_map[ow_level_number_of_each_tiletbl[i]] = true;
    g_collect_on_map[0] = false;
  }
  if (mode == 0x14 && g_collect_room.known)
    DetectTaken();
  SmwCollect_TrackerTick();
  if (getenv("SMW_COLLECT_LOG") && g_collect_room.known) {
    static int logged = -1;
    int t = g_collect_room.translevel;
    if (Collect_Bit(flag_collected5_yoshi_coins, t) && logged != t)
      fprintf(stderr, "collect: f=%d the game's all-coins flag ($1F2F) is set for level %02X\n", snes_frame_counter, t);
    logged = Collect_Bit(flag_collected5_yoshi_coins, t) ? t : -1;
  }
}

// Exits, counted as the game counts them: found is the game's own counter ($1F2E, the
// number on the file select); the total is every exit of the overworld's levels.
void SmwCollect_ExitTotals(int *found, int *total) {
  *found = g_collect_live_file >= 0 ? counter_events_triggered : 0;
  *total = 0;
  for (int t = 0; t < kCollectTranslevels; t++)
    if (g_collect_info[t].present)
      *total += g_collect_info[t].has_normal_exit + g_collect_info[t].has_secret_exit;
}

CollectMarks SmwCollect_MarksFor(int t) {
  CollectGameFlags flags = {
    .events = ow_event_flags, .coins5 = flag_collected5_yoshi_coins, .moons = flag_collected_moons,
    .hidden_1ups = flag_collected1up_checkpoints, .tile_flags = ow_level_tile_settings,
  };
  return Collect_Marks(&g_collect_info[t], t, g_collect_live_file >= 0 ? &g_collect_live : NULL, &flags);
}
