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

// --- shared between the smw_qol*.c files ---

extern QolSave g_qol_save;
void SmwQol_WriteSidecar(void);
// Runs fn on RAM between frames and records the changed bytes (see above).
void SmwQol_ApplyRecorded(void (*fn)(void *ctx), void *ctx);

// Rewind (smw_qol_rewind.c). StepBack loads the state before; false when there is none.
void SmwQolRewind_AfterFrame(void);
bool SmwQolRewind_StepBack(void);
void SmwQolRewind_Resume(void);
// After the game state was loaded from a rewind: what follows the state (achievement
// deltas) starts over.
void SmwQol_AfterStateLoad(void);

#endif  // SMW_SMW_QOL_H_
