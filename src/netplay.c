#ifdef NETPLAY
// Two seats. Adapted from the nonce echo, input window, memory sync and
// checkpoint protocol in vegas-dream-recomp 370e9a3, port/recipe/netplay.c.
#include "netplay.h"
#include "net_delay.h"
#include "util.h"
#include "netplay_build.h"
#include "netplay_transport.h"
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <SDL.h>
#include "common_rtl.h"
#include "variables.h"
#include "config.h"
#include "coop.h"
#include "screen_shape.h"
#include "smw_qol.h"
#include "smw_collect.h"
#include "smw_screen_shape.h"

// Both supported targets are little endian with the same wire layout. No
// pointers, C bools, or variable-sized fields on the wire. End is exclusive.
enum { Window = 64, Period = 120, Chunk = 640 };
typedef struct {
  uint32_t at, waits;
  uint8_t digest[32];
} Check;

typedef struct {
  uint64_t nonce, echo;
  uint32_t protocol, guest, delay, settings, width, height, active_width, active_height;
  uint8_t assets[32], build[32], rom[32], save[32];
  uint32_t size, offset, ready, end, stop, mismatch;
  uint32_t stamp, sample, p95;
  Check checks[2];
  uint32_t inputs[Window];
  uint8_t data[Chunk];
} Packet;
_Static_assert(sizeof(Packet) <= NETPLAY_MAX_DATAGRAM, "packet exceeds path MTU");
static Packet out = {.protocol = 0x36504e52};
static const NetplayTransport *transport;
static void *ctx;
static const char *address, *host_port;
static bool tailcat, solo;
static ByteArray snapshot;
static bool (*show)(unsigned);
static uint32_t note_until;
static const char *note;
const char *Net_Message(void) { return note && !SDL_TICKS_PASSED(SDL_GetTicks(), note_until) ? note : NULL; }
unsigned Net_Progress(void) { return out.offset <= out.size && out.size ? 100 * out.offset / out.size : 0; }
static FILE *stream;
static uint32_t frame, received, remote[Window], matched, stalls, waited;
static Check peer[2];
static uint32_t hash_stalls, last_stalls, slow_until, change_at, target;
static NetDelay delay;

bool Net_Slow(void) { return frame < slow_until; }
unsigned Net_Link(void) { return out.p95; }
unsigned Net_Delay(void) { return delay.current; }
enum { Quit = 1, Error = 2 };
bool net_active, net_guest;
uint8_t net_apu;

static void Send(void) {
  if ((net_guest || out.echo) && !transport->send(ctx, (const uint8_t *)&out, sizeof out)) {
    fprintf(stderr, "netplay: transport send failed\n");
    exit(1);
  }
}

void Net_Close(void) {
  if (transport) {
    if (!out.stop) out.stop = Quit;
    for (int i = 0; i < 3; i++) Send();
    transport->close(ctx);
    transport = NULL;
  }
  if (stream) fclose(stream);
  stream = NULL;
}

static _Noreturn void Fail(const char *why) {
  out.stop = Error;
  fprintf(stderr, "netplay: %s at frame %u\n", why, frame);
  Net_Close();
  exit(1);
}

int Net_Arg(int argc, char **argv) {
  if (strncmp(argv[0], "--netplay", 9)) return 0;
  if (argc < 2) Fail("missing option value");
  const char *v = argv[1];
  if (!strcmp(argv[0], "--netplay")) {
    if (net_active) Fail("duplicate role");
    net_active = true;
    if (!strcmp(v, "host")) return 2;
    if (!strncmp(v, "host:", 5)) {
      host_port = v + 5;
      if (!*host_port || *host_port == '0' || strspn(host_port, "0123456789") != strlen(host_port) ||
          strtoul(host_port, NULL, 10) > 65535) Fail("expected UDP port 1..65535");
      return 2;
    }
    if (strcmp(v, "join") || argc < 3 || !*argv[2]) Fail("expected host[:PORT] or join ADDR");
    net_guest = true;
    address = argv[2];
    return 3;
  }
  if (!strcmp(argv[0], "--netplay-delay")) {
    if (!*v || strspn(v, "0123456789") != strlen(v) || strtoul(v, NULL, 10) > 30)
      Fail("delay must be 0..30");
    out.delay = atoi(v);
  } else if (!strcmp(argv[0], "--netplay-transport")) {
    tailcat = !strcmp(v, "tailcat");
    if (!tailcat && strcmp(v, "udp")) Fail("expected udp or tailcat");
  } else Fail("unknown option");
  return 2;
}

