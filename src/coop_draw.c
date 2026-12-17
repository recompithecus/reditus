#include <string.h>
#include <stdlib.h>
#include "coop.h"
#include "recovery.h"
#include "netplay.h"
#include "funcs.h"
#include "variables.h"
#include "smw_collect_draw.h"
#include "snes/ppu.h"
#include "motion_ppu.h"
#include "common_rtl.h"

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
// Where P2 was and the camera it was drawn against, at the last two captures (motion
// interpolation blends between them); frame is the logic step of the capture.
typedef struct {
  int x, y, cam_x, cam_y, frame;
} Place;
static Place place[2], first[2];

void Coop_Capture(void) {
  uint8 oam[0x2a0], dma[0x19];
  memcpy(oam, oam_buf, sizeof oam);
  memcpy(dma, g_ram + 0xd82, sizeof dma);
  uint8 id = player_current_character, mount = yoshi_stray_yoshi_flag;
  yoshi_stray_yoshi_flag = 0;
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
  first[1] = first[0];
  place[1] = place[0];
  place[0] = (Place){(int16)player_xpos, (int16)player_ypos, (int16)mirror_current_layer1_xpos,
                     (int16)mirror_current_layer1_ypos, snes_frame_counter};
  first[0] = place[0];
  first[0].x = Coop_FirstX();
  first[0].y = Coop_FirstY();
  memcpy(oam_buf, oam, sizeof oam);
  memcpy(g_ram + 0xd82, dma, sizeof dma);
}

static void DrawPiece(Canvas *c, Ppu *ppu, Piece p, int ox, int oy, int bright, int palette) {
  bool portrait = palette < 0;
  if (portrait) palette = -palette - 1;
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
      uint16 color = !palette && index >= 6 ? pose.colors[index] : ppu->cgram[128 + (palette & 7) * 16 + index];
      if (portrait) {
        int row = p.y + y;
        if (row >= 0 && row < c->h) ((uint32 *)(c->p + c->pitch * row))[x] = Collect_ToRgb(color, bright);
        continue;
      }
      if (!palette && Coop_InsidePipe(place[0].cam_x + p.x + x, place[0].cam_y + p.y + y)) continue;
      Collect_Put(c, ox + p.x + x, oy + p.y + y, Collect_ToRgb(color, bright), 256);
      MotionPpu_MarkCanvasPixel(!palette, ox + p.x + x, oy + p.y + y);
    }
  }
}

// The HUD over the picture stays still: its glyph's pixels (Collect_DrawGlyph's) get no
// layer motion from the picture under them.
static void MarkGlyphStill(Ppu *ppu, int x, int y, int tile) {
  int base = PPU_bgTileAdr(ppu, 2);
  for (int r = 0; r < 8; r++) {
    uint16 w = ppu->vram[(base + tile * 8 + r) & 0x7fff];
    for (int i = 0; i < 8; i++)
      if ((w >> (7 - i)) & 0x101)
        MotionPpu_MarkCanvasPixel(false, x + i, y + r);
  }
}

// Local only. Repeated presentation passes do not advance the six-step fade.
typedef struct { int frame, fade, x, y, dx, dy; } Marker;
static Marker markers[2];

static void Indicator(Canvas *c, Ppu *ppu, int seat, int x, int y, int bright) {
  if (!g_coop_markers || !ShowPartner(net_active, net_guest, seat)) return;
  Marker *m = &markers[seat - 1];
  int dx = x < 0 ? -1 : x >= c->w;
  int dy = y < 0 ? -1 : y >= c->h;
  if (m->frame != snes_frame_counter) {
    if (m->frame + 1 != snes_frame_counter) m->fade = 0;
    m->frame = snes_frame_counter;
    if (dx || dy) m->fade += m->fade < 6;
    else m->fade -= m->fade > 0;
  }
  if (!m->fade) return;
  if (dx || dy) {
    m->dx = dx;
    m->dy = dy;
    m->x = x;
    m->y = y;
  }
  dx = m->dx; dy = m->dy;
  int cx = MarkerCenter(m->x, 0, c->w), cy = MarkerCenter(m->y, 44, c->h);
  MotionPpu_ProbeCanvasPoint(seat == 1 ? "marker1" : "marker2", cx, cy);
  int alpha = 256 * m->fade / 6;
  for (int i = 0; i < 2; i++)
    Collect_FillRect(c, cx - 12 + i, cy - 12 + i, cx + 12 - i, cy + 12 - i, i ? 0 : 0x7fff, alpha);
  for (int i = 0; i < 6; ++i) {
    int r = 5 - i;
    for (int j = -r; j <= r; j++)
      Collect_Put(c, cx + (dy ? j : dx * (11 + i)), cy + (dy ? dy * (11 + i) : j), abs(j) == r ? 0xffffff : 0, alpha);
  }
  // The small pose splits its cap and face across the two dynamic tiles.
  uint32 image[16][16] = {0};
  Canvas icon = { (uint8 *)image, sizeof(image[0]), 16, 16 };
  int palette = seat == 1 ? -9 : -1;
  int top = Coop_Power(seat) ? 0 : -12;
  DrawPiece(&icon, ppu, (Piece){0, top, 16, 0, 0}, 0, 0, bright, palette);
  DrawPiece(&icon, ppu, (Piece){0, top + 16, 16, 0, 2}, 0, 0, bright, palette);
  for (int v = 0; v < 16; ++v)
    for (int u = 0; u < 16; ++u)
      Collect_Put(c, cx - 8 + u, cy - 8 + v, image[v][u], alpha);
}

