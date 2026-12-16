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
  bool continue_latest;  // Continue: start in the newest save
  bool save_every_exit;  // SaveAfterLevel: save after every cleared exit, no prompt
  bool retry;  // Retry: a death restarts the level at once
  bool skip_tally;  // SkipTally: the goal sequence ends right after the tape
  bool skip_intro;       // SkipIntro: no Nintendo Presents wait, no intro scene in a new game
  bool skip_seen_messages;  // SkipSeenMessages: a message read before closes on its own
  uint8_t map_speed;  // MapSpeed: 1 (the game's) to 4 times the overworld walking speed
  bool exit_anywhere;  // ExitAnywhere: Start+Select leaves any level, not only beaten ones
  bool rewind;              // Rewind: hold the Rewind button to step the game back
  uint8_t rewind_seconds;   // RewindSeconds: how far back (1-60, 10 when unset)
  uint8_t hud;       // Hud: Normal, Minimal (lives, item box, time, coins) or Hidden
  uint8_t hud_hide;  // HudHide: groups hidden on top of Hud (kQolHud_* bits)
  bool play_time;        // PlayTime: count play time per save file, show it in the file select
  bool save_every_exit;  // SaveAfterLevel: save after every cleared exit, no prompt
  bool achievements;     // Achievements: evaluate the local set (and AchievementSet) locally
  char achievement_set[256];  // AchievementSet: a RetroAchievements game data file, or empty
enum { kQolCrt_Off = 0, kQolCrt_Scanlines = 1, kQolCrt_Crt = 2 };

typedef struct QolConfig {
  uint8_t crt;  // Crt: Off, Scanlines or Crt (mask and curvature)
  bool native_toggle;  // NativeToggle: the NativeFrame button shows the 256x224 view alone
  uint8_t music_volume;  // MusicVolume: 0-100 (%)
  uint8_t sfx_volume;    // SfxVolume: 0-100 (%)
  bool mono;             // Mono: left and right the same
  bool companion_port;    // CompanionPort: serve a second-screen companion on a local socket
  bool companion_writes;  // CompanionWrites: allow a companion to write after it asks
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

// Toast placement (layout.md): bottom centre of the picture (canvas cw x ch game pixels),
// the game's own 16 px inset from the edge, a box of `chars` 8 px glyphs plus padding.
// The box never leaves the picture: on a narrow picture it shrinks to the picture.
typedef struct QolRect { int x, y, w, h; } QolRect;
enum { kQolToastPad = 4, kQolToastInset = 16 };
QolRect Qol_ToastPlan(int cw, int ch, int chars);
// The HUD groups hidden by Hud and HudHide together (kQolHud_* bits).
uint8_t Qol_HudHidden(void);
// Audio: the voice gain for a volume in percent (256 = unchanged; 0-100), and Mono over
// a block of interleaved stereo samples.
uint16_t Qol_VolumeGain(uint8_t percent);
void Qol_MixMono(int16_t *samples, int frames);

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
