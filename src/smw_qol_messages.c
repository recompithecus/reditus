// Skip the intro (SkipIntro) and seen messages (SkipSeenMessages).
//
// SkipIntro: the "Nintendo Presents" wait ends at once, and a new game goes straight to
// the overworld instead of the intro scene. The intro scene ends in the game with
// DisplayMessage_ExitToOverworldNoEvent (intro flag 0, exit action 0, and the overworld
// player's Y set for the march unless Lunar Magic turns that off); those same writes are
// made, between frames, just before the game would load the intro, so the game state is
// the one the intro leaves.
//
// SkipSeenMessages: a message box read before, in this save file, closes on its own. Its
// frames run back to back unseen (SmwQol_WantFastForward), and once it is fully open the
// box is closed the way a button press closes it (flag_message_window_size_change_direction
// set, between frames). The switch palaces' messages (they end the level) and the intro's
// are left alone. A message counts as read once it is fully open. Its id is the text the
// game picks (LmHook_DisplayMessage): 2 * overworld level + message - 1, and 1 for the
// special message 3. "Seen" lives per save file in the sidecar.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "smw_qol.h"
#include "funcs.h"
#include "smw_rtl.h"
#include "variables.h"
#include "assets/smw_assets.h"

enum {
  kModeShowNintendoPresents = 0x01,
  kModeLoadOverworld = 0x0c,
  kModeInLevel = 0x14,
  kIntroNewGame = 0xe9,
  kMessageOpen = 0x50,  // timer_wait_before_message_window_size_change when fully open
  kIntroMarchY = 0x8e,
};

static QolFileState g_live;  // the current file's state, including what is not saved yet
static int g_live_file = -1;
// The open message was read before it opened (latched when it opens, so the visit that
// reads it first shows it in full).
static bool g_skip_open;
static uint8 g_prev_message;

static int MessageId(void) {
  return misc_display_message == 3 ? 1 : 2 * ow_level_number_lo + misc_display_message - 1;
}

static bool Seen(int id) {
  return id >= 0 && id < kQolSeenMessages && (g_live.seen[id >> 3] >> (id & 7) & 1);
}

static bool MessageWithEffects(void) {
  return misc_intro_level_flag != 0 || misc_color_of_palace_switch_pressed1 != 0;
}

static bool SeenMessageActive(void) {
  return misc_game_mode == kModeInLevel && misc_display_message != 0 && !MessageWithEffects() && g_skip_open;
}

bool SmwQolMessages_WantFastForward(void) {
  return g_qol.skip_seen_messages && g_live_file >= 0 && SeenMessageActive();
}

static void EndIntro(void *ctx) {
  // As DisplayMessage_ExitToOverworldNoEvent at the end of the intro scene.
  if (!HAS_LM_FEATURE(kLmFeature_DontSetYposForIntroMarch))
    LOBYTE(get_PointU16(ow_players_pos, 0)->y) = kIntroMarchY;
  misc_intro_level_flag = 0;
  misc_exit_level_action = 0;
}

static void EndPresentsWait(void *ctx) {
  timer_title_screen_input_timer = 1;
}

static void CloseMessage(void *ctx) {
  flag_message_window_size_change_direction = 1;
}

static void OpenMessage(void *ctx) {
  misc_display_message = 1;  // what an info block writes
}

// Test aid, off unless set: SMW_TEST_MESSAGE_AT=F[.F...] opens the level's message 1 at
// logic frame F, as an info block does (between frames, recorded). Any non-digit
// separates the frames.
void SmwQolMessages_TestAid(void) {
  static const char *at;
  static bool read;
  if (!read)
    read = true, at = getenv("SMW_TEST_MESSAGE_AT");
  for (const char *w = at; w && *w;) {
    char *end;
    long f = strtol(w, &end, 10);
    if (end == w) {
      w++;
      continue;
    }
    w = end;
    if (f == snes_frame_counter && misc_game_mode == kModeInLevel && !misc_display_message)
      SmwQol_ApplyRecorded(&OpenMessage, NULL);
  }
}

void SmwQolMessages_BeforeFrame(void) {
  if (g_qol.skip_intro) {
    if (misc_game_mode == kModeShowNintendoPresents && timer_title_screen_input_timer > 1)
      SmwQol_ApplyRecorded(&EndPresentsWait, NULL);
    if (misc_game_mode == kModeLoadOverworld && misc_intro_level_flag == kIntroNewGame) {
      SmwQol_ApplyRecorded(&EndIntro, NULL);
      fprintf(stderr, "qol: intro skipped at frame %d\n", snes_frame_counter);
    }
  }
  if (g_qol.skip_seen_messages && g_live_file >= 0 && SeenMessageActive() &&
      timer_wait_before_message_window_size_change == kMessageOpen && !flag_message_window_size_change_direction) {
    SmwQol_ApplyRecorded(&CloseMessage, NULL);
    fprintf(stderr, "qol: seen message %d closed at frame %d\n", MessageId(), snes_frame_counter);
  }
}

void SmwQolMessages_AfterFrame(void) {
  if (misc_display_message && !g_prev_message)
    g_skip_open = Seen(MessageId());
  else if (!misc_display_message)
    g_skip_open = false;
  g_prev_message = misc_display_message;
  if (!g_qol.skip_seen_messages || g_live_file < 0 || misc_game_mode != kModeInLevel || !misc_display_message ||
      timer_wait_before_message_window_size_change != kMessageOpen || flag_message_window_size_change_direction)
    return;
  int id = MessageId();
  if (id < 0 || id >= kQolSeenMessages || Seen(id))
    return;
  g_live.seen[id >> 3] |= 1 << (id & 7);
  g_qol_save.file[g_live_file].seen[id >> 3] |= 1 << (id & 7);
  SmwQol_WriteSidecar();
  fprintf(stderr, "qol: message %d read (file %c)\n", id, 'A' + g_live_file);
}

void SmwQolMessages_OnFileChosen(uint8 file, bool has_save) {
  if (file >= kQolFiles)
    return;
  g_live_file = file;
  // A file with no save starts with nothing read (an old record there is stale).
  if (!has_save)
    memset(g_qol_save.file[file].seen, 0, sizeof(g_qol_save.file[file].seen));
  g_live = g_qol_save.file[file];
}

void SmwQolMessages_OnErase(uint8 file) {
  if (file >= kQolFiles)
    return;
  memset(g_qol_save.file[file].seen, 0, sizeof(g_qol_save.file[file].seen));
  if ((int)file == g_live_file)
    memset(&g_live, 0, sizeof(g_live));
}
