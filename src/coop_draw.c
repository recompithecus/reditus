#include <string.h>
#include "coop.h"
#include "funcs.h"
#include "variables.h"
#include "smw_collect_draw.h"
#include "snes/ppu.h"

// Resolve dynamic player tiles while their pointers still describe P2. P1's
// DMA later replaces the same tiles. No permanent OAM slot or palette lease.
typedef struct {
  int x, y, size;
  uint8 flags, tile;
} Piece;
static struct {
  Piece pieces[7];
  int count;
  uint16 colors[16];
  uint8 tiles[32][32];
} pose;

void Coop_Capture(void) {
  uint8 oam[0x2a0], dma[0x19];
  memcpy(oam, oam_buf, sizeof oam);
  memcpy(dma, g_ram + 0xd82, sizeof dma);
  uint8 id = player_current_character, mount = yoshi_stray_yoshi_flag;
  if (!player_riding_yoshi_flag) yoshi_stray_yoshi_flag = 0;
  player_current_character = 1;
  for (int i = 64; i < 128; ++i)
    oam_buf[i].ypos = 0xf0;
  PlayerDraw();
  player_current_character = id;
  yoshi_stray_yoshi_flag = mount;
  pose.count = 0;
  for (int i = 64; i < 128 && pose.count < 7; ++i) {
    OamEnt e = oam_buf[i];
    if (e.ypos == 0xf0) continue;
    int attr = sprites_oamtile_size_buffer[i];
    int x = e.xpos | (attr & 1) << 8;
    int near = (int16)player_on_screen_pos_x;
    x = near + ((x - near + 256) & 511) - 256;
    pose.pieces[pose.count++] = (Piece){x, e.ypos >= 240 ? e.ypos - 256 : e.ypos,
                                         attr & 2 ? 16 : 8, e.flags, e.charnum};
  }
  memcpy(pose.colors + 6, GetPlayerPalette(), 20);
  for (int i = 0; i < 6; i += 2) {
    memcpy(&pose.tiles[i], g_ram + WORD(graphics_dynamic_sprite_pointers_top_lo[i]), 64);
    memcpy(&pose.tiles[i + 16], g_ram + WORD(graphics_dynamic_sprite_pointers_bottom_lo[i]), 64);
  }
  memcpy(pose.tiles[31], g_ram + graphics_dynamic_sprite_tile7, 32);
  memcpy(oam_buf, oam, sizeof oam);
  memcpy(g_ram + 0xd82, dma, sizeof dma);
}

static void DrawPiece(Canvas *c, Ppu *ppu, Piece p, int ox, int oy, int bright, int palette) {
  for (int y = 0; y < p.size; ++y) {
    for (int x = 0; x < p.size; ++x) {
      int u = p.flags & 64 ? p.size - 1 - x : x;
      int v = p.flags & 128 ? p.size - 1 - y : y;
      int tile = p.tile + u / 8 + 16 * (v / 8);
      const uint8 *data = (const uint8 *)&ppu->vram[0x6000 + tile * 16];
      if (!palette && (tile < 6 || (tile >= 16 && tile < 22) || tile == 0x7f))
        data = pose.tiles[tile & 31];
      int bit = 7 - (u & 7), index = 0;
      data += (v & 7) * 2;
      for (int plane = 0; plane < 4; ++plane)
        index |= ((data[(plane & 1) + (plane >> 1) * 16] >> bit) & 1) << plane;
      if (!index) continue;
      uint16 color = !palette && index >= 6 ? pose.colors[index] : ppu->cgram[128 + palette * 16 + index];
      Collect_Put(c, ox + p.x + x, oy + p.y + y, Collect_ToRgb(color, bright), 256);
    }
  }
}

void Coop_Render(Ppu *ppu, uint8 *buf, int pitch, int w, int h, int x, int y) {
  if (!Coop_Active() || PPU_forcedBlank(ppu)) return;
  Canvas c = {buf, pitch, w, h};
  int bright = PPU_brightness(ppu);
  if (!Coop_PartnerWaiting())
    for (int i = pose.count - 1; i >= 0; --i)
      DrawPiece(&c, ppu, pose.pieces[i], x, y, bright, 0);
  const uint16 green[4] = {0, 0, 0x220, 0x3e0};
  for (int i = 0; i < 5; ++i)
    Collect_DrawGlyph(&c, ppu, 16 + i * 8, 32, 0x40 + i, green, Coop_PartnerWaiting(), bright);
  int item = Coop_Reserve();
  if (item && item <= 4) {
    static const uint8 tiles[] = {0, 0x24, 0x26, 0x48, 0xe};
    static const uint8 palettes[] = {0, 4, 5, 1, 2};
    DrawPiece(&c, ppu, (Piece){60, 28, 16, 0, tiles[item]}, 0, 0, bright, palettes[item]);
  }
}
