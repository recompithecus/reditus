// Collectibles catalog: what each overworld level holds (dragon coins, a 3-up moon, the
// 1-up checkpoints, its exits), read from the levels themselves. The game's own loader
// builds each room into RAM inside a sandbox (RAM and the loader's C pointers are saved
// before and restored after), so the catalog sees exactly the Map16 layout, and so the
// same coin addresses, that play does. Runs once, between two frames.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "smw_collect.h"
#include "smw_collect_draw.h"
#include "consts.h"
#include "funcs.h"
#include "smw_rtl.h"
#include "variables.h"
#include "assets/smw_assets.h"

extern uint8 blocks_screen_to_place_next_object_bak;  // lm.c

CollectLevelInfo g_collect_info[kCollectTranslevels];
bool g_collect_info_ready;
static bool g_in_sandbox;

bool SmwCollect_InSandbox(void) { return g_in_sandbox; }

enum {
  kMap16Lo = 0xc800,
  kMap16End = 0x10000,
  kTileCoinTop = 0x2d,
  kTileCoinBottom = 0x2e,
  kTileMoon = 0x6e,
  kTileCheckpointFirst = 0x6f,
  kTileCheckpointLast = 0x72,
  kMaxRoomsPerLevel = 24,
  kNoExit = 0xff,
};

void SmwCollect_ScanRoom(SmwRoomScan *out) {
  memset(out, 0, sizeof(*out));
  for (uint32 a = kMap16Lo; a < kMap16End; a++) {
    uint8 lo = g_ram[a], hi = g_ram[0x10000 + a];
    if (hi != 0)
      continue;
    if (lo == kTileCoinTop && a + 16 < kMap16End && g_ram[a + 16] == kTileCoinBottom && g_ram[0x10000 + a + 16] == 0) {
      if (out->coins < kCollectLevelCoinsMax)
        out->coin_addr[out->coins++] = (uint16)a;
    } else if (lo == kTileMoon) {
      out->moon = true;
    } else if (lo >= kTileCheckpointFirst && lo <= kTileCheckpointLast) {
      out->checkpoints = true;
    }
  }
}

bool SmwCollect_AddrToPos(uint16 addr, int *x, int *y) {
  if (misc_level_layout_flags & 1) {
    for (int s = 0; s < 28 && s < misc_screens_in_lvl; s++) {
      uint16 base = GetLevelLayoutPtr_Vertical(s);
      if (addr >= base && addr < base + 0x200) {
        uint16 off = addr - base;
        *x = ((off >> 8) & 1) * 256 + (off & 15) * 16;
        *y = s * 256 + ((off >> 4) & 15) * 16;
        return true;
      }
    }
    return false;
  }
  int rows = (g_lunar_magic ? lm_level_height : 0x1b0) >> 4;
  for (int s = 0; s < 32 && s < misc_screens_in_lvl; s++) {
    uint16 base = GetLevelLayoutPtr_Horizontal(s);
    if (addr >= base && addr < base + rows * 16) {
      uint16 off = addr - base;
      *x = s * 256 + (off & 15) * 16;
      *y = (off >> 4) * 16;
      return true;
    }
  }
  return false;
}

bool SmwCollect_LevelName(int translevel, uint8 out[19]) {
  if (translevel < 0 || translevel >= kCollectTranslevels)
    return false;
  if (!HAS_LM_FEATURE(kLmFeature_LevelNamesPatch) || kLmLevelNamesPatch_SIZE < (size_t)(translevel + 1) * 19)
    return false;
  memcpy(out, kLmLevelNamesPatch + translevel * 19, 19);
  return true;
}

