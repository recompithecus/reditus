// Unit tests for the collectibles model (sidecar format, coin sets, marks) and layout.
//   cc -I. -o collect_test tests/collect_test.c src/collect.c src/collect_layout.c && ./collect_test
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "src/collect.h"
#include "src/collect_layout.h"

static int g_failures;
#define EXPECT(c) do { if (!(c)) { printf("%s:%d: %s\n", __FILE__, __LINE__, #c); g_failures++; } } while (0)

static CollectSave g_a, g_b;
static char g_buf[1 << 16];

static void TestAddHas(void) {
  CollectFile *f = &g_a.file[0];
  memset(f, 0, sizeof(*f));
  CollectCoin c = { 0x01, 0x105, 0xc9a3 };
  EXPECT(!Collect_Has(f, c));
  EXPECT(Collect_Add(f, c));
  EXPECT(!Collect_Add(f, c));  // once only
  EXPECT(Collect_Has(f, c));
  CollectCoin other_room = { 0x01, 0x005, 0xc9a3 };
  EXPECT(!Collect_Has(f, other_room));  // rooms above 0xFF stay apart from 0x0xx
  EXPECT(f->count == 1);
  Collect_Clear(f);
  EXPECT(f->count == 0 && !Collect_Has(f, c));
}

static void TestFull(void) {
  CollectFile *f = &g_a.file[1];
  memset(f, 0, sizeof(*f));
  for (int i = 0; i < kCollectMaxCoins; i++)
    EXPECT(Collect_Add(f, (CollectCoin){ 2, 3, (uint16_t)i }));
  EXPECT(!Collect_Add(f, (CollectCoin){ 2, 3, 0xffff }));
}

static void TestRoundTrip(void) {
  memset(&g_a, 0, sizeof(g_a));
  Collect_Add(&g_a.file[0], (CollectCoin){ 0x01, 0x105, 0xc9a3 });
  Collect_Add(&g_a.file[0], (CollectCoin){ 0x5f, 0x1ff, 0xffff });
  Collect_Add(&g_a.file[2], (CollectCoin){ 0x00, 0x000, 0xc800 });
  uint8_t events[15] = {0x40, [14] = 1};
  EXPECT(Collect_RecordExit(&g_a.file[0], events, 1));
  EXPECT(Collect_RecordExit(&g_a.file[0], events, 119));
  EXPECT(!Collect_RecordExit(&g_a.file[0], events, 119));
  EXPECT(!Collect_RecordExit(&g_a.file[0], events, 120));
  EXPECT(!Collect_RecordExit(&g_a.file[0], events, 2));
  size_t n = Collect_Serialize(&g_a, g_buf, sizeof(g_buf));
  EXPECT(n > 0 && strlen(g_buf) == n);
  EXPECT(strncmp(g_buf, "smw-collect 1\n", 14) == 0);
  EXPECT(Collect_Parse(g_buf, &g_b));
  for (int i = 0; i < kCollectFiles; i++) {  // field by field: CollectCoin has padding
    EXPECT(g_a.file[i].count == g_b.file[i].count);
    EXPECT(!memcmp(g_a.file[i].exits, g_b.file[i].exits, 15));
    for (int j = 0; j < g_a.file[i].count; j++)
      EXPECT(Collect_Same(g_a.file[i].coins[j], g_b.file[i].coins[j]));
  }
  // Too small a buffer writes nothing.
  EXPECT(Collect_Serialize(&g_a, g_buf, 20) == 0);
}

static void TestParseRejects(void) {
  EXPECT(!Collect_Parse("", &g_b));
  EXPECT(!Collect_Parse("smw-collect 2\nfile A\ncoin 01 105 C9A3\n", &g_b));  // a newer version
  EXPECT(!Collect_Parse("hello\n", &g_b));
  EXPECT(g_b.file[0].count == 0);
}