void Net_Config(void) {
  if (tailcat && host_port) Fail("host port requires UDP");
  solo = !net_active && getenv("SMW_NET_REPLAY");
  net_active |= solo;
  if (!net_active) return;
  extern char **environ;
  for (char **e = environ; *e; e++)
    if (!strncmp(*e, "SMW_TEST_", 9)) Fail("test aids disabled");
  g_coop_enabled = net_guest || solo;
  g_config.autosave = g_config.save_playthrough = false;
  // Sidecar state may affect local pixels but never which objects spawn.
  if (net_guest) {
    g_config.collect_coins = kCollectCoins_Off;
    g_config.collect_banner = g_config.collect_hud = g_config.collect_marks = false;
  } else if (g_config.collect_coins != kCollectCoins_Off) {
    g_config.collect_coins = kCollectCoins_Vanilla;
  }
  g_config.collect_checklist = g_config.collect_tracker = false;
  g_qol.rewind = g_qol.continue_latest = g_qol.skip_seen_messages = false;
  g_qol.companion_port = g_qol.companion_writes = g_qol.companion_settings = false;
  g_qol.play_time = g_qol.achievements = g_qol.native_toggle = false;
  g_qol.map_speed = 1;
  out.settings = g_qol.save_every_exit | g_qol.retry << 1 | g_qol.skip_tally << 2 |
                 g_qol.exit_anywhere << 3 | g_config.extend_y << 4 | g_config.no_sprite_limits << 5 |
                 g_config.new_renderer << 6 | g_qol.skip_intro << 7 | g_coop_warp << 8;
}

bool Net_Command(unsigned cmd) {
  return cmd == kKeys_Fullscreen || cmd == kKeys_WindowBigger || cmd == kKeys_WindowSmaller ||
         cmd == kKeys_DisplayPerf || cmd == kKeys_VolumeUp || cmd == kKeys_VolumeDown;
}

static EVP_MD_CTX *md;
static void Begin(void) {
  if (!md) md = EVP_MD_CTX_new();
  if (!md || !EVP_DigestInit_ex(md, EVP_sha256(), NULL)) Fail("SHA-256 init failed");
}
static void Add(const void *data, size_t size) {
  if (!EVP_DigestUpdate(md, data, size)) Fail("SHA-256 update failed");
}
static void Finish(uint8_t hash[32]) {
  if (!EVP_DigestFinal_ex(md, hash, NULL)) Fail("SHA-256 failed");
}
static void Hash(const void *data, size_t size, uint8_t hash[32]) {
  Begin(); Add(data, size); Finish(hash);
}
void Net_Assets(const void *data, size_t size) {
  if (net_active) Hash(data, size, out.assets);
}
// Hash a target-independent manifest. ELF bytes vary by architecture and
// are useful for diagnostics only. Never substitute an unknown revision.
_Static_assert(sizeof(NET_SOURCE) == 41, "need full source commit");
static void BuildIdentity(void) {
  const char manifest[] = NET_SOURCE "\n" NET_FLAGS;
  Hash(manifest, sizeof manifest - 1, out.build);
  fprintf(stderr, "netplay: protocol=%08x source=%s flags=%s\n", out.protocol, NET_SOURCE, NET_FLAGS);
  FILE *f = fopen("/proc/self/exe", "rb");
  if (!f) Fail("cannot open executable");
  uint8_t buf[16384];
  Begin();
  size_t n;
  while ((n = fread(buf, 1, sizeof buf, f))) Add(buf, n);
  if (ferror(f)) Fail("cannot read executable");
  fclose(f);
  uint8_t executable[32];
  Finish(executable);
  fprintf(stderr, "netplay: executable SHA-256 ");
  for (int i = 0; i < 32; i++) fprintf(stderr, "%02x", executable[i]);
  fputc('\n', stderr);
}

