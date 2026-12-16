#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "coop.h"
#include "recovery.h"
#include "netplay.h"
#include "funcs.h"
#include "smw_rtl.h"
#include "smw_screen_shape.h"
#include "variables.h"

// Only actor-owned bytes move. In particular $19 ends immediately before
// the scroll registers, $97 before block coordinates and $1490 before
// sprite displacement. Offsets match variables.h including its word aliases.
static const struct { uint16 start, end; } fields[] = {
  {0x15,0x19}, {0x71,0x81}, {0x88,0x8c}, {0x90,0x97}, {0xd1,0xd4},
  {0xdc2,0xdc2}, {0x13da,0x13f0}, {0x13f3,0x13f3}, {0x13f9,0x13fb},
  {0x13ff,0x13ff}, {0x1407,0x1409}, {0x140d,0x140d}, {0x1470,0x1471},
  {0x148f,0x1490}, {0x1496,0x14a6}, {0x1697,0x1697}, {0x185c,0x185c}, {0x1878,0x187a},
  {0x188b,0x188b}, {0x1891,0x1891}, {0x18bd,0x18be}, {0x18c2,0x18c2},
  {0x18d2,0x18d3},
};

typedef struct { uint8 bytes[0x1900]; } Actor;
static Actor partner;
static bool live, trace, second;
static uint8 wait[2], held_by[12];
static unsigned tick;
// Queue the second exit in simulation steps, not presentation frames.
static struct { int delay, action, x, y; } outlet;

static bool Emerging(void) { return outlet.action != 0; }
static bool PipeExit(void) {
  return player_current_state == 7 ||
         ((player_current_state == 5 || player_current_state == 6) && player_pipe_action >= 4);
}

// The partner is composited after the foreground. Clip to the pipe lip
// instead of drawing through its body. Coordinates are world pixels.
bool Coop_InsidePipe(int x, int y) {
  switch (outlet.action) {
  case 4: return x >= outlet.x + 2;
  case 5: return x < outlet.x + 14;
  case 6: return y >= outlet.y + 2;
  case 7: return y < outlet.y + 15;
  case 8: return x - outlet.x < y - outlet.y - 4;
  default: return false;
  }
}
static struct {
  int seat, age, side, x, y, outside[2], puff, popped, leader;
} recovery;

int Coop_Bubble(void) { return live ? recovery.seat : 0; }
int Coop_Puff(int seat) { return recovery.popped == seat ? recovery.puff : 0; }
static bool Floating(int i) { return recovery.seat == i + 1; }
bool g_coop_enabled, g_coop_warp, g_coop_markers = true;

static void Exchange(void) {
  for (unsigned i = 0; i < sizeof(fields)/sizeof(*fields); ++i) {
    for (int j = fields[i].start; j <= fields[i].end; ++j) {
      uint8 tmp = g_ram[j];
      g_ram[j] = partner.bytes[j];
      partner.bytes[j] = tmp;
    }
  }
  second = !second;
}

static int OtherX(void) { return partner.bytes[0x94] | partner.bytes[0x95] << 8; }
static int OtherY(void) { return partner.bytes[0x96] | partner.bytes[0x97] << 8; }
// During P2 capture the lead is stored in the exchanged actor.
int Coop_FirstX(void) { return (int16)OtherX(); }
int Coop_FirstY(void) { return (int16)OtherY(); }
int Coop_Power(int seat) { return seat == 1 ? player_current_power_up : partner.bytes[0x19]; }
int Coop_Reserve(void) { return partner.bytes[0xdc2]; }
bool Coop_Active(void) { return live && misc_game_mode == 0x14; }
bool Coop_Waiting(void) { return live && wait[second]; }
bool Coop_PartnerRiding(void) { return live && !second && partner.bytes[0x187a]; }
bool Coop_PartnerWaiting(void) { return live && (wait[1] || outlet.delay); }

