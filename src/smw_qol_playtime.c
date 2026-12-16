// Play time (PlayTime): per save file, counted in game frames while the game is played
// (on the map or in a level, not paused, not in the title or the file select), kept in
// the sidecar, and shown in the file select beside each file as hours and minutes
// ("2H05", the 5 columns left of the line), in the game's font.
//
// The count is in the sidecar's "time" line of the file, written when the game saves the
// file and every minute of play (so a quit loses at most a minute). A file with no save
// starts at zero. Drawing reads state only; the count runs in game frames, so motion
// interpolation shows the same text on every refresh.
#include <stdio.h>
#include <string.h>

#include "smw_qol.h"
#include "smw_collect_draw.h"
#include "smw_rtl.h"
#include "variables.h"

enum {
  kModeFileSelect = 0x08,
  kModeEraseFile = 0x09,
  kModePlayerSelect = 0x0a,
  kModeShowOverworld = 0x0e,
  kModeFadeToLevel = 0x0f,
  kModeInLevel = 0x14,
  kWriteEvery = 3600,  // frames: a minute
  kFramesPerMinute = 3606,  // 60.0988 frames a second
};

// Where each file's line is in the file select (BG3 tile rows of the native view,
// measured: "MARIO A ... 1" at row 15, B 17, C 19; "EMPTY" ends at column 26) and the
// column the time starts at, after the exit count or EMPTY.
static const uint8 kFileRow[kQolFiles] = { 15, 17, 19 };
enum { kTimeCol = 27 };

static int g_file = -1;
static int g_unsaved;

void SmwQolPlayTime_OnFileChosen(uint8 file, bool has_save) {
  if (file >= kQolFiles)
    return;
  g_file = file;
  if (!has_save)
    g_qol_save.file[file].play_frames = 0;
}

static bool Playing(void) {
  uint8 m = misc_game_mode;
  if (m == kModeShowOverworld)
    return !flag_pause;
  return m >= kModeFadeToLevel && m <= kModeInLevel && !flag_pause;
}

void SmwQolPlayTime_AfterFrame(void) {
  if (g_file < 0 || !Playing())
    return;
  g_qol_save.file[g_file].play_frames++;
  if (++g_unsaved >= kWriteEvery) {
    g_unsaved = 0;
    SmwQol_WriteSidecar();
  }
}

static int FontTile(char ch) {
  if (ch >= '0' && ch <= '9') return ch - '0';
  if (ch >= 'A' && ch <= 'Z') return 0x0a + ch - 'A';
  return 0xfc;
}

void SmwQolPlayTime_Draw(struct Ppu *ppu, Canvas *c, int view_x, int view_y) {
  uint8 m = misc_game_mode;
  if (m != kModeFileSelect && m != kModeEraseFile && m != kModePlayerSelect)
    return;
  static const uint16 kWhite[4] = { 0, 0x0000, 0x5ef7, 0x7fff };
  for (int f = 0; f < kQolFiles; f++) {
    uint64_t minutes = g_qol_save.file[f].play_frames / kFramesPerMinute;
    if (!minutes && !g_qol_save.file[f].play_frames)
      continue;
    char text[16];
    if (minutes >= 100 * 60)
      snprintf(text, sizeof(text), "99H+");
    else
      snprintf(text, sizeof(text), "%dH%02d", (int)(minutes / 60), (int)(minutes % 60));
    for (int i = 0; text[i]; i++)
      Collect_DrawGlyph(c, ppu, view_x + (kTimeCol + i) * 8, view_y + kFileRow[f] * 8, FontTile(text[i]), kWhite,
                        kGlyph_Normal, 15);
  }
}

// The checklist's play time line (SmwCollect_ChecklistAddProvider): "PLAYED 2H05M" for the
// file being played. The checklist font has A-Z, 0-9 and space, so no colon.
int SmwQolPlayTime_ChecklistLines(char out[][32], int max) {
  if (g_file < 0 || max < 1)
    return 0;
  uint64_t minutes = g_qol_save.file[g_file].play_frames / kFramesPerMinute;
  if (minutes >= 100 * 60)
    snprintf(out[0], 32, "PLAYED 99H59M OR MORE");
  else
    snprintf(out[0], 32, "PLAYED %dH%02dM", (int)(minutes / 60), (int)(minutes % 60));
  return 1;
}