// Until the initial drawable is measured, use solo Fill. Thereafter these
// margins are exact for simulation and upper bounds only for presentation.
int net_extra_x = kSmwScreenShapeNoCap, net_extra_y = kSmwScreenShapeNoCap;

static void SealArea(const Packet *p) {
  if (p->width < 256 || p->height < 224 || p->width > 8192 || p->height > 8192 ||
      ((p->width | p->height) & 1) || (uint64_t)p->width * p->height > 4194304)
    Fail("invalid view");
  net_extra_x = ScreenShape_UnionMargin(out.width, p->width, kScreenShapeNativeWidth);
  net_extra_y = ScreenShape_UnionMargin(out.height, p->height, kScreenShapeNativeHeight);
  out.active_width = kScreenShapeNativeWidth + 2 * net_extra_x;
  out.active_height = kScreenShapeNativeHeight + 2 * net_extra_y;
}

static void Identity(const Packet *p) {
  if (memcmp(out.assets, p->assets, 32)) Fail("asset SHA-256 mismatch");
  if (memcmp(out.build, p->build, 32)) Fail("source revision or build flags mismatch");
  if (memcmp(out.rom, p->rom, 32)) Fail("ROM SHA-256 mismatch");
  if (out.settings != p->settings) Fail("game settings mismatch");
  if (p->delay > 30) Fail("invalid delay");
  out.delay = SDL_max(out.delay, p->delay);
  if (out.size != p->size) Fail("save size mismatch");
  SealArea(p);
  if (net_guest) memcpy(out.save, p->save, 32);
}

// Each host probe carries its own clock reading. Accept only the first
// matching echo; neither clock synchronisation nor UDP ordering is required.
static uint32_t show_since;
static void ChooseDelay(unsigned ms, unsigned frames) {
  out.p95 = ms;
  out.delay = delay.minimum = delay.current = frames;
  out.end = received = frames;
  show_since = SDL_GetTicks();
  fprintf(stderr, "netplay: link samples=%d p95=%u ms delay=%u\n", kProbeCount, ms, frames);
  Send();
}

static bool Measure(const Packet *p) {
  static unsigned samples[kProbeCount];
  if (net_guest) {
    if (out.p95) return p->p95 == out.p95 && p->delay == out.delay;
    if (p->p95) {
      if (p->p95 > 120000 || p->delay != NetDelay_Min(p->p95, out.delay)) Fail("invalid negotiated delay");
      ChooseDelay(p->p95, p->delay);
    } else if (p->sample) {
      out.stamp = p->stamp;
      out.sample = p->sample;
      Send();
    }
  } else if (out.p95) {
    return p->p95 == out.p95 && p->delay == out.delay && SDL_GetTicks() - show_since >= 480;
  } else {
    uint32_t now = SDL_GetTicks();
    if (out.sample && (p->sample != out.sample || p->stamp != out.stamp)) return false;
    if (out.sample) samples[out.sample - 1] = now - out.stamp;
    if (out.sample == kProbeCount) {
      unsigned ms = SDL_max(1u, NetDelay_P95(samples));
      ChooseDelay(ms, NetDelay_Min(ms, out.delay));
    } else {
      out.sample++;
      out.stamp = now;
      Send();
    }
  }
  return false;
}

static void SyncSave(const Packet *p) {
  if (p->offset > out.size) return;
  if (net_guest) {
    if (p->offset != out.offset) return;
    uint32_t n = SDL_min(Chunk, out.size - out.offset);
    memcpy(snapshot.data + out.offset, p->data, n);
    out.offset += n;
    if (out.offset == out.size) {
      uint8_t actual[32];
      Hash(snapshot.data, out.size, actual);
      if (memcmp(actual, out.save, 32)) Fail("snapshot mismatch");
      RtlLoadState(snapshot.data, snapshot.size - 4);
      memcpy(&snes_frame_counter, snapshot.data + snapshot.size - 4, 4);
      SmwScreenShape_Relatch();
      out.ready = 1;
    }
    if (out.ready || !(out.offset % (Chunk * 24))) Send();
  } else {
    if (p->ready && p->offset == out.size) { out.ready = 1; Send(); return; }
    for (unsigned i = 0; i < 24; i++) {
      out.offset = p->offset + i * Chunk;
      if (out.offset >= out.size) break;
      memcpy(out.data, snapshot.data + out.offset, SDL_min(Chunk, out.size - out.offset));
      Send();
    }
  }
}