static void TestParseTolerates(void) {
  const char *text =
      "smw-collect 1\r\n"
      "# comment\r\n"
      "coin 01 105 C9A3\r\n"     // before any file: skipped
      "file B\r\n"
      "coin 01 105 C9A3\r\n"
      "coin 01 105 C9A3\r\n"     // duplicate: kept once
      "coin 60 105 C9A3\r\n"     // level out of range: skipped
      "coin 01 200 C9A3\r\n"     // room out of range: skipped
      "something else\r\n"
      "file D\r\n"               // no such file: the lines after it stay with B
      "coin 02 002 C800";        // no newline at the end
  EXPECT(Collect_Parse(text, &g_b));
  EXPECT(g_b.file[0].count == 0);
  EXPECT(g_b.file[1].count == 2);
  EXPECT(Collect_Has(&g_b.file[1], (CollectCoin){ 0x02, 0x002, 0xc800 }));
  EXPECT(g_b.file[2].count == 0);
}

static void TestBit(void) {
  uint8_t bits[12] = { 0 };
  bits[0] = 0x80;   // entry 0
  bits[2] = 0x01;   // entry 23
  EXPECT(Collect_Bit(bits, 0) && !Collect_Bit(bits, 1) && Collect_Bit(bits, 23) && !Collect_Bit(bits, 22));
  EXPECT(!Collect_Bit(NULL, 0));
}

static CollectLevelInfo Level(int coins, bool secret, bool moon, bool oneup) {
  CollectLevelInfo info;
  memset(&info, 0, sizeof(info));
  info.present = true;
  info.coin_count = (uint8_t)coins;
  for (int i = 0; i < coins; i++)
    info.coins[i] = (CollectCoin){ 0x05, (uint16_t)(0x005 + (i >= 3)), (uint16_t)(0xc900 + i) };
  info.has_normal_exit = true;
  info.has_secret_exit = secret;
  info.event = 8;
  info.has_moon = moon;
  info.has_hidden_1up = oneup;
  return info;
}

static void TestMarks(void) {
  uint8_t events[16] = { 0 }, coins5[12] = { 0 }, moons[12] = { 0 }, oneups[12] = { 0 }, tiles[0x60] = { 0 };
  CollectGameFlags flags = { events, coins5, moons, oneups, tiles };
  CollectFile *f = &g_a.file[0];
  memset(f, 0, sizeof(*f));
  CollectLevelInfo info = Level(5, true, true, false);

  CollectMarks m = Collect_Marks(&info, 5, f, &flags);
  EXPECT(m.coins_total == 5 && m.coins_have == 0 && !m.coins_done && !m.perfect);

  // Coins 0, 1, 3 and 4 across two rooms: the mask follows the catalog order.
  Collect_Add(f, info.coins[0]);
  Collect_Add(f, info.coins[1]);
  Collect_Add(f, info.coins[3]);
  Collect_Add(f, info.coins[4]);
  m = Collect_Marks(&info, 5, f, &flags);
  EXPECT(m.coins_have == 4 && m.coin_mask == 0x1b && !m.coins_done);

  // The game's own all-five flag counts as all five.
  coins5[0] = 0x80 >> 5;
  m = Collect_Marks(&info, 5, f, &flags);
  EXPECT(m.coins_done && m.coin_mask == 0x1f);

  // Normal exit only: not perfect while the secret one and the moon are missing.
  events[1] = 0x80;  // event 8
  m = Collect_Marks(&info, 5, f, &flags);
  EXPECT(m.normal_done && !m.secret_done && !m.perfect);
  events[1] |= 0x40;  // event 9: the secret exit
  m = Collect_Marks(&info, 5, f, &flags);
  EXPECT(m.secret_done && !m.moon_done && !m.perfect);
  moons[0] = 0x80 >> 5;
  m = Collect_Marks(&info, 5, f, &flags);
  EXPECT(m.moon_done && m.perfect);

  // A level with no exit event is done once beaten; no coins means coins are done.
  CollectLevelInfo house = Level(0, false, false, false);
  house.has_normal_exit = false;
  m = Collect_Marks(&house, 2, f, &flags);
  EXPECT(m.coins_done && !m.perfect);
  tiles[2] = 0x80;
  m = Collect_Marks(&house, 2, f, &flags);
  EXPECT(m.perfect);

  // An unknown total: the count is every coin remembered for the level, in any room.
  CollectLevelInfo shared = Level(2, false, false, false);
  shared.total_known = false;
  Collect_Add(f, (CollectCoin){ 0x07, 0x009, 0xcaba });  // a room another level reaches too
  m = Collect_Marks(&shared, 7, f, &flags);
  EXPECT(!m.total_known && m.coins_any == 1);
  info.total_known = true;
  m = Collect_Marks(&info, 5, f, &flags);
  EXPECT(m.total_known && m.coins_any == 4);

  // No file (outside a game): only the game's flags count.
  m = Collect_Marks(&info, 6, NULL, &flags);
  EXPECT(m.coins_have == 0);
}