// Where a screen exit leads (LmHook_LoadLevelInfo_A and LoadLevel's secondary entrance
// rule): a room (0-0x1FF), or -1 - the overworld exit action (1 normal, 2 secret) for a
// Lunar Magic secondary entrance that ends the level, or -100 for none.
enum { kExitNone = -100 };
static int ExitDestination(uint8 lo, uint8 props, int translevel) {
  if (props == 0xff)
    return kExitNone;
  int level, secondary;
  if (g_lunar_magic && (props & 4)) {
    level = ((props & 1) | (props >> 4) << 1) << 8 | lo;
    secondary = (props >> 1) & 1;
  } else {
    level = lo | (translevel >= 0x25 ? 0x100 : 0);
    secondary = g_lunar_magic ? (props >> 1) & 1 : props >> 1;
  }
  if (!secondary)
    return level & 0x1ff;
  int j = level & 0x1ff;
  if (HAS_LM_FEATURE(kLmFeature_LoadLevel)) {
    if (kLmLevelData5DC85[j] & 0x80) {
      int action = kLm5FE00[j] & 7;
      return action == 1 || action == 2 ? -action : kExitNone;
    }
    return ((kLm5FE00[j] & 8) << 5 | kLevelInfo_05F800[j]) & 0x1ff;
  }
  return (level & 0x100) | kLevelInfo_05F800[j];
}

// Loads one room into RAM with the game's own loader (LoadLevel's screen-exit path and
// LoadSublevel without its sprite pass). The caller saves and restores RAM.
static bool SandboxLoadRoom(uint16 room) {
  misc_game_mode = 0x11;
  counter_sublevels_entered = 1;
  in_yoshi_wings_bonus_area = 0;
  flag_active_bonus_game = 0;
  flag_use_secondary_entrance = 0;
  misc_level_layout_flags = 0;
  misc_intro_level_flag = 0;
  player_xpos = 0;
  player_ypos = 0;
  player_current_characterx4 = 0;
  ow_level_number_lo = 0;  // not 0x24: LoadLevel swaps that one's rooms by the timer
  ow_players_map[0] = room >> 8;
  misc_subscreen_exit_entrance_number_lo[0] = room & 0xff;
  misc_subscreen_exit_properties[0] = 4 | ((room >> 8) & 1);
  // Nothing taken yet: every coin, moon and checkpoint gets placed.
  memset(flag_collected5_yoshi_coins, 0, 12);
  memset(flag_collected_moons, 0, 12);
  memset(flag_collected1up_checkpoints, 0, 12);
  memset(g_ram + 0x19f8, 0, 0x180);  // item memory
  if (LoadLevel())
    return false;
  memset(misc_subscreen_exit_entrance_number_lo, 0, 32);
  memset(misc_subscreen_exit_properties, 0xff, 32);
  for (uint16 k = 0; k != 512; k++) {
    InitializeLevelData_Hi(k, 0);
    InitializeLevelData_Lo(k, 0x25);
  }
  blocks_screen_to_place_current_object = 0;
  lm_varB = ptr_layer2_is_bg;
  BeginLoadingLevelData();
  return true;
}

// Whether an overworld event changes the map: layer 2 event tiles (kLayer2EventData_Ptrs)
// or a layer 1 tile (kChangingLayer1OverworldTiles), as the event process draws them.
static bool EventChangesMap(int e) {
  if (e < 0 || e >= 120)
    return false;
  if (kLayer2EventData_Ptrs_04E359[e + 1] != kLayer2EventData_Ptrs_04E359[e])
    return true;
  return e < 112 && kChangingLayer1OverworldTiles_Layer1TileLocation[e] != 0;
}

// One room as the catalog sees it.
typedef struct RoomInfo {
  bool loaded, ok;
  SmwRoomScan scan;
  int exit_to[32];       // ExitDestination per screen
  bool keyhole, secret_goal;
  bool entrance[32];     // the screen has a door or an enterable pipe (its exit can be used)
  uint8 levels;          // how many overworld levels reach it
} RoomInfo;
static RoomInfo *g_rooms;  // [0x200], only while the catalog is built