bool Coop_Frame(void) {
  if (!g_coop_enabled)
    return false;
  if (misc_game_mode != 0x14 || timer_end_level || timer_end_level_via_keyhole || player_current_state == 9) {
    if (live && trace) fprintf(stderr, "leave %u mode=%x state=%d goal=%d\n", tick, misc_game_mode, player_current_state, timer_end_level);
    live = false;
    if (misc_game_mode < 0xb || (misc_game_mode == 0x14 && player_current_state == 9))
      memset(&partner, 0, sizeof partner);
  }
  return true;
}

static void Join(int x, int y, uint8 power, uint8 item, int grace) {
  for (unsigned i = 0; i < sizeof(fields)/sizeof(*fields); ++i)
    memset(g_ram + fields[i].start, 0, fields[i].end - fields[i].start + 1);
  player_xpos = player_current_xpos = x;
  player_ypos = player_current_ypos = y;
  player_current_power_up = power;
  player_current_item_box = item;
  timer_player_hurt = grace;
  player_facing_direction = 1;
  player_in_air_flag = 1;
}

static void Bubble(void) {
  if (g_coop_warp) {
    Join(OtherX(), OtherY() - 8, player_current_power_up, player_current_item_box, 48);
    return;
  }
  recovery.x = (int16)player_xpos;
  recovery.side = recovery.x <= (int16)OtherX() ? -1 : 1;
  recovery.outside[second] = 0;
  recovery.y = (int16)player_ypos;
  recovery.seat = second + 1;
  recovery.leader = 0;
  recovery.age = 0;
  if (trace) fprintf(stderr, "bubble %u p%d start=%d,%d leader=%d,%d\n", tick, second+1, recovery.x, recovery.y, OtherX(), OtherY());
  Join(recovery.x, recovery.y, player_current_power_up, player_current_item_box, 0);
}

static void Float(void) {
  if (recovery.puff) recovery.puff--;
  if (!recovery.seat || flag_sprites_locked) return;
  if (Floating(1)) Exchange();
  int t = ++recovery.age;
  int leader = (int16)OtherX(), top = (int16)OtherY();
  int bob = abs((t % 32) - 16) / 4 - 2;
  int dest = leader + 24 * recovery.side;
  int left = mirror_current_layer1_xpos - SmwSharedPicture().left;
  int right = mirror_current_layer1_xpos + 256 + SmwSharedPicture().right;
  if (dest < left + 8) dest = left + 8;
  if (dest > right - 24) dest = right - 24;
  int x = Flight(t, recovery.x, dest);
  int y = Flight(t, recovery.y, top - 24) - 24 + abs((t < 60 ? t : 60) - 30) * 4 / 5 + bob;
  player_xpos = player_current_xpos = x;
  player_ypos = player_current_ypos = y;
  int dx = abs(x - leader), dy = abs(y - top);
  bool action = second ? (io_controller_press1_copyp2 | io_controller_press2_copyp2) & 0xc0 :
                         (io_controller_press1 | io_controller_press2) & 0xc0;
  int sy = y - mirror_current_layer1_ypos + 20;
  bool visible = x >= left && x + 16 <= right && sy >= -SmwSharedPicture().top && sy < 224 + SmwSharedPicture().bottom;
  // Check the leader against the previous bubble too: the new target follows
  // every step, so running back into it must not just push it away.
  // The leader can touch the rim by moving back from the resting gap.
  bool touch = abs(leader - recovery.x) < 24 && abs(top - recovery.y) < 26;
  if (t >= 60) { recovery.x = x; recovery.y = y; }
  if (visible && ((action && dx <= 32 && dy <= 32) || (t > 10 && ((dx < 16 && dy < 23) || (t > 60 && touch))))) {
    recovery.popped = recovery.seat;
    recovery.seat = 0;
    recovery.puff = 10;
    Join(x, y, player_current_power_up, player_current_item_box, 60);
    io_sound_ch3 = 1;  // coin
    if (trace) fprintf(stderr, "pop %u p%d age=%d\n", tick, second+1, t);
  }
  if (second) Exchange();
}