// Repeat both N and N-120 in every packet. At most two contiguous
// checkpoints can be outstanding. A newer result never retires a gap.
static void Compare(void) {
  while (frame - matched >= Period) {
    uint32_t n = matched + Period, slot = n / Period % 2;
    if (peer[slot].at != n) return;
    if (memcmp(out.checks[slot].digest, peer[slot].digest, 32)) {
      out.mismatch = n;
      fprintf(stderr, "netplay: state hash mismatch at checkpoint %u; stopping at frame %u\n", n, frame);
      out.stop = Error;
      Net_Close();
      exit(1);
    }
    unsigned a = out.checks[slot].waits, b = peer[slot].waits;
    if (a >= kSlowWaits || b >= kSlowWaits) slow_until = frame + 180;
    target = NetDelay_Target(&delay, a, b);
    if (target != delay.current) change_at = n + delay.current;
    matched = n;
  }
}

static void ReceiveChecks(const Check checks[2]) {
#ifdef NETPLAY_DIAGNOSTICS
  // Drop just the first guest digest until admission blocks at step 240.
  static uint32_t release;
  bool hold = !net_guest && getenv("SMW_NET_HOLD_CHECK");
  if (hold && frame == 2 * Period && !release) release = SDL_GetTicks() + 80;
#endif
  for (int i = 0; i < 2; i++) {
    uint32_t n = checks[i].at;
    if (n <= matched || n - matched > 2 * Period || n % Period || n / Period % 2 != i) continue;
#ifdef NETPLAY_DIAGNOSTICS
    if (hold && n == Period && (!release || !SDL_TICKS_PASSED(SDL_GetTicks(), release))) continue;
#endif
    peer[i] = checks[i];
  }
  Compare();
}

static _Noreturn void QuitSession(const char *why) {
  fprintf(stderr, "netplay: %s at frame %u; hash_stalls=%u\n", why, frame, hash_stalls);
  Net_Close();
  SDL_Quit();
  exit(0);
}

static bool connected, left;
static void Receive(const Packet *p) {
  if ((p->protocol & 0xffffff) != (out.protocol & 0xffffff) || p->guest != !out.guest || !p->nonce ||
      (out.echo && out.echo != p->nonce) || (p->echo && p->echo != out.nonce)) return;
  if (!out.echo) {
    out.echo = p->nonce;
    if (p->protocol != out.protocol) Fail("protocol version mismatch");
    Identity(p);
    Send();
  }
  if (!p->echo) return;
  if (!out.ready && !p->stop && !Measure(p)) return;
  if (!out.ready && !p->stop) {
    // The first host response has no payload until it sees our echo.
    if (!net_guest || p->offset != UINT32_MAX) SyncSave(p);
    else Send();
  }
  if (out.ready && p->ready) {
    if (p->active_width != out.active_width || p->active_height != out.active_height ||
        memcmp(p->save, out.save, 32)) Fail("sealed view or save mismatch");
    connected = true;
    if (p->end > received) {
      if (p->end > frame + Window) Fail("input window overflow");
      for (; received < p->end; received++) remote[received % Window] = p->inputs[received % Window];
    }
    ReceiveChecks(p->checks);
  }
  if (p->stop && !net_guest) { left = true; return; }
  if (p->stop == Quit) QuitSession("peer closed normally");
  if (p->stop && p->mismatch) {
    fprintf(stderr, "netplay: peer detected state hash mismatch at checkpoint %u\n", p->mismatch);
    Fail("peer stopped");
  }
  if (p->stop) Fail("peer stopped");
}

enum { BootSeconds = 120 };

