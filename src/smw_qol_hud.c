// HUD options (Hud = Normal | Minimal | Hidden, HudHide = a list of groups): hide parts
// of the level's status bar.
//
// The status bar is the game's BG3 tilemap at $5000 (rows 1-4) plus the item box's item
// (OAM entry 56). Its pieces, from InitializeStatusBarTilemap and UpdateStatusBarCounters
// (row, columns), make the groups the screen shape docks (left / centre / right):
//   lives        row 2 cols 2-6 (MARIO), row 3 cols 3-6 (x N)                 left
//   yoshicoins   row 2 cols 8-11 (dragon coins)                               left
//   bonus        row 3 cols 9-11 (star x), rows 2-3 cols 12-13 (the count)    left
//   item         rows 1-4 cols 14-17 (the box) and OAM entry 56 (the item)    centre
//   time         rows 2-3 cols 19-21                                          right
//   coins        row 2 cols 25-29                                             right
//   score        row 3 cols 22-29                                             right
// A hidden piece's tiles become the blank tile (0xFC, attributes kept) just before the
// PPU draws the frame and are put back right after (the collectibles' HUD does the same),
// so VRAM, RAM and game state never change: this is presentation only, and every
// refresh of motion interpolation draws the same HUD. Minimal keeps lives, the item box,
// time and coins.
#include "smw_qol.h"
#include "smw_rtl.h"
#include "variables.h"
#include "snes/ppu.h"

enum {
  kStatusBarMap = 0x5000,
  kTileBlank = 0xfc,
  kItemOamEntry = 56,
  kModeLevelFadeIn = 0x13,
  kModeInLevel = 0x14,
  kMaxSaved = 64,
};

typedef struct HudSpan { uint8 group, row, col0, col1; } HudSpan;  // cols inclusive
static const HudSpan kHudSpans[] = {
  { kQolHud_Lives, 2, 2, 6 }, { kQolHud_Lives, 3, 3, 6 },
  { kQolHud_YoshiCoins, 2, 8, 11 },
  { kQolHud_Bonus, 3, 9, 11 }, { kQolHud_Bonus, 2, 12, 13 }, { kQolHud_Bonus, 3, 12, 13 },
  { kQolHud_Item, 1, 14, 17 }, { kQolHud_Item, 2, 14, 17 }, { kQolHud_Item, 3, 14, 17 }, { kQolHud_Item, 4, 14, 17 },
  { kQolHud_Time, 2, 19, 21 }, { kQolHud_Time, 3, 19, 21 },
  { kQolHud_Coins, 2, 25, 29 },
  { kQolHud_Score, 3, 22, 29 },
};

static struct { uint16 addr, value; } g_saved[kMaxSaved];
static int g_saved_n;
static uint16 g_saved_item_oam;
static bool g_item_hidden;

static bool StatusBarShown(Ppu *ppu) {
  return (misc_game_mode == kModeInLevel || misc_game_mode == kModeLevelFadeIn) && !(misc_nmito_use_flag & 0x80) &&
         PPU_bgTilemapAdr(ppu, 2) == kStatusBarMap;
}

void SmwQolHud_BeforeDraw(Ppu *ppu) {
  g_saved_n = 0;
  g_item_hidden = false;
  uint8 hide = Qol_HudHidden();
  if (!hide || !StatusBarShown(ppu))
    return;
  for (size_t i = 0; i < sizeof(kHudSpans) / sizeof(kHudSpans[0]); i++) {
    const HudSpan *s = &kHudSpans[i];
    if (!(hide & s->group))
      continue;
    for (int c = s->col0; c <= s->col1 && g_saved_n < kMaxSaved; c++) {
      uint16 a = (kStatusBarMap + s->row * 32 + c) & 0x7fff;
      g_saved[g_saved_n].addr = a;
      g_saved[g_saved_n++].value = ppu->vram[a];
      ppu->vram[a] = (ppu->vram[a] & ~0x3ff) | kTileBlank;
    }
  }
  if (hide & kQolHud_Item) {
    g_saved_item_oam = ppu->oam[kItemOamEntry * 2];
    ppu->oam[kItemOamEntry * 2] = (g_saved_item_oam & 0xff) | 0xf0 << 8;  // Y = 240: off screen
    g_item_hidden = true;
  }
}

void SmwQolHud_AfterDraw(Ppu *ppu) {
  while (g_saved_n > 0) {
    g_saved_n--;
    ppu->vram[g_saved[g_saved_n].addr] = g_saved[g_saved_n].value;
  }
  if (g_item_hidden)
    ppu->oam[kItemOamEntry * 2] = g_saved_item_oam;
  g_item_hidden = false;
}