static void CatchUp(void) {
  // The native camera has a dead zone. Measure the available space *after*
  // its edge slide rather than assuming identical margins on both sides.
  int left = mirror_current_layer1_xpos - SmwSharedPicture().left;
  int right = mirror_current_layer1_xpos + 256 + SmwSharedPicture().right;
  if (wait[0] || wait[1] || flag_sprites_locked || recovery.seat)
    return;
  // A runner at the movement stop cannot cross the clipping plane. Pull
  // the trailing partner forward before that stop, not after clipping.
  for (int i = 0; i < 2; ++i) {
    int pos = (int16)player_xpos;
    bool pushing = (pos >= right - 28 && (int8)player_xspeed > 0 && OtherX() < pos) ||
                   (pos <= left + 12 && (int8)player_xspeed < 0 && OtherX() > pos && left > 0);
    if (pushing && abs(pos - OtherX()) > (right - left) / 2) {
      Exchange();
      if (!player_current_state && !player_riding_yoshi_flag && !player_carrying_something_flag2) {
        if (trace) fprintf(stderr, "follow %u p%d x=%d bounds=%d:%d partner=%d\n", tick, second+1, player_xpos, left, right, OtherX());
        Bubble();
        Exchange();
        return;
      }
      Exchange();
    }
    int x = (int16)player_xpos, y = (int16)(player_ypos - mirror_current_layer1_ypos);
    bool outside = x + 16 <= left || x >= right || y + 32 < -SmwSharedPicture().top || y >= 224 + SmwSharedPicture().bottom;
    recovery.outside[i] = outside ? recovery.outside[i] + 1 : 0;
    outside = g_coop_warp ? (x < left + 3 || x > right - 19 || y < -30) :
              (recovery.outside[i] >= 120 || y < -30 - SmwSharedPicture().top);
    if (outside && !player_current_state && !player_riding_yoshi_flag && !player_carrying_something_flag2) {
      if (trace) fprintf(stderr, "catch %u p%d x=%d bounds=%d:%d partner=%d\n", tick, i+1, x, left, right, OtherX());
      Bubble();
      if (second) Exchange();
      return;
    }
    Exchange();
  }
}

// Both peers advance BOTH cameras. No local resolution or seat choice in
// the simulation; only presentation selects one. Never move the streamer.
static CoopView views[2];
CoopView Coop_View(int seat) {
  return views[seat];
}

static void FollowSeats(void) {
  int w, h;
  if (!net_active || !SmwLevelExtent(&w, &h)) return;
  for (int i = 0; i < 2; i++) {
    CoopView *v = &views[i];
    int x = (int16)(i ? OtherX() : player_xpos);
    int y = (int16)(i ? OtherY() : player_ypos);
    if (wait[i] || (i && outlet.delay)) continue;
    v->x = FollowAxis(v->x, x, player_relative_position_needed_to_scroll_screen,
                      6, 6, 16, 224, w - 256);
    // On horizontal levels the standard vertical scroll waits for a
    // landing. Keep ordinary jumps steady, but follow high flights.
    bool air = i ? partner.bytes[0x72] : player_in_air_flag;
    int up = air && !flag_scroll_up_to_player ? 0 : 3;
    v->y = FollowAxis(v->y, y, 112, up, 5, 32, 192, h - 224);
  }
}

static void BeginPair(void) {
  trace = getenv("SMW_COOP_TRACE") != NULL;
  live = true;
  tick = 0;
  views[0] = views[1] = (CoopView){mirror_current_layer1_xpos, mirror_current_layer1_ypos};
  memset(&recovery, 0, sizeof recovery);
  memset(held_by, 0, sizeof held_by);
  wait[0] = wait[1] = 0;
  memset(&outlet, 0, sizeof outlet);
  if (PipeExit()) {
    outlet.delay = 12;
    // The diagonal launch is a separate state, not a pipe direction.
    // Run it for both players so both retain its airborne speed.
    outlet.action = player_current_state == 7 ? 8 : player_pipe_action;
    outlet.x = player_xpos;
    outlet.y = player_ypos;
  }
  Exchange();
  if (Emerging()) {
    Join(outlet.x, outlet.y, player_current_power_up, player_current_item_box, 0);
    player_current_state = partner.bytes[0x71];
    player_facing_direction = partner.bytes[0x76];
    player_timer_pipe_warping = partner.bytes[0x88];
    player_pipe_action = partner.bytes[0x89];
    player_current_layer_priority = 2;
  } else {
    Join(OtherX() + (OtherX() <= 32 ? 32 : 0), OtherY(), player_current_power_up, player_current_item_box, 0);
  }
  Exchange();
}

