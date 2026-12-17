// The collectibles checklist: an overlay listing every overworld level with its coins,
// exits, 3-up moon, 1-up checkpoints and perfect mark. Read-only. It opens with Select on
// the overworld (the overworld does not read Select) and with L or R while paused in a
// level (Select there exits a beaten level). While it is open the game does not run: the
// frontend skips the frame, so no game state and no replay input changes.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "smw_collect.h"
#include "smw_collect_draw.h"
#include "collect_layout.h"
#include "config.h"
#include "funcs.h"
#include "smw_rtl.h"
#include "variables.h"
#include "snes/ppu.h"

enum {
  kBtnB = 1 << 0, kBtnY = 1 << 1, kBtnSelect = 1 << 2, kBtnStart = 1 << 3,
  kBtnUp = 1 << 4, kBtnDown = 1 << 5, kBtnLeft = 1 << 6, kBtnRight = 1 << 7,
  kBtnA = 1 << 8, kBtnX = 1 << 9, kBtnL = 1 << 10, kBtnR = 1 << 11,
  kBtnAll = 0xfff,
  kRepeatDelay = 18, kRepeatEvery = 4,
};

static bool g_open;
static uint32 g_prev, g_swallow;  // g_swallow: buttons that closed the list, held still
static int g_cursor, g_held_frames;
static int g_items[kCollectTranslevels], g_nlevels;  // the levels, in list order
static ChecklistPlan g_plan;
// The list: other modules' lines (wrapped to the row), a blank row after them, then the
// levels. g_count is its length, fixed when it is drawn (the wrap follows the row width).
static int g_count, g_extra_rows, g_cursor_level = -1;
static CollectLinesFunc *g_providers[kSmwCollectMaxProviders];
static int g_nproviders;
static char g_raw[kSmwCollectMaxExtraLines][kCollectLineChars];
static char g_wrapped[kSmwCollectMaxExtraLines][kCollectLineChars];
static int g_nraw, g_nwrapped;

void SmwCollect_ChecklistAddProvider(int (*lines)(char out[][32], int max)) {
  for (int i = 0; i < g_nproviders; i++)
    if (g_providers[i] == lines)
      return;
  if (lines && g_nproviders < kSmwCollectMaxProviders)
    g_providers[g_nproviders++] = lines;
}

bool SmwCollect_ChecklistOpen(void) { return g_open; }

static int SortKey(int t) {
  const CollectLevelInfo *info = &g_collect_info[t];
  return (info->has_normal_exit ? info->event : 0x100) << 8 | t;
}

// Levels on the overworld, in the order their exits' events come (the game's progress
// order); levels with no exit event last.
int SmwCollect_ChecklistItems(int *items) {
  bool any_map = false;
  for (int t = 0; t < kCollectTranslevels; t++)
    any_map |= g_collect_on_map[t];
  int count = 0;
  for (int t = 1; t < kCollectTranslevels; t++) {
    const CollectLevelInfo *info = &g_collect_info[t];
    bool listed = any_map ? g_collect_on_map[t] : (info->has_normal_exit || info->coin_count);
    if (listed)
      items[count++] = t;
  }
  for (int i = 1; i < count; i++)
    for (int j = i; j > 0 && SortKey(items[j]) < SortKey(items[j - 1]); j--) {
      int k = items[j];
      items[j] = items[j - 1];
      items[j - 1] = k;
    }
  return count;
}

// Test aid, off unless set: SMW_TEST_CHECKLIST_LINES=1 adds a provider with lines like
// qol-b's (play time, achievements), one long enough to wrap.
static int TestLines(char out[][kCollectLineChars], int max) {
  static const char *const kLines[] = {
    "PLAYED 2H05M", "ACHIEVEMENTS 2 OF 4", "* FIRST STEPS", "* ALL FIVE COINS IN YOSHI'S ISLAND 1",
    "- SECRET EXIT FOUND", "- PERFECT WORLD",
  };
  int n = 0;
  for (; n < max && n < 6; n++)
    snprintf(out[n], kCollectLineChars, "%s", kLines[n]);
  return n;
}

static void BuildList(void) {
  static int test = -1;
  if (test < 0 && (test = getenv("SMW_TEST_CHECKLIST_LINES") != NULL))
    SmwCollect_ChecklistAddProvider(TestLines);
  g_nlevels = SmwCollect_ChecklistItems(g_items);
  g_nraw = Collect_GatherLines(g_providers, g_nproviders, g_raw, kSmwCollectMaxExtraLines);
}

static int Clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