static void Wait(bool (*present)(unsigned), uint32_t required) {
  bool boot = present != NULL;
  uint32_t start = SDL_GetTicks(), last = start;
  uint32_t input_wait = 0, hash_wait = 0, drawn = start;
  Send();
  for (;;) {
    if (!transport->poll(ctx)) Fail("transport lost");
    for (int i = 0; i < Window; i++) {
      Packet p;
      int n = transport->receive(ctx, (uint8_t *)&p, sizeof p);
      if (n < 0) Fail("transport receive failed");
      if (!n) break;
      if (n == sizeof p) Receive(&p);
      if (left) return;
    }
    uint32_t now = SDL_GetTicks();
    if (boot ? connected : required ? matched >= required : received > frame) {
      if (!boot && !required && now - start >= 16) {
        stalls++;
        waited += now - start;
        fprintf(stderr, "netplay: wait frame=%u ms=%u input_polls=%u hash_polls=%u\n",
                frame, now - start, input_wait, hash_wait);
      }
      return;
    }
    if (now - start >= (boot ? BootSeconds * 1000 : 10000)) Fail("peer timeout");
    // Repeat the hello even before a host is listening. The guest's UDP
    // socket treats the resulting port-unreachable response as transient.
    if (now - last >= (boot ? 50 : 8)) { Send(); last = now; }
    input_wait += received <= frame;
    if (required && !hash_wait++) {
      hash_stalls++;
      fprintf(stderr, "netplay: waiting for checkpoint %u at frame %u\n", matched + Period, frame);
    }
    if (boot) {
      if (now - drawn >= 16) {
        drawn = now;
        if (!present(BootSeconds - (now - start) / 1000)) QuitSession("cancelled");
      }
    } else {
      SDL_PumpEvents();
      if (SDL_HasEvent(SDL_QUIT)) QuitSession("closed");
    }
    SDL_Delay(1);
  }
}

void Net_Start(ScreenShape *s, const void *rom, size_t size, bool (*present)(unsigned)) {
  // Present before negotiating dimensions: Wayland delivers the fullscreen
  // configure only after mapping. Each present also polls the mapped controls.
  show = present;
  for (int i = 0; net_guest && i < 4; i++) {
    if (!present(BootSeconds)) QuitSession("cancelled");
    SDL_Delay(15);
  }
  if (g_sram_size <= 0) Fail("expected battery-backed SRAM");
  out.guest = net_guest;
  out.size = g_sram_size;
  out.width = s->picture_width;
  out.height = s->picture_height;
  if (net_guest) {
    RtlSaveState(&snapshot);
    ByteArray_AppendData(&snapshot, (uint8 *)&snes_frame_counter, 4);
    out.size = snapshot.size;
  }
  if (solo) {
    SealArea(&out);
    stream = fopen(getenv("SMW_NET_REPLAY"), "r");
    if (!stream) Fail("cannot open solo input stream");
  } else {
    if (getenv("SMW_NET_RECORD")) {
      stream = fopen(getenv("SMW_NET_RECORD"), "w");
      if (!stream) Fail("cannot open input log");
      setvbuf(stream, NULL, _IOLBF, 0);
    }
    BuildIdentity();
    Hash(rom, size, out.rom);
    if (RAND_bytes((uint8_t *)&out.nonce, sizeof out.nonce) != 1 || !out.nonce) Fail("nonce failed");
    transport = tailcat ? netplay_tailcat(&ctx) : netplay_udp(&ctx);
    const char *endpoint = net_guest ? address : (host_port ? host_port : "27886");
    if (!transport || !transport->open(ctx) || !transport->connect(ctx, !net_guest, endpoint))
      Fail("cannot start transport");
    if (!net_guest) { SealArea(&out); return; }
    Wait(present, 0);
    Coop_DropIn(true);
  }
  fprintf(stderr, "netplay: %s delay=%u view=%ux%u active=%ux%u save=%u\n",
          solo ? "solo" : net_guest ? "P2" : "P1", out.delay, out.width, out.height,
          out.active_width, out.active_height, out.size);
}

bool Net_CanCatchUp(void) {
  return solo || received - frame >= 2;
}

static void Listen(void) {
  if (left || misc_game_mode != 0x14 || player_current_state || flag_pause || SmwQolMenu_Open()) return;
  Packet p;
  if (transport->receive(ctx, (uint8 *)&p, sizeof p) != sizeof p || p.protocol != out.protocol || !p.guest || p.echo) return;
  unsigned start = SDL_GetTicks();
  RtlSaveState(&snapshot);
  ByteArray_AppendData(&snapshot, (uint8 *)&snes_frame_counter, 4);
  out.size = snapshot.size;
  out.offset = UINT32_MAX;
  Hash(snapshot.data, out.size, out.save);
  note = "LUIGI JOINED";
  note_until = start + 1100;
  Receive(&p);
  Wait(show, 0);
  Coop_DropIn(true);
  fprintf(stderr, "netplay: joined bytes=%u pause=%u game=%d\n", out.size, SDL_GetTicks()-start, snes_frame_counter);
}