void Coop_DropIn(bool join) {
  live = second = false;
  g_coop_enabled = join;
  memset(&partner, 0, sizeof partner);
  memset(&recovery, 0, sizeof recovery);
  memset(&outlet, 0, sizeof outlet);
  memset(views, 0, sizeof views);
  memset(wait, 0, sizeof wait);
  memset(held_by, 0, sizeof held_by);
  tick = 0;
  if (!join || misc_game_mode != 0x14) return;
  BeginPair();
  Exchange();
  Join(OtherX() + 24, OtherY() - 24, 0, 0, 0);
  bool warp = g_coop_warp;
  g_coop_warp = false;
  Bubble();
  g_coop_warp = warp;
  recovery.age = 60;
  Exchange();
}

void Coop_Camera(void) {
  if (!live && g_coop_enabled && misc_game_mode == 0x14 && !misc_intro_level_flag &&
      (!player_current_state || PipeExit()) && !timer_end_level && !timer_end_level_via_keyhole)
    BeginPair();
  if (!live) {
    HandleStandardLevelCameraScroll();
    return;
  }
  ++tick;
  FollowSeats();
  Coop_Probe(tick, OtherX(), OtherY(), partner.bytes[0x19], Coop_Reserve(), partner.bytes[0x187a]);
  if (Emerging()) {
    HandleStandardLevelCameraScroll();
    return;
  }
  Float();
  uint16 x = player_xpos, y = player_ypos;
  if (wait[0] || Floating(0)) {
    player_xpos = OtherX();
    player_ypos = OtherY();
  } else if (!wait[1] && !Floating(1)) {
    int delta = (int16)(OtherX() - x);
    int target = x + delta / 2;
    if (!g_coop_warp && abs(delta) > 144) {
      if (!recovery.leader) {
        int a = (int8)player_xspeed, b = (int8)partner.bytes[0x7b];
        recovery.leader = abs(a) >= abs(b) ? 1 : 2;
      }
      target = Flight(abs(delta) - 144, target, recovery.leader == 1 ? x : OtherX());
    } else recovery.leader = 0;
    player_xpos = target;
  }
  HandleStandardLevelCameraScroll();
  player_xpos = x;
  player_ypos = y;
  CatchUp();
}

bool Coop_WideBoundary(void) {
  if (!live || flag_side_exits)
    return false;
  int x = (int16)(player_xpos - mirror_current_layer1_xpos);
  if (x < 8 - SmwSharedPicture().left || (int16)player_xpos < 8)
    player_blocked_flags |= 2;
  int width = (misc_level_layout_flags & 1) ? 512 : camera_last_screen_horiz * 256;
  if (x > 232 + SmwSharedPicture().right || (width && (int16)player_xpos > width - 24))
    player_blocked_flags |= 1;
  return true;
}

bool Coop_Falling(void) {
  if (!live || g_coop_warp || recovery.seat || wait[0] || wait[1] || partner.bytes[0x71] == 9 ||
      !(counter_timer_ones | counter_timer_tens | counter_timer_hundreds)) return false;
  if (trace) fprintf(stderr, "pit %u p%d\n", tick, second+1);
  Bubble();
  return true;
}

bool Coop_Down(void) {
  if (live && recovery.seat) {
    if (Floating(second)) return true;
    if (trace) fprintf(stderr, "last down %u p%d\n", tick, second+1);
    recovery.seat = 0;
    return false;
  }
  if (!live || !(counter_timer_ones | counter_timer_tens | counter_timer_hundreds))
    return false;
  if (wait[!second]) {
    wait[!second] = 0;
    return false;
  }
  if (!wait[second]) {
    wait[second] = 64;
    io_sound_ch1 = 4;
    if (trace)
      fprintf(stderr, "down %u p%d x=%d y=%d slot=%d\n", tick, second + 1, player_xpos, player_ypos, spr_current_slotid);
  }
  return true;
}