// Wraps the lines to the plan's row and lays out the list; a cursor waiting on a level
// (the list just opened) moves to that level's row.
static void LayoutList(void) {
  // The section stays within the first page, so the cursor (on level rows only) can
  // always bring it into view.
  int room = g_plan.page - 2 < kSmwCollectMaxExtraLines ? g_plan.page - 2 : kSmwCollectMaxExtraLines;
  g_nwrapped = Collect_WrapLines(g_raw, g_nraw, g_plan.row_w / kCollectGlyph, g_wrapped, room > 0 ? room : 0);
  g_extra_rows = g_nwrapped ? g_nwrapped + 1 : 0;
  g_count = g_extra_rows + g_nlevels;
  if (g_cursor_level >= 0) {
    g_cursor = g_extra_rows;
    for (int i = 0; i < g_nlevels; i++)
      if (g_items[i] == g_cursor_level)
        g_cursor = g_extra_rows + i;
    g_cursor_level = -1;
  }
  // The cursor moves over level rows only; the section's lines are not actionable.
  g_cursor = Clamp(g_cursor, g_nlevels ? g_extra_rows : 0, g_count > 0 ? g_count - 1 : 0);
}

bool SmwCollect_FilterFrame(uint32 inputs) {
  inputs &= kBtnAll;
  uint32 pressed = inputs & ~g_prev;
  g_prev = inputs;
  if (g_swallow) {
    // Hold the game until the buttons that closed the list are let go, so the game does
    // not read them as a fresh press (Start would unpause).
    g_swallow &= inputs;
    if (g_swallow)
      return true;
  }
  if (!g_config.collect_checklist || g_collect_live_file < 0 || !g_collect_info_ready)
    return false;
  if (!g_open) {
    bool overworld = misc_game_mode == 0x0e && !pointer_display_overworld_prompt && (pressed & kBtnSelect);
    bool paused = misc_game_mode == 0x14 && flag_pause && (pressed & (kBtnL | kBtnR));
    if (!overworld && !paused)
      return false;
    BuildList();
    g_open = true;
    g_held_frames = 0;
    // Start on the level the player is at (the banner's on the overworld); the row is
    // known once the list is laid out.
    g_cursor_level = misc_game_mode == 0x0e ? g_collect_banner_level : ow_level_number_lo;
    if (g_cursor_level < 0)
      g_cursor_level = g_nlevels ? g_items[0] : 0;
    return true;
  }
  if (pressed & (kBtnSelect | kBtnB | kBtnStart | kBtnL | kBtnR)) {
    g_open = false;
    g_swallow = inputs;
    return true;
  }
  uint32 dirs = inputs & (kBtnUp | kBtnDown | kBtnLeft | kBtnRight);
  g_held_frames = dirs ? g_held_frames + 1 : 0;
  uint32 act = pressed;
  if (g_held_frames > kRepeatDelay && (g_held_frames - kRepeatDelay) % kRepeatEvery == 0)
    act |= dirs;
  int rows = g_plan.rows > 0 ? g_plan.rows : 1;
  if (act & kBtnUp) g_cursor--;
  if (act & kBtnDown) g_cursor++;
  if (act & kBtnLeft) g_cursor -= rows;
  if (act & kBtnRight) g_cursor += rows;
  g_cursor = Clamp(g_cursor, g_nlevels ? g_extra_rows : 0, g_count > 0 ? g_count - 1 : 0);
  return true;
}

// Text in the status bar font: digits 0x00-0x09, letters 0x0A-0x23.
static int DrawText(Canvas *c, Ppu *ppu, int x, int y, const char *s, int style) {
  for (; *s; s++, x += kCollectGlyph) {
    char ch = *s >= 'a' && *s <= 'z' ? (char)(*s - 'a' + 'A') : *s;
    int tile = ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'A' && ch <= 'Z' ? 0x0a + ch - 'A' : -1;
    if (ch == '*')
      tile = kCollectTileStar;
    else if (ch == '.' || ch == ',' || ch == '-' || ch == '!')  // status font 0x24 0x25 0x27 0x28
      tile = ch == '.' ? 0x24 : ch == ',' ? 0x25 : ch == '-' ? 0x27 : 0x28;
    if (tile >= 0)
      Collect_DrawGlyph(c, ppu, x, y, tile, tile == kCollectTileStar ? g_collect_pal_star : g_collect_pal_text, style, 15);
  }
  return x;
}

// One mark column: the level lacks it (nothing), has it (lit) or misses it (dim).
static void DrawMark(Canvas *c, Ppu *ppu, int x, int y, bool has, bool done, char glyph) {
  if (!has)
    return;
  char s[2] = { glyph, 0 };
  DrawText(c, ppu, x, y, s, done ? kGlyph_Normal : kGlyph_Dim);
}

