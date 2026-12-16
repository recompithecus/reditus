// Every SMW game mode is classed for the screen shape (baseline A6). No game files needed.
//   cc -I. -o smw_screen_kind_test tests/smw_screen_kind_test.c src/smw_screen_kind.c && ./smw_screen_kind_test
#include <stdio.h>

#include "src/smw_screen_kind.h"

static int g_failures;

#define EXPECT_EQ(a, b) do { long _a = (long)(a), _b = (long)(b); \
  if (_a != _b) { printf("%s:%d: %s = %ld, want %ld\n", __FILE__, __LINE__, #a, _a, _b); g_failures++; } } while (0)

static void TestEveryModeClassed(void) {
  for (int m = 0; m < kSmwGameModeCount; m++)
    if (SmwScreenKind_ForMode(m) == kSmwScreen_Unclassed) {
      printf("game mode 0x%02X is not classed\n", m);
      g_failures++;
    }
  EXPECT_EQ(SmwScreenKind_ForMode(kSmwGameModeCount), kSmwScreen_Native);
  EXPECT_EQ(SmwScreenKind_ForMode(-1), kSmwScreen_Native);
}

// Power-on to the title, the demo, its fade back to the title, file select, the overworld
// and a level: what each frame shows.
static void TestTitleSequence(void) {
  static const struct { int mode; SmwScreenKind want; } kSteps[] = {
    {0x00, kSmwScreen_Native}, {0x01, kSmwScreen_Native}, {0x02, kSmwScreen_Native}, {0x03, kSmwScreen_Native},
    {0x04, kSmwScreen_TitleLevel}, {0x05, kSmwScreen_TitleLevel}, {0x06, kSmwScreen_TitleLevel},
    {0x07, kSmwScreen_TitleLevel},
    {0x02, kSmwScreen_TitleLevel},  // the demo fades out on its own level
    {0x03, kSmwScreen_TitleLevel}, {0x04, kSmwScreen_TitleLevel}, {0x07, kSmwScreen_TitleLevel},
    {0x08, kSmwScreen_TitleLevel}, {0x09, kSmwScreen_TitleLevel}, {0x08, kSmwScreen_TitleLevel},
    {0x0A, kSmwScreen_TitleLevel}, {0x0B, kSmwScreen_TitleLevel},
    {0x0C, kSmwScreen_Overworld}, {0x0D, kSmwScreen_Overworld}, {0x0E, kSmwScreen_Overworld},
    {0x0F, kSmwScreen_Overworld}, {0x10, kSmwScreen_Native}, {0x11, kSmwScreen_Native},
    {0x12, kSmwScreen_Level}, {0x13, kSmwScreen_Level}, {0x14, kSmwScreen_Level}, {0x15, kSmwScreen_Level},
    {0x16, kSmwScreen_Native}, {0x17, kSmwScreen_Native},
  };
  SmwScreenKind shown = kSmwScreen_Unclassed;
  for (size_t i = 0; i < sizeof(kSteps) / sizeof(kSteps[0]); i++) {
    shown = SmwScreenKind_Next(kSteps[i].mode, shown);
    if (shown != kSteps[i].want) {
      printf("step %d (mode 0x%02X): kind %d, want %d\n", (int)i, kSteps[i].mode, shown, kSteps[i].want);
      g_failures++;
    }
  }
}

// A boss beaten: the room fades out wide; the castle cutscene keeps the native frame.
static void TestCutsceneSequence(void) {
  static const struct { int mode; SmwScreenKind want; } kSteps[] = {
    {0x14, kSmwScreen_Level}, {0x18, kSmwScreen_Level}, {0x19, kSmwScreen_Level},
    {0x1A, kSmwScreen_Native}, {0x1B, kSmwScreen_Native}, {0x0C, kSmwScreen_Overworld},
  };
  SmwScreenKind shown = kSmwScreen_Unclassed;
  for (size_t i = 0; i < sizeof(kSteps) / sizeof(kSteps[0]); i++) {
    shown = SmwScreenKind_Next(kSteps[i].mode, shown);
    if (shown != kSteps[i].want) {
      printf("cutscene step %d (mode 0x%02X): kind %d, want %d\n", (int)i, kSteps[i].mode, shown, kSteps[i].want);
      g_failures++;
    }
  }
}

int main(void) {
  TestEveryModeClassed();
  TestTitleSequence();
  TestCutsceneSequence();
  if (g_failures) {
    printf("FAIL: %d\n", g_failures);
    return 1;
  }
  printf("ok\n");
  return 0;
}