static void ScanSprites(RoomInfo *ri) {
  const uint8 *p = GetSpriteListPtr();
  p++;  // header
  for (int i = 0; i < 0x200 && p[0] != 0xff; i++, p += 3) {
    if (p[2] == 0x0e)
      ri->keyhole = true;
    else if (p[2] == 0x7b && (p[0] & 0x0c))
      ri->secret_goal = true;
  }
}

// Screens with a way into their screen exit: a door (Map16 0x1F small, 0x20, 0x27 and 0x28
// P-switch doors, 0x9C in ghost houses) or an enterable pipe end (0x137-0x13A vertical,
// 0x13F horizontal). A screen exit left in a screen without one cannot be taken.
static void FindEntrances(RoomInfo *ri) {
  memset(ri->entrance, 0, sizeof(ri->entrance));
  for (uint32 a = kMap16Lo; a < kMap16End; a++) {
    uint8 lo = g_ram[a], hi = g_ram[0x10000 + a];
    bool door = hi == 0 && (lo == 0x1f || lo == 0x20 || lo == 0x27 || lo == 0x28 || lo == 0x9c);
    bool pipe = hi == 1 && ((lo >= 0x37 && lo <= 0x3a) || lo == 0x3f);
    int x, y;
    if ((door || pipe) && SmwCollect_AddrToPos((uint16)a, &x, &y)) {
      int screen = (misc_level_layout_flags & 1) ? y >> 8 : x >> 8;
      if (screen >= 0 && screen < 32)
        ri->entrance[screen] = true;
    }
  }
}

static RoomInfo *LoadRoomInfo(uint16 room, int translevel) {
  RoomInfo *ri = &g_rooms[room];
  if (ri->loaded)
    return ri;
  ri->loaded = true;
  uint8 *saved = malloc(0x20000);
  if (!saved)
    return ri;
  memcpy(saved, g_ram, 0x20000);
  ri->ok = SandboxLoadRoom(room);
  if (ri->ok) {
    SmwCollect_ScanRoom(&ri->scan);
    ScanSprites(ri);
    FindEntrances(ri);
    for (int s = 0; s < 32; s++)
      ri->exit_to[s] = ExitDestination(misc_subscreen_exit_entrance_number_lo[s], misc_subscreen_exit_properties[s],
                                       translevel);
  }
  memcpy(g_ram, saved, 0x20000);
  free(saved);
  return ri;
}

static int MainRoom(int t) {
  return t < 0x25 ? t : t + 0x100 - 0x24;
}

typedef struct LevelRooms {
  int n;
  uint16 room[kMaxRoomsPerLevel];
  bool secret;  // a keyhole, a secret goal or a secret overworld exit in reach
  uint8 secret_why;  // bit 0 keyhole, bit 1 secret goal tape, bit 2 Lunar Magic secret exit
  bool doubt;   // a screen exit with no door or pipe found leads to a room with coins
} LevelRooms;