static void DrawRow(Canvas *c, Ppu *ppu, int x, int y, int t, bool cursor) {
  const ChecklistPlan *p = &g_plan;
  if (cursor)
    Collect_FillRect(c, x - 2, y - 1, x + p->row_w + 2, y + kCollectGlyph + 1, 0x7fff, 70);
  uint8 name[kCollectNameTiles];
  if (SmwCollect_LevelName(t, name))
    for (int i = 0; i < p->name_tiles; i++)
      if (name[i] != kCollectTileNameSpace)
        Collect_DrawGlyph(c, ppu, x + i * kCollectGlyph, y, kCollectTileNameBase + name[i], g_collect_pal_text,
                          kGlyph_Normal, 15);
  const CollectLevelInfo *info = &g_collect_info[t];
  CollectMarks m = SmwCollect_MarksFor(t);
  int px = x + p->name_tiles * kCollectGlyph + kCollectGap;
  if (m.total_known) {
    int slots = m.coins_total < kCollectPips ? m.coins_total : kCollectPips;
    Collect_DrawPips(c, ppu, px, y, &m, slots, 15);
  } else {
    // Total not known for sure: the coins taken so far, then "?".
    CollectMarks lit = m;
    lit.coins_done = true;
    int n = m.coins_any < kCollectPips - 1 ? m.coins_any : kCollectPips - 1;
    Collect_DrawPips(c, ppu, px, y, &lit, n, 15);
    Collect_DrawGlyph(c, ppu, px + n * kCollectGlyph, y, kCollectTileQuestion, g_collect_pal_text, kGlyph_Normal, 15);
  }
  int mx = px + kCollectPips * kCollectGlyph + kCollectGap;
  DrawMark(c, ppu, mx, y, info->has_normal_exit, m.normal_done, 'E');
  DrawMark(c, ppu, mx + 8, y, info->has_secret_exit, m.secret_done, 'S');
  DrawMark(c, ppu, mx + 16, y, info->has_moon, m.moon_done, 'M');
  DrawMark(c, ppu, mx + 24, y, info->has_hidden_1up, m.hidden_1up_done, '1');
  DrawMark(c, ppu, mx + 32, y, true, m.perfect, '*');
}

// A line from another module (SmwCollect_ChecklistAddProvider).
static void DrawExtraRow(Canvas *c, Ppu *ppu, int x, int y, const char *line, bool cursor) {
  if (cursor)
    Collect_FillRect(c, x - 2, y - 1, x + g_plan.row_w + 2, y + kCollectGlyph + 1, 0x7fff, 70);
  DrawText(c, ppu, x, y, line, kGlyph_Normal);
}

static void DrawHeader(Canvas *c, Ppu *ppu) {
  const ChecklistPlan *p = &g_plan;
  int exits, exits_done, perfect = 0;
  SmwCollect_ExitTotals(&exits_done, &exits);
  for (int i = 0; i < g_nlevels; i++)
    perfect += SmwCollect_MarksFor(g_items[i]).perfect;
  char line[64];
  snprintf(line, sizeof(line), "EXITS %d OF %d   PERFECT %d OF %d", exits_done, exits, perfect, g_nlevels);
  DrawText(c, ppu, p->x0[0], p->header_y, line, kGlyph_Normal);
  int ly = p->header_y + kCollectRowH + 2;
  for (int col = 0; col < p->cols; col++) {
    int px = p->x0[col] + p->name_tiles * kCollectGlyph + kCollectGap;
    DrawText(c, ppu, px, ly, "COINS", kGlyph_Normal);
    DrawText(c, ppu, px + kCollectPips * kCollectGlyph + kCollectGap, ly, "ESM1*", kGlyph_Normal);
  }
}

void SmwCollect_DrawChecklist(Ppu *ppu, Canvas *c) {
  g_plan = Collect_PlanChecklist(c->w, c->h);
  // A dark veil over the frozen frame; the game's own text behind it must not read.
  Collect_DimRect(c, 0, 0, c->w, c->h, 12);
  LayoutList();
  DrawHeader(c, ppu);
  int first = Collect_ChecklistFirst(&g_plan, g_cursor, g_count);
  for (int i = first; i < g_count && i < first + g_plan.page; i++) {
    int col = (i - first) / g_plan.rows, row = (i - first) % g_plan.rows;
    int x = g_plan.x0[col], y = g_plan.y0 + row * kCollectRowH;
    if (i >= g_extra_rows)
      DrawRow(c, ppu, x, y, g_items[i - g_extra_rows], i == g_cursor);
    else
      DrawExtraRow(c, ppu, x, y, i < g_nwrapped ? g_wrapped[i] : "", i == g_cursor);
  }
  // Pages: a row of small marks at the bottom, the current one lit.
  int pages = g_plan.page > 0 ? (g_count + g_plan.page - 1) / g_plan.page : 1;
  if (pages > 1) {
    int y = c->h - kCollectMargin, x = (c->w - pages * 6) / 2;
    for (int i = 0; i < pages; i++)
      Collect_FillRect(c, x + i * 6, y, x + i * 6 + 4, y + 2, i == first / g_plan.page ? 0x7fff : 0x2529, 256);
  }
}
