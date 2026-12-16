// Unit tests for src/qol.c: the [Enhancements] keys, their one-launch flags and the
// sidecar text. Build and run: make tests/qol_test && ./tests/qol_test
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "src/qol.h"

static int g_fail;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); g_fail++; } } while (0)

static void TestCommon(void) {
  bool b;
  CHECK(Qol_ParseBool("ON", &b) && b);
  CHECK(Qol_ParseBool("no", &b) && !b);
  CHECK(!Qol_ParseBool("maybe", &b));
  CHECK(!Qol_SetKey("NoSuchKey", "On"));
  char msg[128];
  char *a[] = { "--screen-shape", "Fill" };
  CHECK(Qol_TakeFlag(2, a, msg, sizeof(msg)) == 0);
  char *r[] = { "rom.sfc" };
  CHECK(Qol_TakeFlag(1, r, msg, sizeof(msg)) == 0);
}

static void TestSidecar(void) {
  static QolSave s, t;
  memset(&s, 0, sizeof(s));
  s.last_file = 2;
  s.file[0].seen[0] = 0x81;
  s.file[0].seen[127] = 0xff;
  s.file[1].play_frames = 123456789012ull;
  s.file[2].unlocks = 2;
  s.file[2].unlock_id[0] = 7;
  s.file[2].unlock_id[1] = 4000000000u;
  static char buf[8192];
  size_t n = Qol_Serialize(&s, buf, sizeof(buf));
  CHECK(n > 0 && strncmp(buf, "smw-qol 1\n", 10) == 0);
  CHECK(Qol_Parse(buf, &t));
  CHECK(memcmp(&s, &t, sizeof(s)) == 0);
  CHECK(Qol_Serialize(&s, buf, 20) == 0);  // too small
  CHECK(!Qol_Parse("smw-qol 99\nlast-file 1\n", &t) && t.last_file == -1);
  CHECK(!Qol_Parse("garbage", &t));
  CHECK(Qol_Parse("smw-qol 1\nfuture-key 5\nlast-file 7\nfile B\ntime 9\n", &t));
  CHECK(t.last_file == -1 && t.file[1].play_frames == 9);
}

