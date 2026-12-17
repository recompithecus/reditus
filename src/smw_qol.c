#include "netplay.h"
// Enhancements for SMW: sidecar, the between-frame recorder and the hook dispatch.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "smw_qol.h"
#include "smw_settings.h"
#include "common_rtl.h"
#include "smw_rtl.h"
#include "smw_collect.h"
#include "smw_screen_shape.h"
#include "smw_collect_draw.h"
#include "variables.h"

QolSave g_qol_save;
static char g_path[96], g_path_tmp[100], g_path_bak[100];

void SmwQol_WriteSidecar(void) {
  if (net_guest) return;
  static char buf[kQolFiles * (kQolSeenMessages / 4 + kQolMaxUnlocks * 16 + 64) + 64];
  size_t n = Qol_Serialize(&g_qol_save, buf, sizeof(buf));
  FILE *f = n ? fopen(g_path_tmp, "wb") : NULL;
  if (!f) {
    fprintf(stderr, "qol: unable to write %s\n", g_path_tmp);
    return;
  }
  bool ok = fwrite(buf, 1, n, f) == n;
  ok &= fclose(f) == 0;
  if (!ok) {
    fprintf(stderr, "qol: unable to write %s\n", g_path_tmp);
    return;
  }
  rename(g_path, g_path_bak);
  if (rename(g_path_tmp, g_path) != 0)
    fprintf(stderr, "qol: unable to replace %s\n", g_path);
}

static void LoadSidecar(void) {
  memset(&g_qol_save, 0, sizeof(g_qol_save));
  g_qol_save.last_file = -1;
  FILE *f = fopen(g_path, "rb");
  if (!f)
    return;
  static char buf[kQolFiles * (kQolSeenMessages / 4 + kQolMaxUnlocks * 16 + 64) + 64];
  size_t n = fread(buf, 1, sizeof(buf) - 1, f);
  fclose(f);
  buf[n] = 0;
  if (!Qol_Parse(buf, &g_qol_save)) {
    fprintf(stderr, "qol: %s is not a sidecar this build reads; it stays untouched until the next save\n", g_path);
    g_qol_save.last_file = -1;
  }
}

void SmwQol_Init(const char *title) {
  snprintf(g_path, sizeof(g_path), "saves/%s.qol", title);
  snprintf(g_path_tmp, sizeof(g_path_tmp), "%s.tmp", g_path);
  snprintf(g_path_bak, sizeof(g_path_bak), "%s.bak", g_path);
  if (!net_guest) LoadSidecar();
  if (g_qol.companion_port)
    SmwQolCompanion_Start(title);
  // Lines in the collectibles' checklist (it shows them when its Checklist is on).
  if (g_qol.play_time)
    SmwCollect_ChecklistAddProvider(&SmwQolPlayTime_ChecklistLines);
  if (g_qol.achievements)
    SmwCollect_ChecklistAddProvider(&SmwQolAchievements_ChecklistLines);
}

void SmwQol_ApplyRecorded(void (*fn)(void *ctx), void *ctx) {
  static uint8 before[0x20000];
  memcpy(before, g_ram, sizeof(before));
  fn(ctx);
  // Record each run of changed bytes; a run never crosses a 64 KB bank (the log's
  // address holds 16 bits and a bank bit).
  for (uint32 i = 0; i < sizeof(before);) {
    if (g_ram[i] == before[i]) {
      i++;
      continue;
    }
    uint32 j = i + 1;
    while (j < sizeof(before) && (j & 0xffff) != 0 && g_ram[j] != before[j])
      j++;
    RtlRecordPatchByte(&g_ram[i], (int)(j - i));
    i = j;
  }
}

void SmwQol_ServicePort(void) {
  if (g_qol.companion_port)
    SmwQolCompanion_BeforeFrame();
  Settings_Tick();
}

bool SmwQol_WantMineOnly(void) {
  bool shape = SmwScreenShape_WantMineOnly();  // latched every frame: always ask it
  return shape || (g_qol.save_every_exit && SmwQolSave_WantMineOnly());
}

int SmwQol_ExtraFrames(void) {
  return SmwQolMapSpeed_ExtraFrames();
}

void SmwQol_BeforeFrame(void) {
  if (g_qol.continue_latest)
    SmwQolContinue_BeforeFrame();
  if (g_qol.save_every_exit)
    SmwQolSave_BeforeFrame();
  SmwQolRetry_TestAid();
  if (g_qol.retry)
    SmwQolRetry_BeforeFrame();
  SmwQolMessages_TestAid();
  if (g_qol.skip_intro || g_qol.skip_seen_messages)
    SmwQolMessages_BeforeFrame();
  if (g_qol.exit_anywhere)
    SmwQolExit_BeforeFrame();
}

bool SmwQol_WantFastForward(void) {
  return (g_qol.skip_tally && SmwQolTally_WantFastForward()) || (g_qol.skip_seen_messages && SmwQolMessages_WantFastForward());
}

void SmwQol_AfterStateLoad(void) {
  SmwScreenShape_Relatch();  // the kind of screen from the loaded mode, at once
  if (g_qol.achievements)
    SmwQolAchievements_Restart();
}

void SmwQol_AfterFrame(bool is_replay) {
  if (g_qol.continue_latest)
    SmwQolContinue_AfterFrame();
  SmwQolToast_Tick();
  SmwQolTally_AfterFrame();
  if (g_qol.skip_seen_messages)
    SmwQolMessages_AfterFrame();
  if (g_qol.rewind)
    SmwQolRewind_AfterFrame();
  if (g_qol.play_time)
    SmwQolPlayTime_AfterFrame();
  if (g_qol.achievements)
    SmwQolAchievements_AfterFrame();
  SmwQolMapSpeed_AfterFrame();
}

void SmwQol_Draw(struct Ppu *ppu, uint8 *canvas, int pitch, int cw, int ch, int view_x, int view_y) {
  Canvas c = { canvas, pitch, cw, ch };
  SmwQolToast_Draw(ppu, &c);
  SmwQolMenu_Draw(ppu, &c);  // on top: the game waits while it is open
  // Play time shows in the collectibles' checklist (its line provider), not over the file
  // select: title shape moves the file select's text away from the native view's grid.
}

// True when any [Enhancements] setting that keeps sidecar state is on.
static bool KeepsSidecar(void) {
  return g_qol.continue_latest || g_qol.skip_seen_messages || g_qol.play_time || g_qol.achievements;
}

void SmwQol_OnFileChosen(uint8 file, bool has_save) {
  if (g_qol.skip_seen_messages)
    SmwQolMessages_OnFileChosen(file, has_save);
  if (g_qol.play_time)
    SmwQolPlayTime_OnFileChosen(file, has_save);
  if (g_qol.achievements)
    SmwQolAchievements_OnFileChosen(file, has_save);
}

void SmwQol_OnErase(uint8 file) {
  if (!KeepsSidecar() || file >= kQolFiles)
    return;
  SmwQolMessages_OnErase(file);
  if (g_qol_save.last_file == file)
    g_qol_save.last_file = -1;
  SmwQol_WriteSidecar();
}

void SmwQol_OnSave(uint8 file) {
  if (file >= kQolFiles || !KeepsSidecar())
    return;
  g_qol_save.last_file = file;
  SmwQol_WriteSidecar();
}
