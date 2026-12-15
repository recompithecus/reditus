#ifndef SMW_QOL_H_
#define SMW_QOL_H_

// Enhancements: opt-in quality-of-life settings, each Off by default. The ini's
// [Enhancements] section holds them (g_qol); each key also has a one-launch flag
// (--continue, --retry On, ...). Pure: no SDL and no game state, so tests link it alone.

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum {
  kQolFiles = 3,          // save files A, B, C
  kQolSidecarVersion = 1,
  kQolSeenMessages = 1024,  // message ids: room (0x000-0x1FF) * 2 + message (0 or 1)
  kQolMaxUnlocks = 256,     // achievements unlocked per save file
};

// HUD groups (HudHide), one bit each.
enum {
  kQolHud_Lives = 1 << 0,
  kQolHud_Bonus = 1 << 1,       // bonus stars
  kQolHud_Item = 1 << 2,        // the item box and its item
  kQolHud_Time = 1 << 3,
  kQolHud_Coins = 1 << 4,
  kQolHud_Score = 1 << 5,
  kQolHud_YoshiCoins = 1 << 6,  // dragon coins
  kQolHud_All = (1 << 7) - 1,
};
enum { kQolHudNormal = 0, kQolHudMinimal = 1, kQolHudHidden = 2 };

typedef struct QolConfig {
  uint8_t hud;       // Hud: Normal, Minimal (lives, item box, time, coins) or Hidden
  uint8_t hud_hide;  // HudHide: groups hidden on top of Hud (kQolHud_* bits)
} QolConfig;

extern QolConfig g_qol;

// One [Enhancements] key. False when the key or the value is unknown.
bool Qol_SetKey(const char *key, const char *value);
// One-launch flags. Qol_TakeFlag looks at argv[0] (and argv[1] when it is a value) and
// returns how many arguments it used, 0 when argv[0] is not an enhancement flag, or -1
// when the value is bad (msg says why). The overrides wait until Qol_ApplyFlags, after the
// ini is read, so a flag wins for that launch and the ini is never written.
int Qol_TakeFlag(int argc, char **argv, char *msg, size_t msg_size);
void Qol_ApplyFlags(void);
// "On"/"Off" style values (On, Off, 1, 0, true, false, yes, no; any case).
bool Qol_ParseBool(const char *s, bool *out);

// The HUD groups hidden by Hud and HudHide together (kQolHud_* bits).
uint8_t Qol_HudHidden(void);

// The sidecar beside the game's save (saves/<title>.qol): per save file state that the
// .srm cannot hold, so the .srm stays byte for byte the game's own.
typedef struct QolFileState {
  uint8_t seen[kQolSeenMessages / 8];  // message boxes read
  uint64_t play_frames;                // play time in game frames (60.0988/s)
  int unlocks;                         // achievements unlocked, in unlock order
  uint32_t unlock_id[kQolMaxUnlocks];
} QolFileState;

typedef struct QolSave {
  int last_file;  // the file the game saved last (0-2), or -1
  QolFileState file[kQolFiles];
} QolSave;

// Text: "smw-qol <version>", then "last-file N", then "file A".."file C" sections with
// "seen HEX", "time FRAMES" and "unlock ID" lines. Serialize returns the length written
// (excluding the NUL), or 0 when cap is too small. Parse returns false (and leaves *out
// cleared) for text of a version this code does not read; unknown lines are skipped.
size_t Qol_Serialize(const QolSave *s, char *buf, size_t cap);
bool Qol_Parse(const char *text, QolSave *out);
void Qol_ClearFile(QolFileState *f);

#endif  // SMW_QOL_H_