// Each feature adds the cases for its own keys here.
static void TestFeatures(void) {
  char msg[128];
  memset(&g_qol, 0, sizeof(g_qol));
  CHECK(Qol_SetKey("Continue", "On") && g_qol.continue_latest);
  CHECK(Qol_SetKey("continue", "off") && !g_qol.continue_latest);
  CHECK(!Qol_SetKey("Continue", "maybe"));
  char *a1[] = { "--continue", "rom.sfc" };
  CHECK(Qol_TakeFlag(2, a1, msg, sizeof(msg)) == 1);  // no value: On; the ROM stays
  CHECK(!g_qol.continue_latest);                       // not before the ini is read
  Qol_ApplyFlags();
  CHECK(g_qol.continue_latest);
  char *a2[] = { "--continue", "Off" };
  CHECK(Qol_TakeFlag(2, a2, msg, sizeof(msg)) == 2);
  Qol_SetKey("Continue", "On");  // the ini says On ...
  Qol_ApplyFlags();
  CHECK(!g_qol.continue_latest);  // ... the flag wins
  CHECK(Qol_SetKey("SaveAfterLevel", "On") && g_qol.save_every_exit);
  char *a[] = { "--save-after-level", "off" };
  CHECK(Qol_TakeFlag(2, a, msg, sizeof(msg)) == 2);
  Qol_ApplyFlags();
  {
    CHECK(!g_qol.skip_seen_messages && g_qol.skip_intro);
    CHECK(Qol_SetKey("PlayTime", "On") && g_qol.play_time);
    CHECK(Qol_SetKey("Achievements", "On") && g_qol.achievements);
    CHECK(Qol_SetKey("AchievementSet", "saves/ra.json") && strcmp(g_qol.achievement_set, "saves/ra.json") == 0);
    CHECK(Qol_SetKey("SaveAfterLevel", "On") && g_qol.save_every_exit);
    char *a[] = { "--save-after-level", "off" };
    CHECK(Qol_TakeFlag(2, a, msg, sizeof(msg)) == 2);
    Qol_ApplyFlags();
  }
  CHECK(!g_qol.save_every_exit);
  // Toast: bottom centre, 16 px up, inside the picture at every size.
  QolRect r = Qol_ToastPlan(256, 224, 5);
  CHECK(r.w == 48 && r.h == 16 && r.x == 104 && r.y == 224 - 16 - 16);
  r = Qol_ToastPlan(537, 243, 5);
  CHECK(r.x == (537 - 48) / 2 && r.y + r.h == 243 - 16);
  r = Qol_ToastPlan(20, 10, 5);
  CHECK(r.x == 0 && r.y == 0 && r.w == 20 && r.h == 10);
  {
    CHECK(Qol_SetKey("Retry", "On") && g_qol.retry);
    char msg[128];
    char *a[] = { "--retry", "Off" };
    CHECK(Qol_TakeFlag(2, a, msg, sizeof(msg)) == 2);
    Qol_ApplyFlags();
    CHECK(!g_qol.retry);
  }
  {
    CHECK(Qol_SetKey("SkipTally", "On") && g_qol.skip_tally);
    char msg[128];
    char *a[] = { "--skip-tally" };
    g_qol.skip_tally = false;
    CHECK(Qol_TakeFlag(1, a, msg, sizeof(msg)) == 1);
    Qol_ApplyFlags();
    CHECK(g_qol.skip_tally);
  }
  {
    CHECK(Qol_SetKey("SkipIntro", "On") && g_qol.skip_intro);
    CHECK(Qol_SetKey("SkipSeenMessages", "On") && g_qol.skip_seen_messages);
    char *a3[] = { "--skip-seen-messages", "off", "--skip-intro" };
    CHECK(Qol_TakeFlag(3, a3, msg, sizeof(msg)) == 2);
    CHECK(Qol_TakeFlag(1, a3 + 2, msg, sizeof(msg)) == 1);
    Qol_ApplyFlags();
    CHECK(!g_qol.skip_seen_messages && g_qol.skip_intro);
  }
  {
    CHECK(Qol_SetKey("MapSpeed", "3") && g_qol.map_speed == 3);
    CHECK(Qol_SetKey("MapSpeed", "Off") && g_qol.map_speed == 1);
    CHECK(!Qol_SetKey("MapSpeed", "5") && !Qol_SetKey("MapSpeed", "2x") && !Qol_SetKey("MapSpeed", "On"));
    char msg[128];
    char *a[] = { "--map-speed", "4" };
    CHECK(Qol_TakeFlag(2, a, msg, sizeof(msg)) == 2);
    char *b[] = { "--map-speed" };
    CHECK(Qol_TakeFlag(1, b, msg, sizeof(msg)) == -1);
    Qol_ApplyFlags();
    CHECK(g_qol.map_speed == 4);
  }
  {
    CHECK(Qol_SetKey("ExitAnywhere", "On") && g_qol.exit_anywhere);
    char msg[128];
    char *a[] = { "--exit-anywhere", "Off" };
    CHECK(Qol_TakeFlag(2, a, msg, sizeof(msg)) == 2);
    Qol_ApplyFlags();
    CHECK(!g_qol.exit_anywhere);
  }
  {
    CHECK(Qol_SetKey("Rewind", "On") && g_qol.rewind);
    CHECK(Qol_SetKey("RewindSeconds", "20") && g_qol.rewind_seconds == 20);
    CHECK(!Qol_SetKey("RewindSeconds", "0") && !Qol_SetKey("RewindSeconds", "61"));
    char msg[128];
    char *a[] = { "--rewind", "--rewind-seconds", "5" };
    CHECK(Qol_TakeFlag(3, a, msg, sizeof(msg)) == 1);
    CHECK(Qol_TakeFlag(2, a + 1, msg, sizeof(msg)) == 2);
    Qol_ApplyFlags();
    CHECK(g_qol.rewind && g_qol.rewind_seconds == 5);
  }
  {
    CHECK(Qol_HudHidden() == 0);
    CHECK(Qol_SetKey("Hud", "Minimal") && Qol_HudHidden() == (kQolHud_Bonus | kQolHud_Score | kQolHud_YoshiCoins));
    CHECK(Qol_SetKey("Hud", "hidden") && Qol_HudHidden() == kQolHud_All);
    CHECK(!Qol_SetKey("Hud", "Double"));
    CHECK(Qol_SetKey("Hud", "Normal") && Qol_SetKey("HudHide", "score, time,yoshicoins"));
    CHECK(Qol_HudHidden() == (kQolHud_Score | kQolHud_Time | kQolHud_YoshiCoins));
    CHECK(Qol_SetKey("HudHide", "None") && Qol_HudHidden() == 0);
    CHECK(!Qol_SetKey("HudHide", "lives,mana"));
    char msg[128];
    char *a[] = { "--hud", "Minimal", "--hud-hide", "lives" };
    CHECK(Qol_TakeFlag(4, a, msg, sizeof(msg)) == 2 && Qol_TakeFlag(2, a + 2, msg, sizeof(msg)) == 2);
    Qol_ApplyFlags();
    CHECK(Qol_HudHidden() == (kQolHud_Bonus | kQolHud_Score | kQolHud_YoshiCoins | kQolHud_Lives));
  }
  {
    CHECK(!g_qol.skip_seen_messages && g_qol.skip_intro);
    CHECK(Qol_SetKey("PlayTime", "On") && g_qol.play_time);
  }
  {
  }
  {
    CHECK(Qol_SetKey("Crt", "scanlines") && g_qol.crt == kQolCrt_Scanlines);
    CHECK(Qol_SetKey("Crt", "CRT") && g_qol.crt == kQolCrt_Crt);
    CHECK(!Qol_SetKey("Crt", "On"));
  }
  {
    CHECK(Qol_SetKey("Crt", "scanlines") && g_qol.crt == kQolCrt_Scanlines);
    CHECK(Qol_SetKey("Crt", "CRT") && g_qol.crt == kQolCrt_Crt);
    CHECK(!Qol_SetKey("Crt", "On"));
    CHECK(Qol_SetKey("NativeToggle", "On") && g_qol.native_toggle);
  }
  {
    CHECK(g_qol.music_volume == 100 && g_qol.sfx_volume == 100 && !g_qol.mono);  // defaults
    CHECK(Qol_SetKey("MusicVolume", "0") && g_qol.music_volume == 0);
    CHECK(Qol_SetKey("SfxVolume", "70%") && g_qol.sfx_volume == 70);
    CHECK(!Qol_SetKey("SfxVolume", "101") && !Qol_SetKey("MusicVolume", "loud"));
    CHECK(Qol_VolumeGain(100) == 256 && Qol_VolumeGain(0) == 0 && Qol_VolumeGain(50) == 128);
    int16_t s[4] = { 1000, -1000, 300, 101 };
    Qol_MixMono(s, 2);
    CHECK(s[0] == 0 && s[1] == 0 && s[2] == 200 && s[3] == 200);
    char msg[128];
    char *a[] = { "--music-volume", "0", "--mono" };
    CHECK(Qol_TakeFlag(3, a, msg, sizeof(msg)) == 2);
    CHECK(Qol_TakeFlag(1, a + 2, msg, sizeof(msg)) == 1);
    Qol_ApplyFlags();
    CHECK(g_qol.music_volume == 0 && g_qol.mono);
  }
  {
    CHECK(Qol_SetKey("CompanionPort", "On") && g_qol.companion_port && !g_qol.companion_writes);
    CHECK(Qol_SetKey("CompanionWrites", "On") && g_qol.companion_writes);
  }
}

int main(void) {
  TestCommon();
  TestSidecar();
  TestFeatures();
  printf("%s\n", g_fail ? "qol_test: FAILED" : "qol_test: ok");
  return g_fail != 0;
}
