#ifndef SMW_SMW_QOL_H_
#define SMW_SMW_QOL_H_

// Enhancements for SMW: the game side of qol.h. Each feature lives in its own
// smw_qol_<feature>.c; this file's hooks call them. With every setting Off none of them
// changes game state or draws anything.
//
// How a feature changes the game without the ROM cross-check (RM_BOTH) diverging:
// - Between frames: SmwQol_ApplyRecorded runs game routines on RAM before a frame and
//   records every changed byte in the replay log as patch bytes. Both the ROM and the C
//   code then run that frame from the same RAM, and a replay applies the same bytes.
// - Inside a frame: a hook in the game's C code changes what it does. The ROM does not
//   have the hook, so the frame runs C only (SmwQol_WantMineOnly), as screen shape does.

#include "types.h"
#include "qol.h"

struct Ppu;

// After the config is read: loads the sidecar (saves/<title>.qol).
void SmwQol_Init(const char *title);
// True when the next frame must run as C only (a hook will change it).
bool SmwQol_WantMineOnly(void);
// Frame hooks (common_rtl.c). BeforeFrame runs between frames, outside replays.
void SmwQol_BeforeFrame(void);
void SmwQol_AfterFrame(bool is_replay);
// The companion port's waiting requests (before the frame, also when the game waits).
void SmwQol_ServicePort(void);
// Draws the enhancements' overlays over the finished frame (canvas: the picture's top-left
// pixel, cw x ch; (view_x, view_y): the native view's corner in it).
void SmwQol_Draw(struct Ppu *ppu, uint8 *canvas, int pitch, int cw, int ch, int view_x, int view_y);
// True while the frontend should run the game's frames back to back, unseen (main.c).
bool SmwQol_WantFastForward(void);
// Game hooks (C side).
void SmwQol_OnSave(uint8 file);  // SaveGame wrote this file to SRAM
// Draws the enhancements' overlays over the finished frame (canvas: the picture's top-left
// pixel, cw x ch; (view_x, view_y): the native view's corner in it).
void SmwQol_Draw(struct Ppu *ppu, uint8 *canvas, int pitch, int cw, int ch, int view_x, int view_y);
bool SmwQol_SaveEveryExit(void);  // OwProcess02_HandleLevelBeaten: treat this exit as a save tile
// True while the frontend should run the game's frames back to back, unseen (SkipTally,
// smw_qol_tally.c).
bool SmwQol_WantFastForward(void);
bool SmwQolTally_WantFastForward(void);
void SmwQolTally_AfterFrame(void);
void SmwQol_OnFileChosen(uint8 file, bool has_save);  // file select
void SmwQol_OnErase(uint8 file);  // the game erased this file
// Game frames the frontend runs unseen before the next one (MapSpeed).
int SmwQol_ExtraFrames(void);
bool SmwQol_SaveEveryExit(void);  // OwProcess02_HandleLevelBeaten: treat this exit as a save tile

// --- shared between the smw_qol*.c files ---

extern QolSave g_qol_save;
void SmwQol_WriteSidecar(void);
// Runs fn on RAM between frames and records the changed bytes (see above).
void SmwQol_ApplyRecorded(void (*fn)(void *ctx), void *ctx);

// Continue (smw_qol_continue.c).
void SmwQolContinue_BeforeFrame(void);
void SmwQolContinue_AfterFrame(void);
int SmwQolContinue_NewestFile(void);
// Toast (smw_qol_toast.c).
struct Canvas;
void SmwQolToast_Show(const char *text);
void SmwQolToast_Tick(void);
bool SmwQolToast_Visible(void);
void SmwQolToast_Draw(struct Ppu *ppu, struct Canvas *c);

// Save after every exit (smw_qol_save.c).
bool SmwQolSave_WantMineOnly(void);
void SmwQolSave_BeforeFrame(void);
// Retry (smw_qol_retry.c).
void SmwQolRetry_BeforeFrame(void);
void SmwQolRetry_TestAid(void);

// Skip intro and seen messages (smw_qol_messages.c).
bool SmwQolMessages_WantFastForward(void);
void SmwQolMessages_BeforeFrame(void);
void SmwQolMessages_TestAid(void);
void SmwQolMessages_AfterFrame(void);
void SmwQolMessages_OnFileChosen(uint8 file, bool has_save);
void SmwQolMessages_OnErase(uint8 file);
// Faster map walking (smw_qol_mapspeed.c).
int SmwQolMapSpeed_ExtraFrames(void);
// Exit any level from pause (smw_qol_exit.c).
void SmwQolExit_BeforeFrame(void);
// Rewind (smw_qol_rewind.c). StepBack loads the state before; false when there is none.
void SmwQolRewind_AfterFrame(void);
bool SmwQolRewind_StepBack(void);
void SmwQolRewind_Resume(void);
void SmwQolRewind_Restart(void);

// The options menu (smw_qol_menu.c). FilterFrame: true while it owns the input (the game
// then runs with no button pressed).
struct Canvas;
bool SmwQolMenu_FilterFrame(uint32 inputs);
bool SmwQolMenu_Open(void);
void SmwQolMenu_Draw(struct Ppu *ppu, struct Canvas *c);
void SmwQolMenu_DrawWait(uint8 *pixels, int pitch, int w, int h, bool guest, unsigned seconds);
// HUD options (smw_qol_hud.c): hidden status bar tiles around the PPU's draw.
void SmwQolHud_BeforeDraw(struct Ppu *ppu);
void SmwQolHud_AfterDraw(struct Ppu *ppu);

// Play time (smw_qol_playtime.c).
struct Canvas;
void SmwQolPlayTime_OnFileChosen(uint8 file, bool has_save);
void SmwQolPlayTime_AfterFrame(void);
int SmwQolPlayTime_ChecklistLines(char out[][32], int max);
void SmwQolPlayTime_Draw(struct Ppu *ppu, struct Canvas *c, int view_x, int view_y);

// Toast (smw_qol_toast.c).
void SmwQolToast_Show(const char *text);
void SmwQolToast_Tick(void);
bool SmwQolToast_Visible(void);
void SmwQolToast_Draw(struct Ppu *ppu, struct Canvas *c);

// Achievements (smw_qol_achievements.c).
void SmwQolAchievements_OnFileChosen(uint8 file, bool has_save);
void SmwQolAchievements_AfterFrame(void);
void SmwQolAchievements_Restart(void);
int SmwQolAchievements_ChecklistLines(char out[][32], int max);
int SmwQolAchievements_List(int max, const char **titles, bool *unlocked);

// Save after every exit (smw_qol_save.c).
bool SmwQolSave_WantMineOnly(void);
void SmwQolSave_BeforeFrame(void);
// Audio options (smw_qol_audio.c): per-voice gains before each block of samples.
struct SpcPlayer;
void SmwQolAudio_BeforeSamples(struct SpcPlayer *p);
// Companion port (smw_qol_companion.c).
void SmwQolCompanion_Start(const char *title);
void SmwQolCompanion_BeforeFrame(void);
// After the game state was loaded from a rewind: what follows the state (achievement
// deltas) starts over.
void SmwQol_AfterStateLoad(void);
void SmwQolMapSpeed_AfterFrame(void);

#endif  // SMW_SMW_QOL_H_
