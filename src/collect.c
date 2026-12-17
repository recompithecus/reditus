#include "collect.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool Collect_Same(CollectCoin a, CollectCoin b) {
  return a.translevel == b.translevel && a.room == b.room && a.addr == b.addr;
}

bool Collect_Has(const CollectFile *f, CollectCoin c) {
  for (int i = 0; i < f->count; i++)
    if (Collect_Same(f->coins[i], c))
      return true;
  return false;
}

bool Collect_Add(CollectFile *f, CollectCoin c) {
  if (Collect_Has(f, c) || f->count >= kCollectMaxCoins)
    return false;
  f->coins[f->count++] = c;
  return true;
}

void Collect_Clear(CollectFile *f) {
  f->count = 0;
  memset(f->exits, 0, sizeof f->exits);
}

bool Collect_RecordExit(CollectFile *file, const uint8_t *events, unsigned event) {
  if (event >= sizeof file->exits * 8 || !Collect_Bit(events, event) || Collect_Bit(file->exits, event))
    return false;
  file->exits[event >> 3] |= 0x80 >> (event & 7);
  return true;
}

static const char kHeader[] = "smw-collect";

size_t Collect_Serialize(const CollectSave *s, char *buf, size_t cap) {
  size_t n = 0;
#define PUT(...) do { \
    int w = snprintf(buf + n, cap > n ? cap - n : 0, __VA_ARGS__); \
    if (w < 0 || n + (size_t)w >= cap) return 0; \
    n += (size_t)w; \
  } while (0)
  PUT("%s %d\n", kHeader, kCollectSidecarVersion);
  PUT("# Dragon coins remembered per save file: coin LEVEL ROOM ADDR (hex). The game's own save is the .srm.\n");
  for (int i = 0; i < kCollectFiles; i++) {
    PUT("file %c\n", 'A' + i);
    const CollectFile *f = &s->file[i];
    // Optional lines; older readers ignore unknown keys in v1.
    for (unsigned event = 0; event < sizeof f->exits * 8; event++)
      if (Collect_Bit(f->exits, event)) PUT("exit %02X\n", event);
    for (int j = 0; j < f->count; j++)
      PUT("coin %02X %03X %04X\n", f->coins[j].translevel, f->coins[j].room, f->coins[j].addr);
  }
#undef PUT
  return n;
}

// Reads one line into `line` (truncated to cap - 1) and returns the start of the next.
static const char *NextLine(const char *p, char *line, size_t cap) {
  size_t n = 0;
  while (*p && *p != '\n') {
    if (n + 1 < cap && *p != '\r')
      line[n++] = *p;
    p++;
  }
  line[n] = 0;
  return *p ? p + 1 : p;
}

bool Collect_Parse(const char *text, CollectSave *out) {
  memset(out, 0, sizeof(*out));
  char line[128];
  const char *p = NextLine(text, line, sizeof(line));
  int version = 0;
  if (sscanf(line, "smw-collect %d", &version) != 1 || version != kCollectSidecarVersion)
    return false;
  int file = -1;
  while (*p) {
    p = NextLine(p, line, sizeof(line));
    char letter;
    unsigned t, room, addr;
    if (sscanf(line, "file %c", &letter) == 1 && letter >= 'A' && letter < 'A' + kCollectFiles) {
      file = letter - 'A';
    } else if (file >= 0 && sscanf(line, "exit %x", &t) == 1 && t < sizeof out->file[file].exits * 8) {
      out->file[file].exits[t >> 3] |= 0x80 >> (t & 7);
    } else if (file >= 0 && sscanf(line, "coin %x %x %x", &t, &room, &addr) == 3 &&
               t < kCollectTranslevels && room < 0x200 && addr <= 0xffff) {
      CollectCoin c = { (uint8_t)t, (uint16_t)room, (uint16_t)addr };
      Collect_Add(&out->file[file], c);
    }
  }
  return true;
}

bool Collect_Bit(const uint8_t *bits, int n) {
  return bits && n >= 0 && (bits[n >> 3] & (0x80 >> (n & 7))) != 0;
}

CollectMarks Collect_Marks(const CollectLevelInfo *info, int translevel, const CollectFile *file,
                           const CollectGameFlags *flags) {
  CollectMarks m;
  memset(&m, 0, sizeof(m));
  m.coins_total = info->coin_count;
  m.total_known = info->total_known;
  for (int i = 0; file && i < file->count; i++)
    m.coins_any += file->coins[i].translevel == translevel && m.coins_any < 255;
  bool game_all5 = Collect_Bit(flags->coins5, translevel);
  for (int i = 0; i < info->coin_count; i++) {
    if (game_all5 || (file && Collect_Has(file, info->coins[i]))) {
      m.coin_mask |= (uint16_t)(1u << i);
      m.coins_have++;
    }
  }
  m.coins_done = info->coin_count == 0 || m.coins_have >= info->coin_count;
  m.normal_done = !info->has_normal_exit || Collect_Bit(flags->events, info->event);
  m.secret_done = !info->has_secret_exit || Collect_Bit(flags->events, info->event + 1);
  m.moon_done = !info->has_moon || Collect_Bit(flags->moons, translevel);
  m.hidden_1up_done = !info->has_hidden_1up || Collect_Bit(flags->hidden_1ups, translevel);
  // A level with no exit event (Yoshi's House, a switch palace's own tile) counts as
  // done once beaten.
  bool beaten = flags->tile_flags && (flags->tile_flags[translevel] & 0x80);
  bool exits_done = (info->has_normal_exit || info->has_secret_exit) ? (m.normal_done && m.secret_done) : beaten;
  m.perfect = m.coins_done && exits_done && m.moon_done && m.hidden_1up_done;
  return m;
}

int Collect_GatherLines(CollectLinesFunc *const *providers, int n, char out[][kCollectLineChars], int max) {
  int count = 0;
  for (int i = 0; i < n && count < max; i++) {
    if (!providers[i])
      continue;
    int got = providers[i](out + count, max - count);
    got = got < 0 ? 0 : got > max - count ? max - count : got;
    for (int k = 0; k < got; k++)
      out[count + k][kCollectLineChars - 1] = 0;
    count += got;
  }
  return count;
}

int Collect_WrapLines(const char in[][kCollectLineChars], int n, int width, char out[][kCollectLineChars], int max) {
  if (width < 1)
    return 0;
  if (width > kCollectLineChars - 1)
    width = kCollectLineChars - 1;
  int count = 0;
  for (int i = 0; i < n && count < max; i++) {
    const char *p = in[i];
    size_t len = strnlen(p, kCollectLineChars - 1);
    if (len == 0) {
      out[count++][0] = 0;  // a blank line stays a blank line
      continue;
    }
    while (len > 0 && count < max) {
      size_t take = len;
      if (take > (size_t)width) {
        take = (size_t)width;
        while (take > 0 && p[take] != ' ')
          take--;
        if (take == 0)
          take = (size_t)width;  // one word longer than the line: cut it
      }
      memcpy(out[count], p, take);
      out[count++][take] = 0;
      p += take, len -= take;
      while (len > 0 && *p == ' ')
        p++, len--;
    }
  }
  return count;
}