uint32_t Net_Input(uint32_t input, uint8_t apu) {
  uint32_t pads, port;
  if (!solo && !net_guest && !connected) {
    Listen();
    if (!connected) {
      net_apu = apu;
      return SmwQolMenu_FilterFrame(input) ? 0 : input;
    }
  }
  if (solo) {
    if (fscanf(stream, "%x %x", &pads, &port) != 2) Fail("end of solo input stream");
  } else {
    // Both hashes carry the wait counts. At N+D the last pre-N packet
    // runs out of inputs, so a lost report cannot let one seat switch late.
    uint32_t n = frame / Period * Period;
    if (matched < n && frame == n + delay.current) Wait(NULL, n);
    input &= 4095;
    if (SmwQolMenu_FilterFrame(input)) input = 0;
    if (frame >= UINT32_MAX - Window) Fail("frame limit");
    static uint32_t carry;
    input |= carry;
    carry = 0;
    if (change_at && frame == change_at) {
      fprintf(stderr, "netplay: delay %u -> %u at frame %u\n", delay.current, target, frame);
      if (target > delay.current) {
        // Repeat the last pad and audio acknowledgement in the new slot.
        out.inputs[out.end % Window] = out.inputs[(out.end - 1) % Window];
        out.end++;
      } else {
        // Never rewrite a published input. Preserve short taps for next tick.
        carry = input;
      }
      delay.current = target;
      change_at = 0;
    }
    if (out.end == frame + delay.current)
      out.inputs[out.end++ % Window] = input | (net_guest ? 0 : apu << 12);
    Wait(NULL, 0);
    if (left) {
      connected = false;
      Coop_DropIn(false);
      note = "LUIGI LEFT";
      note_until = SDL_GetTicks() + 1100;
      fprintf(stderr,"netplay: left game=%d\n", snes_frame_counter);
      net_apu = apu;
      return input;
    }
    uint32_t local = out.inputs[frame % Window], other = remote[frame % Window];
    uint32_t p1 = net_guest ? other : local, p2 = net_guest ? local : other;
    pads = (p1 & 4095) | (p2 & 4095) << 12;
    port = p1 >> 12;
    if (stream) fprintf(stream, "%06x %02x\n", pads, port);
  }
  net_apu = port;
  return (pads & 0xffffff) | 0xc0000000u;
}

void Net_AfterFrame(void) {
  if (!solo && !connected) return;
  ++frame;
#ifdef NETPLAY_DIAGNOSTICS
  const char *fault = getenv("SMW_NET_FLIP");
  if (net_guest && fault && frame == strtoul(fault, NULL, 10)) {
    g_ram[0xf34] ^= 1;  // player_mario_score_lo: persists during idle level play
    fprintf(stderr, "netplay: guest score bit flip frame=%u score_lo=%u\n", frame, g_ram[0xf34]);
  }
#endif
  if (frame % Period) return;
#ifdef NETPLAY_DIAGNOSTICS
  fprintf(stderr, "netplay: score frame=%u score_lo=%u\n", frame, g_ram[0xf34]);
#endif
  Begin();
  Add(g_ram, sizeof g_ram);
  Add(g_sram, g_sram_size);
  Coop_Digest(Add);
  Check *check = &out.checks[frame / Period % 2];
  Finish(check->digest);
  check->at = frame;
  check->waits = stalls - last_stalls;
  last_stalls = stalls;
  fprintf(stderr, "netplay: check %u ", frame);
  for (int i = 0; i < 32; i++) fprintf(stderr, "%02x", check->digest[i]);
  fprintf(stderr, " stalls=%u wait_ms=%u hash_stalls=%u matched=%u\n", stalls, waited, hash_stalls, matched);
  if (transport) Send();
  Compare();
}
#endif