static void Orb(Canvas *c, int x, int y, int bright) {
  // A 32-pixel sprite needs room beyond the game's 16-pixel cargo.
  for (int v = -18; v <= 18; v++) {
    for (int u = -18; u <= 18; u++) {
      int d = u*u + v*v;
      if (d > 342) continue;
      bool shine = (u + 9)*(u + 9) + (v + 10)*(v + 10) < 7;
      uint16 color = d > 305 ? 0 : shine || d > 270 ? 0x7fff : 0x7ee0;
      Collect_Put(c, x + u, y + v, Collect_ToRgb(color, bright), d < 244 && !shine ? 45 : 256);
    }
  }
}

// Netplay: the local camera's offset from the shared one (layer 1's shift) at the last two
// logic steps drawn, so the partner's motion on screen includes the camera's own.
static struct { int frame, x, y; } seat_shift[2];

static void NoteSeatShift(Ppu *ppu) {
  if (seat_shift[0].frame == place[0].frame)
    return;
  seat_shift[1] = seat_shift[0];
  seat_shift[0].frame = place[0].frame;
  seat_shift[0].x = ppu->layerShiftX[0];
  seat_shift[0].y = ppu->layerShiftY[0];
}

void Coop_Render(Ppu *ppu, uint8 *buf, int pitch, int w, int h, int x, int y) {
  if (PPU_forcedBlank(ppu)) return;
  NoteSeatShift(ppu);
  Canvas c = {buf, pitch, w, h};
  int bright = PPU_brightness(ppu);
#ifdef NETPLAY
  if (!Coop_Active() && net_active && !net_guest && Net_Message()) {
    int age = snes_frame_counter - place[0].frame;
    if (age > 0 && age <= 12 && misc_game_mode == 0x14) {
      // Where layer 1 is drawn on this picture (motion interpolation), and moving with it.
      int cx = x + place[0].x - Collect_Layer1X(ppu) + 8;
      int cy = y + place[0].y - Collect_Layer1Y(ppu) + 22;
      for (int u = -1; u <= 1; ++u)
        for (int v = -1; v <= 1; ++v)
          if (u || v) {
            int x0 = cx + u*age*2 - 2, y0 = cy + v*age*2 - 2;
            Collect_FillRect(&c, x0, y0, x0 + 4, y0 + 4, 0x7fff, 256);
            MotionPpu_MarkLayerBox(0, x0, y0, x0 + 4, y0 + 4);
          }
    }
  }
#endif
  if (!Coop_Active()) return;
  for (int seat = 2; seat; --seat) {
    if (seat == 2 ? Coop_PartnerWaiting() : Coop_Waiting()) continue;
    // With motion interpolation, P2 sits where it was on this picture: its screen motion
    // over the step (level motion against the camera's), like an OAM sprite's.
    const Place *a = seat == 1 ? first : place, *b = a + 1;
    int ix = 0, iy = 0;
    bool steps = b->frame + 1 == a->frame && seat_shift[1].frame + 1 == seat_shift[0].frame;
    int sx = seat_shift[0].x - seat_shift[1].x, sy = seat_shift[0].y - seat_shift[1].y;
    int mx = steps ? (a->x - a->cam_x) - (b->x - b->cam_x) - sx : 1000;  // 1000: no step before, where it is now
    int my = steps ? (a->y - a->cam_y) - (b->y - b->cam_y) - sy : 0;
    MotionPpu_CanvasObject(mx, my, &ix, &iy);
    if (seat == 2) {
      MotionPpu_ProbeCanvasObject("p2", a->x, a->x - a->cam_x - seat_shift[0].x);
      for (int i = pose.count - 1; i >= 0; --i)
        DrawPiece(&c, ppu, pose.pieces[i], x + ix, y + iy, bright, 0);
    }
    int px = x + a->x - a->cam_x + 8, py = y + a->y - a->cam_y + 22;
    int cx = px + ix, cy = py + iy;
    // With motion interpolation the bubble and the puff move with their player as one
    // object; the marker slides along its edge with him (only along it: it stays at the edge).
    MotionPpu_OverlayFollowsObject(true);
    if (Coop_Bubble() == seat) Orb(&c, cx, cy, bright);
    if (Coop_Puff(seat)) {
      int d = 25 - Coop_Puff(seat);
      for (int u = -1; u <= 1; ++u)
        for (int v = -1; v <= 1; ++v)
          if (u || v) Collect_FillRect(&c, cx + u*d - 2, cy + v*d - 2, cx + u*d + 2, cy + v*d + 2, 0x7fff, 256);
    }
    bool off_x = px < 0 || px >= c.w, off_y = py < 0 || py >= c.h;
    int jx = 0, jy = 0;
    MotionPpu_CanvasObject(off_x ? 0 : mx, off_y ? 0 : my, &jx, &jy);
    Indicator(&c, ppu, seat, px + jx, py + jy, bright);
    MotionPpu_OverlayFollowsObject(false);
  }
  const uint16 green[4] = {0, 0, 0x220, 0x3e0};
  for (int i = 0; i < 5; ++i) {
    Collect_DrawGlyph(&c, ppu, 16 + i * 8, 32, 0x40 + i, green, Coop_PartnerWaiting(), bright);
    MarkGlyphStill(ppu, 16 + i * 8, 32, 0x40 + i);
  }
  int item = Coop_Reserve();
  if (item && item <= 4) {
    static const uint8 tiles[] = {0, 0x24, 0x26, 0x48, 0xe};
    static const uint8 palettes[] = {0, 4, 5, 1, 2};
    DrawPiece(&c, ppu, (Piece){60, 28, 16, 0, tiles[item]}, 0, 0, bright, palettes[item]);
  }
}