// Every room a level reaches through its screen exits, in breadth-first order. Another
// level's main room ends the walk (a pipe into it leaves this level).
static void WalkLevel(int t, const bool *is_main, LevelRooms *out) {
  out->n = 0;
  out->secret = false;
  out->secret_why = 0;
  out->doubt = false;
  int skipped[64], nskipped = 0;
  out->room[out->n++] = (uint16)MainRoom(t);
  for (int r = 0; r < out->n; r++) {
    // Screen exits keep their translevel rule (old-format exits take bit 8 from it), so
    // a room is read once per level that reaches it only for its exits.
    g_rooms[out->room[r]].loaded = false;
    RoomInfo *ri = LoadRoomInfo(out->room[r], t);
    if (!ri->ok)
      continue;
    out->secret |= ri->keyhole || ri->secret_goal;
    out->secret_why |= (ri->keyhole ? 1 : 0) | (ri->secret_goal ? 2 : 0);
    for (int s = 0; s < 32; s++) {
      int d = ri->exit_to[s];
      if (!ri->entrance[s] && getenv("SMW_COLLECT_ALL_EXITS") == NULL) {
        if (d >= 0 && !is_main[d] && nskipped < 64)
          skipped[nskipped++] = d;
        continue;
      }
      if (d == -2)
        out->secret = true, out->secret_why |= 4;
      if (d < 0 || is_main[d])
        continue;
      bool seen = false;
      for (int k = 0; k < out->n; k++)
        seen |= out->room[k] == d;
      if (!seen && out->n < kMaxRoomsPerLevel)
        out->room[out->n++] = (uint16)d;
    }
  }
  // A screen exit with no door or pipe found may still be usable (a custom Map16 tile
  // this scan does not know). If it leads to a room with coins the walk did not reach,
  // this level's total is not certain.
  for (int k = 0; k < nskipped && !out->doubt; k++) {
    bool reached = false;
    for (int r = 0; r < out->n; r++)
      reached |= out->room[r] == skipped[k];
    if (reached)
      continue;
    bool loaded = g_rooms[skipped[k]].loaded;
    RoomInfo *di = LoadRoomInfo((uint16)skipped[k], t);
    out->doubt = di->ok && di->scan.coins > 0;
    if (!loaded)
      g_rooms[skipped[k]].loaded = false;  // read again with its own level's exit rule
  }
}

// The overworld's levels: the overworld's per-tile level numbers ($7E:D000, 0x800 bytes for
// the main map and the submaps), decompressed as LoadOverworldLayer1AndEvents does. A level
// number with no tile is not a level: its main room may serve another level as a room.
static void ReadOverworldLevels(bool *on_map) {
  if (!kOwLayer1AndEvents_SIZE) {
    for (int t = 0; t < kCollectTranslevels; t++)
      on_map[t] = true;
    return;
  }
  DecompressTo(kOwLayer1AndEvents, g_ram + 0xd000);  // RAM is restored by the caller
  for (int i = 0; i < 0x800; i++)
    if (g_ram[0xd000 + i] && g_ram[0xd000 + i] < kCollectTranslevels)
      on_map[g_ram[0xd000 + i]] = true;
}

// A level's coins: whole rooms in walk order, rooms of this level alone first, then rooms
// two levels share, until five coins (the game's count for its all-coins flag). Rooms
// more levels reach (hubs) give no coins to any level's list; a coin taken there is still
// remembered under the level it was entered from.
static void PickCoins(int t, const LevelRooms *lr) {
  CollectLevelInfo *info = &g_collect_info[t];
  for (int pass = 1; pass <= 2; pass++) {
    for (int r = 0; r < lr->n && info->coin_count < 5; r++) {
      const RoomInfo *ri = &g_rooms[lr->room[r]];
      if (!ri->ok || ri->levels != pass)
        continue;
      for (int i = 0; i < ri->scan.coins && info->coin_count < kCollectLevelCoinsMax; i++)
        info->coins[info->coin_count++] = (CollectCoin){ (uint8_t)t, lr->room[r], ri->scan.coin_addr[i] };
      info->has_moon |= ri->scan.moon;
      info->has_hidden_1up |= ri->scan.checkpoints;
    }
  }
  // The total is known when every room with coins in reach is this level's alone and the
  // list holds all of them.
  int all = 0;
  bool alone = true;
  for (int r = 0; r < lr->n; r++) {
    const RoomInfo *ri = &g_rooms[lr->room[r]];
    if (!ri->ok)
      continue;
    all += ri->scan.coins;
    alone &= ri->scan.coins == 0 || ri->levels == 1;
    if (ri->levels <= 2) {
      info->has_moon |= ri->scan.moon;
      info->has_hidden_1up |= ri->scan.checkpoints;
    }
  }
  info->total_known = alone && all == info->coin_count && !lr->doubt;
}

