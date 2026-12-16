#ifndef SMW_SMW_COLLECT_H_
#define SMW_SMW_COLLECT_H_

// Collectibles for SMW (dragon coins, completion marks, checklist). Settings live in the
// ini's [Collectibles] section (g_config.collect_*), each off by default. With every
// setting off none of this code changes game state or draws anything.

#include "types.h"
#include "collect.h"

struct Ppu;
struct Canvas;

enum {
  kCollectCoins_Off = 0,     // no per-coin memory
  kCollectCoins_Vanilla = 1, // remember coins (marks, HUD, banner), coins appear as usual
  kCollectCoins_Ghost = 2,   // remembered coins stay taken and show as ghosts
  kCollectCoins_Hidden = 3,  // remembered coins stay taken and are not drawn
  kCollectCoins_Found = 4,   // remembered coins stay in the level, grabbable, drawn as "found" (spike)
};

// Parses Off / Vanilla / Ghost / Hidden / Found (any case).
bool SmwCollect_ParseCoinsMode(const char *s, uint8 *out);

// After the config is read: loads the sidecar (saves/<title>.collect).
void SmwCollect_Init(const char *title);
// True when any [Collectibles] setting is on.
bool SmwCollect_Active(void);

// Game hooks (C side).
void SmwCollect_OnLoadLevel(uint16 level);      // LoadLevel chose this room
void SmwCollect_OnFileChosen(uint8 file, bool has_save);  // file select
void SmwCollect_OnSave(uint8 file);             // the game wrote this file to SRAM
void SmwCollect_OnErase(uint8 file);            // the game erased this file

// Frame hooks (common_rtl.c). BeforeFrame applies the RAM changes the remembered coins
// ask for at the start of the frame, through the replay log, so the ROM cross-check and a
// replay both see them as input. AfterFrame watches what the frame did.
void SmwCollect_BeforeFrame(void);
void SmwCollect_AfterFrame(bool is_replay);
// The checklist overlay: true when it owns this frame's input (the game does not run).
bool SmwCollect_FilterFrame(uint32 inputs);

// Before the PPU draws the frame: leaves the game's dragon coin icons out of the
// status bar when the HUD count replaces them (put back by SmwCollect_Draw).
void SmwCollect_BeforeDraw(struct Ppu *ppu);
// Canvas rows the status bar covers this frame (0: none); ghosts stay below them.
void SmwCollect_SetHudBottom(int row);
// Draws ghosts, the HUD row, the banner coins and the checklist over the finished frame.
// canvas: the picture's top-left pixel; (view_x, view_y): the native view's corner in it.
void SmwCollect_Draw(struct Ppu *ppu, uint8 *canvas, int pitch, int cw, int ch, int view_x, int view_y);

// --- shared between the smw_collect*.c files ---

typedef struct SmwCollectRoom {
  bool known;
  uint8 layout[4];   // level mode, screens, layout flags, LM height / 16 when it loaded
  uint8 translevel;
  uint16 room;
  int count;
  uint16 addr[kCollectLevelCoinsMax];
  int16 x[kCollectLevelCoinsMax], y[kCollectLevelCoinsMax];  // top-left, level pixels
  uint8 state[kCollectLevelCoinsMax];  // kRoomCoin_*
} SmwCollectRoom;

enum {
  kRoomCoin_Present = 0,   // in the level, collectible
  kRoomCoin_Removed = 1,   // remembered from an earlier visit; taken out of the level
  kRoomCoin_Remembered = 2, // remembered, but left in the level (Vanilla)
  kRoomCoin_Taken = 3,     // taken on this visit
};

extern SmwCollectRoom g_collect_room;
extern CollectLevelInfo g_collect_info[kCollectTranslevels];
extern bool g_collect_info_ready;
extern CollectFile g_collect_live;   // the current file's coins, including unsaved ones
extern int g_collect_live_file;      // 0-2, or -1 outside a game

// Catalog (smw_collect_catalog.c): what each overworld level holds, from its rooms.
void SmwCollect_BuildCatalog(void);
// Map16 scan of the room in RAM: dragon coin top tiles, a 3-up moon, 1-up checkpoints.
typedef struct SmwRoomScan {
  int coins;
  uint16 coin_addr[kCollectLevelCoinsMax];
  bool moon, checkpoints;
} SmwRoomScan;
void SmwCollect_ScanRoom(SmwRoomScan *out);
// The room's level pixels for a Map16 address of layer 1; false when not in layer 1.
bool SmwCollect_AddrToPos(uint16 addr, int *x, int *y);
// The level's name as BG3 tile numbers (19 tiles, 0x100-based), or false when the ROM
// has none.
bool SmwCollect_LevelName(int translevel, uint8 out[19]);

// Exits found (the game's counter) and the total, for the checklist and the tracker.
void SmwCollect_ExitTotals(int *found, int *total);
// Marks for one level with the current file and RAM.
CollectMarks SmwCollect_MarksFor(int translevel);

// Extension points for other modules (the dependency runs one way: they register here).
//
// SmwCollect_ChecklistAddProvider: `lines` is called each time the checklist opens; it
// writes up to `max` lines (each at most 31 characters, NUL-terminated) into out and
// returns how many it wrote. The lines show as a section at the top of the list, in the
// game's status font (A-Z, 0-9, space and . , - ! ; lower case shows as upper case,
// '*' as the star, anything else as a blank), wrapped at spaces to the row width and
// paged with the levels. Up to kSmwCollectMaxProviders providers, shown in the order
// they were added; adding the same function twice keeps one.
enum { kSmwCollectMaxProviders = 4, kSmwCollectMaxExtraLines = 48 };
void SmwCollect_ChecklistAddProvider(int (*lines)(char out[][32], int max));
// SmwCollect_SetTrackerPublisher: with Tracker on, each tracker state also goes to
// publish("collectibles", json), beside the log file (same JSON, without the "[frame] "
// prefix). NULL turns it off.
void SmwCollect_SetTrackerPublisher(void (*publish)(const char *topic, const char *json));

// Found coins (smw_collect_found.c, spike): the look of a remembered coin that stays in
// the level (style A silver, B hollow with sparkles, C silver with grab feedback).
void SmwCollect_FoundBeforeFrame(void);
void SmwCollect_FoundTaken(int room_index);
void SmwCollect_DrawFound(struct Canvas *c, struct Ppu *ppu, int view_x, int view_y);

// The checklist overlay (smw_collect_list.c): its levels in order; returns the count.
bool SmwCollect_ChecklistOpen(void);
int SmwCollect_ChecklistItems(int *items);
// The second-screen tracker (smw_collect_tracker.c, spike).
void SmwCollect_TrackerTick(void);

#endif  // SMW_SMW_COLLECT_H_
