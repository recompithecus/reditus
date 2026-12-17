#ifndef SMW_COLLECT_H_
#define SMW_COLLECT_H_

// Collectibles: per-coin memory for dragon (Yoshi) coins, kept in a sidecar file beside
// the game's own save, and the per-level completion marks derived from it. Pure: no SDL,
// no game state. The game side (smw_collect.c) feeds it.

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum {
  kCollectFiles = 3,          // save files A, B, C
  kCollectMaxCoins = 1024,    // coins remembered per save file
  kCollectSidecarVersion = 1,
  kCollectTranslevels = 0x60, // the overworld's level numbers ($13BF): 0x00-0x5F
  kCollectLevelCoinsMax = 16, // coins one level may hold (vanilla levels hold 5)
};

// One dragon coin's identity: the overworld level it counts for, the level (room) it
// lies in (0x000-0x1FF, Lunar Magic numbering) and the RAM address of its top Map16
// tile in that room ($7E:C800-$7E:FFFF). The game builds the same Map16 layout every
// time it loads a room, so the address is stable across visits.
typedef struct CollectCoin {
  uint8_t translevel;
  uint16_t room;
  uint16_t addr;
} CollectCoin;

typedef struct CollectFile {
  int count;
  CollectCoin coins[kCollectMaxCoins];
  uint8_t exits[15];  // observed exit event bits, indexed as in $1F02
} CollectFile;

typedef struct CollectSave {
  CollectFile file[kCollectFiles];
} CollectSave;

bool Collect_Same(CollectCoin a, CollectCoin b);
bool Collect_Has(const CollectFile *f, CollectCoin c);
// Adds c. Returns false when it is already there or the file is full.
bool Collect_Add(CollectFile *f, CollectCoin c);
void Collect_Clear(CollectFile *f);
bool Collect_RecordExit(CollectFile *file, const uint8_t *events, unsigned event);

// Sidecar text: a header line with the version, then "file A".."file C" sections with one
// "coin TT RRR AAAA" line (hex) per remembered coin. Serialize returns the length written
// (excluding the NUL), or 0 when cap is too small.
size_t Collect_Serialize(const CollectSave *s, char *buf, size_t cap);
// Returns false (and leaves *out cleared) when the text is not a sidecar of a version this
// code reads. Unknown lines inside a known version are skipped.
bool Collect_Parse(const char *text, CollectSave *out);

// What the game data says one overworld level holds. Filled by the game side from the
// levels themselves (Collect catalog).
typedef struct CollectLevelInfo {
  bool present;             // the level is on the overworld (has a tile)
  bool total_known;         // every room with coins in reach is this level's alone: coin_count is its total
  uint8_t coin_count;
  CollectCoin coins[kCollectLevelCoinsMax];  // in room order, then address order
  bool has_moon;
  bool has_hidden_1up;      // the four 1-up checkpoints
  bool has_normal_exit;     // the level's exit triggers an overworld event
  bool has_secret_exit;
  uint8_t event;            // the normal exit's event number (secret exit: event + 1)
} CollectLevelInfo;

// The game's own per-file progress in RAM, as bit arrays indexed by overworld level or
// event number.
typedef struct CollectGameFlags {
  const uint8_t *events;       // $1F02, 15 bytes
  const uint8_t *coins5;       // $1F2F, 12 bytes: all five coins taken
  const uint8_t *moons;        // $1FEE, 12 bytes
  const uint8_t *hidden_1ups;  // $1F3C, 12 bytes
  const uint8_t *tile_flags;   // $1EA2, one byte per level (bit 7: beaten)
} CollectGameFlags;

typedef struct CollectMarks {
  uint8_t coins_have, coins_total;
  bool total_known;            // coins_total is the level's real total (see CollectLevelInfo)
  uint8_t coins_any;           // coins remembered for this level in any room (an unknown total's count)
  uint16_t coin_mask;          // bit i: catalog coin i is collected
  bool coins_done;             // all coins (also when the game's own flag says so)
  bool normal_done, secret_done;
  bool moon_done, hidden_1up_done;
  bool perfect;                // everything this level has is done
} CollectMarks;

// Bit `n` of a SNES-style bit array (bit 7 of byte 0 is entry 0).
bool Collect_Bit(const uint8_t *bits, int n);

// Lines other modules add to the checklist (play time, achievements). Each line is at
// most kCollectLineChars - 1 characters and NUL-terminated.
enum { kCollectLineChars = 32 };
typedef int CollectLinesFunc(char out[][kCollectLineChars], int max);
// Calls each provider in order with the room left in out, keeps what each returns
// (clamped to 0..room, every line forced to end in NUL). Returns the lines kept.
int Collect_GatherLines(CollectLinesFunc *const *providers, int n, char out[][kCollectLineChars], int max);
// Wraps lines to `width` characters at spaces (a longer word is cut). Returns the lines
// written to out, at most max.
int Collect_WrapLines(const char in[][kCollectLineChars], int n, int width, char out[][kCollectLineChars], int max);

CollectMarks Collect_Marks(const CollectLevelInfo *info, int translevel, const CollectFile *file,
                           const CollectGameFlags *flags);

#endif  // SMW_COLLECT_H_