// Every plan keeps every row inside the canvas, at any canvas size from 256x224 up.
static void TestChecklistPlanFits(void) {
  static const int kSizes[][2] = { {256, 224}, {480, 270}, {537, 243}, {400, 300}, {310, 270}, {512, 243},
                                   {1280, 360}, {960, 540}, {270, 480}, {334, 194}, {2560, 1440}, {640, 480} };
  for (size_t i = 0; i < sizeof(kSizes) / sizeof(kSizes[0]); i++) {
    int w = kSizes[i][0], h = kSizes[i][1];
    ChecklistPlan p = Collect_PlanChecklist(w, h);
    EXPECT(p.cols >= 1 && p.rows >= 1 && p.page == p.cols * p.rows);
    EXPECT(p.name_tiles >= 4 && p.name_tiles <= kCollectNameTiles);
    for (int c = 0; c < p.cols; c++)
      EXPECT(p.x0[c] >= 0 && p.x0[c] + p.row_w <= w);
    if (h >= 224)
      EXPECT(p.y0 + p.rows * kCollectRowH <= h);
    if (w >= 256 + 2 * kCollectMargin)
      EXPECT(p.name_tiles == kCollectNameTiles);  // a full name wherever a full row fits
  }
  // The native canvas: one column, the name gives up one tile.
  ChecklistPlan n = Collect_PlanChecklist(256, 224);
  EXPECT(n.cols == 1 && n.name_tiles == kCollectNameTiles - 1 && n.rows == 18);
  // The phone shape (2688x1216, k = 5): two columns.
  ChecklistPlan phone = Collect_PlanChecklist(537, 243);
  EXPECT(phone.cols == 2 && phone.name_tiles == kCollectNameTiles);
  // Axes are independent: a taller canvas adds rows, not columns.
  EXPECT(Collect_PlanChecklist(480, 540).cols == Collect_PlanChecklist(480, 270).cols);
  EXPECT(Collect_PlanChecklist(480, 540).rows > Collect_PlanChecklist(480, 270).rows);
}

static void TestChecklistPaging(void) {
  ChecklistPlan p = Collect_PlanChecklist(256, 224);  // 18 rows a page
  EXPECT(Collect_ChecklistFirst(&p, 0, 57) == 0);
  EXPECT(Collect_ChecklistFirst(&p, 17, 57) == 0);
  EXPECT(Collect_ChecklistFirst(&p, 18, 57) == 18);
  EXPECT(Collect_ChecklistFirst(&p, 56, 57) == 54);
  EXPECT(Collect_ChecklistFirst(&p, 99, 57) == 54);  // clamped to the last item
  EXPECT(Collect_ChecklistFirst(&p, 3, 0) == 0);
}