static void Recover(void) {
  if (!wait[second] || --wait[second])
    return;
  Join(OtherX(), OtherY() - 8, 0, player_current_item_box, 96);
  if (trace)
    fprintf(stderr, "return %u p%d x=%d y=%d\n", tick, second + 1, player_xpos, player_ypos);
}

void Coop_PrepareDraw(void) {
  if (!live)
    return;
  Recover();
  Exchange();
  Recover();
  io_controller_hold2 = io_controller_hold2_copyp2;
  io_controller_hold1 = io_controller_hold1_copyp2 | (io_controller_hold2 & 0xc0);
  io_controller_press2 = io_controller_press2_copyp2;
  io_controller_press1 = io_controller_press1_copyp2 | (io_controller_press2 & 0x40);
  // The mount owns ordinary world OAM and two additional DMA pointers.
  // Resolve it once outside the private body capture, as the actual rider.
  if (player_riding_yoshi_flag && yoshi_stray_yoshi_flag)
    PlayerGFXRt_01EA70();
  if (!Coop_PartnerWaiting())
    Coop_Capture();
  UpdateCurrentPlayerPositionRAM();
  Exchange();
}

static void Turn(void) {
  GameMode14_InLevel_HandlePlayerState();
  if (io_controller_press1 & 0x20) {
    uint16 camera = mirror_current_layer1_xpos;
    // Drop from above the requesting seat, not the other side of a wide level.
    if (live) mirror_current_layer1_xpos = player_xpos - 120;
    DropReservedItem();
    mirror_current_layer1_xpos = camera;
  }
}

// Input and actor fields are excluded. The rest includes shared scratch,
// audio, Map16 mutations and spawns, so report the changed addresses too.
static uint8 before[sizeof g_ram];
static uint32 SharedHash(bool after) {
  uint32 hash = 2166136261u;
  unsigned range = 0;
  for (unsigned i = 0; i < sizeof g_ram; ++i) {
    if (range < sizeof(fields)/sizeof(*fields) && fields[range].start == i) {
      i = fields[range++].end;
      continue;
    }
    hash = (hash ^ g_ram[i]) * 16777619u;
    if (after && before[i] != g_ram[i])
      fprintf(stderr, " %x", i);
  }
  return hash;
}

// End an actor binding even when an exit starts inside a sprite call. The
// lead inherits the travelling actor's pose and location, not its inventory.
static void FinishSecond(void) {
  bool exit = player_current_state >= 5 || timer_end_level || misc_game_mode != 0x14;
  if (!exit) {
    Exchange();
    return;
  }
  uint8 power = partner.bytes[0x19], reserve = partner.bytes[0xdc2];
  partner.bytes[0x19] = player_current_power_up;
  partner.bytes[0xdc2] = player_current_item_box;
  player_current_power_up = power;
  player_current_item_box = reserve;
  live = second = false;
}