static void DumpCatalog(const LevelRooms *walks) {
  for (int t = 0; t < kCollectTranslevels; t++) {
    CollectLevelInfo *info = &g_collect_info[t];
    uint8 name[19] = { 0 };
    SmwCollect_LevelName(t, name);
    if (!info->present)
      continue;
    fprintf(stderr, "collect: level %02X event=%02X normal=%d secret=%d moon=%d 1up=%d coins=%d known=%d rooms=",
            t, info->event, info->has_normal_exit, info->has_secret_exit, info->has_moon, info->has_hidden_1up,
            info->coin_count, info->total_known);
    for (int r = 0; r < walks[t].n; r++)
      fprintf(stderr, "%s%03X/%d", r ? "," : "", walks[t].room[r], g_rooms[walks[t].room[r]].levels);
    fprintf(stderr, " why=%d name=", walks[t].secret_why);
    for (int i = 0; i < 19; i++)
      fprintf(stderr, "%02x", name[i]);
    for (int i = 0; i < info->coin_count; i++)
      fprintf(stderr, " %03X:%04X", info->coins[i].room, info->coins[i].addr);
    fprintf(stderr, "\n");
  }
}

void SmwCollect_BuildCatalog(void) {
  if (g_collect_info_ready)
    return;
  static LevelRooms walks[kCollectTranslevels];
  g_rooms = calloc(0x200, sizeof(RoomInfo));
  if (!g_rooms)
    return;
  const uint8 *l1 = ptr_layer1_data, *l2 = ptr_layer2_data;
  uint8 *m16 = ptr_lo_map16_data, *m16b = ptr_lo_map16_data_bak;
  uint8 l2bg = ptr_layer2_is_bg, scrbak = blocks_screen_to_place_next_object_bak;
  g_in_sandbox = true;
  memset(g_collect_info, 0, sizeof(g_collect_info));
  bool on_map[kCollectTranslevels] = { 0 };
  {
    uint8 *saved = malloc(0x20000);
    if (saved) {
      memcpy(saved, g_ram, 0x20000);
      ReadOverworldLevels(on_map);
      memcpy(g_ram, saved, 0x20000);
      free(saved);
    }
  }
  bool is_main[0x200] = { 0 };
  for (int t = 0; t < kCollectTranslevels; t++)
    is_main[MainRoom(t)] = on_map[t];
  for (int t = 0; t < kCollectTranslevels; t++) {
    walks[t].n = 0;
    walks[t].secret = walks[t].doubt = false;
    if (!on_map[t])
      continue;  // not a level: its rooms count only where a level reaches them
    WalkLevel(t, is_main, &walks[t]);
    for (int r = 0; r < walks[t].n; r++)
      if (g_rooms[walks[t].room[r]].levels < 255)
        g_rooms[walks[t].room[r]].levels++;
  }
  for (int t = 0; t < kCollectTranslevels; t++) {
    CollectLevelInfo *info = &g_collect_info[t];
    uint8 name[19];
    info->present = on_map[t] && SmwCollect_LevelName(t, name);
    g_collect_on_map[t] |= info->present;
    info->event = kLoadLevel_DATA_05D608[t];
        // An exit is an overworld event the level's exit triggers and that changes the map
    // (layer 2 event tiles or a layer 1 tile). Events that change nothing are no exit:
    // Yoshi's House (event 0), the ending (Bowser's Castle) and two house exits in RTDL.
    bool has_event = info->event != kNoExit && info->event != 0;
    info->has_normal_exit = has_event && EventChangesMap(info->event);
    info->has_secret_exit = has_event && walks[t].secret && EventChangesMap(info->event + 1);
    PickCoins(t, &walks[t]);
  }
  g_in_sandbox = false;
  ptr_layer1_data = l1, ptr_layer2_data = l2;
  ptr_lo_map16_data = m16, ptr_lo_map16_data_bak = m16b;
  ptr_layer2_is_bg = l2bg, blocks_screen_to_place_next_object_bak = scrbak;
  g_collect_info_ready = true;
  if (getenv("SMW_COLLECT_DUMP"))
    DumpCatalog(walks);
  free(g_rooms);
  g_rooms = NULL;
}