static void TestBannerPlan(void) {
  // The game's block: icon box (32 px) to the end of a 16-tile name (column 27): 192 px.
  // The compact marks "[coin]3/5" (4 tiles) and the star after a blank: 48 px.
  // Line = 192 + 8 + 48 = 248.
  BannerPlan b = Collect_PlanBanner(480, 192, 48);  // 1920x1080, k = 4
  EXPECT(!b.split && b.block_x == 116 && b.marks_x == 116 + 200 && b.marks_row == 4);
  EXPECT(b.block_x + 248 / 2 == 480 / 2);           // centred on the picture
  b = Collect_PlanBanner(256, 192, 48);              // a native picture: just fits
  EXPECT(!b.split && b.block_x == 4 && b.marks_x + 48 == 252);
  b = Collect_PlanBanner(320, 192, 48);              // 640x480, k = 2
  EXPECT(!b.split && b.block_x == 36);
  b = Collect_PlanBanner(270, 192, 48);              // portrait 1080x1920, k = 4
  EXPECT(!b.split && b.block_x == 11);
  // The longest name (19 tiles: 216 px): 216 + 8 + 48 = 272 does not fit 256 or 270:
  // the marks go on the row above, ending where the name ends, all inside the picture.
  b = Collect_PlanBanner(256, 216, 48);
  EXPECT(b.split && b.block_x == 20 && b.marks_x == 20 + 216 - 48 && b.marks_row == 3);
  b = Collect_PlanBanner(270, 216, 48);
  EXPECT(b.split && b.block_x >= 0 && b.block_x + 216 <= 270 && b.marks_x >= 0 && b.marks_x + 48 <= 270);
  b = Collect_PlanBanner(320, 216, 48);              // fits at 640x480
  EXPECT(!b.split);
  // A two-digit total ("[coin]10/12": 6 tiles) and the star: 72 px.
  b = Collect_PlanBanner(480, 216, 72);
  EXPECT(!b.split && b.block_x == (480 - 296) / 2);
  // No marks: the block alone, centred.
  b = Collect_PlanBanner(300, 216, 0);
  EXPECT(!b.split && b.block_x == 42);
}

static int ProvideTwo(char out[][kCollectLineChars], int max) {
  int n = 0;
  if (n < max) snprintf(out[n++], kCollectLineChars, "PLAYED 2H05M");
  if (n < max) snprintf(out[n++], kCollectLineChars, "ACHIEVEMENTS 1 OF 3");
  return n;
}
static int ProvideTooMany(char out[][kCollectLineChars], int max) {
  for (int i = 0; i < max; i++)
    memset(out[i], 'X', kCollectLineChars);  // no NUL: the gatherer ends the line
  return max + 5;
}
static int ProvideNegative(char out[][kCollectLineChars], int max) {
  (void)out, (void)max;
  return -3;
}

static void TestProviders(void) {
  static char out[8][kCollectLineChars];
  CollectLinesFunc *ps[] = { ProvideTwo, NULL, ProvideNegative, ProvideTooMany };
  int n = Collect_GatherLines(ps, 4, out, 8);
  EXPECT(n == 8);  // 2 + 0 + 0 + the 6 lines left
  EXPECT(!strcmp(out[0], "PLAYED 2H05M") && !strcmp(out[1], "ACHIEVEMENTS 1 OF 3"));
  EXPECT(strlen(out[7]) == kCollectLineChars - 1);
  EXPECT(Collect_GatherLines(ps, 4, out, 0) == 0);
  CollectLinesFunc *two[] = { ProvideTwo, ProvideTwo };
  EXPECT(Collect_GatherLines(two, 2, out, 3) == 3);  // the second gets the one row left

  static char in[3][kCollectLineChars] = { "ALL FIVE COINS IN YOSHI'S ISLE", "", "SUPERCALIFRAGILISTICEXPIALIDOC" };
  static char w[16][kCollectLineChars];
  n = Collect_WrapLines(in, 3, 31, w, 16);
  EXPECT(n == 3 && !strcmp(w[0], "ALL FIVE COINS IN YOSHI'S ISLE") && w[1][0] == 0);
  n = Collect_WrapLines(in, 3, 10, w, 16);  // a 10-tile row: words wrap, a long word is cut
  EXPECT(!strcmp(w[0], "ALL FIVE") && !strcmp(w[1], "COINS IN") && !strcmp(w[2], "YOSHI'S") && !strcmp(w[3], "ISLE"));
  EXPECT(n == 8 && w[4][0] == 0 && !strcmp(w[5], "SUPERCALIF") && !strcmp(w[7], "EXPIALIDOC"));
  EXPECT(Collect_WrapLines(in, 3, 10, w, 2) == 2);  // never past max
  EXPECT(Collect_WrapLines(in, 3, 0, w, 16) == 0);
}

int main(void) {
  TestProviders();
  TestChecklistPlanFits();
  TestChecklistPaging();
  TestBannerPlan();
  TestAddHas();
  TestFull();
  TestRoundTrip();
  TestParseRejects();
  TestParseTolerates();
  TestBit();
  TestMarks();
  if (g_failures) {
    printf("%d failures\n", g_failures);
    return 1;
  }
  printf("collect_test: all passed\n");
  return 0;
}