void Coop_PlayerTurns(void) {
  if (!live) {
    Turn();
    return;
  }
  if (Emerging()) {
    // Only P1 controls the world lock and mount. Run P2's own pipe
    // movement, not a second level transition or a normal player turn.
    Turn();
    if (misc_game_mode != 0x14 || timer_end_level || player_current_state == 9) {
      live = false;
      return;
    }
    if (outlet.delay) {
      --outlet.delay;
      return;
    }
    uint8 lock = flag_sprites_locked, mount = yoshi_in_pipe;
    Exchange();
    GameMode14_InLevel_HandlePlayerState();
    if (trace) fprintf(stderr, "exit %u p2 state=%d pos=%d,%d speed=%d,%d\n", tick,
                       player_current_state, player_xpos, player_ypos, (int8)player_xspeed, (int8)player_yspeed);
    if (!player_current_state) {
      outlet.action = 0;
      timer_player_hurt = 12;
    }
    Exchange();
    flag_sprites_locked = lock;
    yoshi_in_pipe = mount;
    return;
  }
  bool decrement = !flag_sprites_locked;
  if (!wait[0] && !Floating(0))
    Turn();
  if (timer_end_level || player_current_state >= 5 || misc_game_mode != 0x14) {
    live = false;
    return;
  }
  Exchange();
  uint32 prior = 0;
  if (trace) {
    memcpy(before, g_ram, sizeof before);
    prior = SharedHash(false);
  }
  if (decrement)
    for (int i = 0x1496; i <= 0x14a6; ++i)
      if (g_ram[i]) --g_ram[i];
  player_hide_player_tile_flags = 0;
  if (!wait[1] && !Floating(1) && !player_freeze_player_flag)
    Turn();
  if (trace) {
    fprintf(stderr, "pair %u %d,%d %d,%d %02x:%02x wait=%d,%d %08x", tick,
            OtherX(), OtherY(), WORD(before[0x94]), WORD(before[0x96]), partner.bytes[0x15], before[0x15],
            wait[0], wait[1], prior);
  }
  player_carrying_something_flag1 = player_carrying_something_flag2;
  player_carrying_something_flag2 = misc_player_on_solid_sprite = flag_player_in_lakitus_cloud = 0;
  if (trace)
    fprintf(stderr, " -> %08x\n", SharedHash(true));
  FinishSecond();
}

static int Distance(int x, int y, int sx, int sy) {
  return abs((int16)(x - sx)) + abs((int16)(y + 12 - sy));
}

void Coop_Score(uint8 k, uint8 amount) {
  if (live && trace)
    fprintf(stderr, "score %u p%d bubble=%d slot=%d type=%d x=%d player=%d\n", tick,
            second+1, recovery.seat, k, amount, GetSprXPos(k), player_xpos);
}

// Extended sprites use the currently bound player, unlike slot sprites.
void Coop_World(void) {
  bool swap = live && Floating(0);
  if (swap) Exchange();
  GameMode14_InLevel_Bank02();
  if (swap) FinishSecond();
}

void Coop_Sprite(uint8 k) {
  if (!live || !spr_current_status[k]) {
    ProcessNormalSprites_HandleSprite(k);
    return;
  }
  int x = GetSprXPos(k), y = GetSprYPos(k);
  bool use_second = Distance(OtherX(), OtherY(), x, y) < Distance(player_xpos, player_ypos, x, y);
  if (spr_current_status[k] == 11)
    use_second = held_by[k];
  if (spr_spriteid[k] == 0x35 && (player_riding_yoshi_flag || partner.bytes[0x187a]))
    use_second = !player_riding_yoshi_flag;
  use_second = !Emerging() && !wait[1] && !Floating(1) && (wait[0] || Floating(0) || use_second);
  if (use_second) Exchange();
  ProcessNormalSprites_HandleSprite(k);
  // The original sets the rider flag in the *next draw*. Keep the
  // mounting seat bound across this one-tick gap or P1 steals the mount.
  if (spr_spriteid[k] == 0x35 && spr_current_status[k] == 8 && spr_table00c2[k] == 1 && !player_riding_yoshi_flag)
    player_riding_yoshi_flag = 1;
  held_by[k] = use_second;
  if (trace && (player_current_state || player_riding_yoshi_flag) && tick % 16 == 0 && spr_current_status[k])
    fprintf(stderr, "actor %u p%d sprite=%02x state=%d power=%d reserve=%d riding=%d\n", tick, second+1,
            spr_spriteid[k], player_current_state, player_current_power_up, player_current_item_box, player_riding_yoshi_flag);
  if (use_second) FinishSecond();
  else if (player_current_state == 9 || timer_end_level) live = false;
}

#ifdef NETPLAY
// The checkpoint and the transfer walk exactly the same actor-owned bytes.
void Coop_State(void (*visit)(void *, size_t)) {
  visit(&partner, sizeof partner);
  visit(&live, sizeof live);
  visit(wait, sizeof wait);
  visit(held_by, sizeof held_by);
  visit(&tick, sizeof tick);
  visit(&recovery, sizeof recovery);
  visit(&outlet, sizeof outlet);
  visit(views, sizeof views);
  trace = getenv("SMW_COOP_TRACE") != NULL;
}
#endif
