// Enhancements: the [Enhancements] keys, their one-launch flags, and the sidecar text.
#include "qol.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

QolConfig g_qol = { .music_volume = 100, .sfx_volume = 100 };

static bool EqNoCase(const char *a, const char *b) {
  while (*a && *b && (*a | 32) == (*b | 32))
    a++, b++;
  return !*a && !*b;
}

bool Qol_ParseBool(const char *s, bool *out) {
  static const char *const kOn[] = { "on", "1", "true", "yes" };
  static const char *const kOff[] = { "off", "0", "false", "no" };
  for (int i = 0; i < 4; i++) {
    if (EqNoCase(s, kOn[i])) { *out = true; return true; }
    if (EqNoCase(s, kOff[i])) { *out = false; return true; }
  }
  return false;
}

static inline bool SetBool(bool *p, const char *v) { return Qol_ParseBool(v, p); }

// The keys: ini name, flag name (--flag), whether the flag's value may be left out (then
// it means On), and the setter.
typedef struct QolKey {
  const char *ini, *flag;
  bool value_optional;
  bool (*set)(const char *v);
} QolKey;

static bool SetContinue(const char *v) { return SetBool(&g_qol.continue_latest, v); }

static bool SetSaveEveryExit(const char *v) { return SetBool(&g_qol.save_every_exit, v); }

static bool SetRetry(const char *v) { return SetBool(&g_qol.retry, v); }

static bool SetSkipTally(const char *v) { return SetBool(&g_qol.skip_tally, v); }

static bool SetSkipIntro(const char *v) { return SetBool(&g_qol.skip_intro, v); }

static bool SetSkipSeenMessages(const char *v) { return SetBool(&g_qol.skip_seen_messages, v); }

static bool SetMapSpeed(const char *v) {
  bool off;
  if (Qol_ParseBool(v, &off) && !off) {  // Off = the game's speed
    g_qol.map_speed = 1;
    return true;
  }
  char *end;
  long n = strtol(v, &end, 10);
  if (end == v || *end || n < 1 || n > 4)
    return false;
  g_qol.map_speed = (uint8_t)n;
  return true;
}

static bool SetExitAnywhere(const char *v) { return SetBool(&g_qol.exit_anywhere, v); }

static bool SetRewind(const char *v) { return SetBool(&g_qol.rewind, v); }

static bool SetRewindSeconds(const char *v) {
  char *end;
  long n = strtol(v, &end, 10);
  if (end == v || *end || n < 1 || n > 60)
    return false;
  g_qol.rewind_seconds = (uint8_t)n;
  return true;
}

static bool SetHud(const char *v) {
  static const char *const kNames[] = { "Normal", "Minimal", "Hidden" };
  for (int i = 0; i < 3; i++)
    if (EqNoCase(v, kNames[i])) {
      g_qol.hud = (uint8_t)i;
      return true;
    }
  return false;
}

// A comma-separated list of lives, bonus, item, time, coins, score, yoshicoins (or None).
static bool SetHudHide(const char *v) {
  static const char *const kNames[] = { "lives", "bonus", "item", "time", "coins", "score", "yoshicoins" };
  uint8_t bits = 0;
  char word[16];
  for (const char *p = v; *p;) {
    while (*p == ' ' || *p == ',')
      p++;
    size_t n = 0;
    while (p[n] && p[n] != ',' && p[n] != ' ' && n < sizeof(word) - 1)
      word[n] = p[n], n++;
    word[n] = 0;
    p += n;
    if (!n)
      break;
    int i = 0;
    while (i < 7 && !EqNoCase(word, kNames[i]))
      i++;
    if (i < 7)
      bits |= 1 << i;
    else if (!EqNoCase(word, "none"))
      return false;
  }
  g_qol.hud_hide = bits;
  return true;
}

static bool SetPlayTime(const char *v) { return SetBool(&g_qol.play_time, v); }

static bool SetAchievements(const char *v) { return SetBool(&g_qol.achievements, v); }

static bool SetAchievementSet(const char *v) {
  if (strlen(v) >= sizeof(g_qol.achievement_set))
    return false;
  strcpy(g_qol.achievement_set, v);
  return true;
}

static bool SetCrt(const char *v) {
  static const char *const kNames[] = { "Off", "Scanlines", "Crt" };
  for (int i = 0; i < 3; i++)
    if (EqNoCase(v, kNames[i])) {
      g_qol.crt = (uint8_t)i;
      return true;
    }
  return false;
}

static bool SetNativeToggle(const char *v) { return SetBool(&g_qol.native_toggle, v); }

static bool SetPercent(uint8_t *p, const char *v) {
  char *end;
  long n = strtol(v, &end, 10);
  if (end == v || (*end && strcmp(end, "%") != 0) || n < 0 || n > 100)
    return false;
  *p = (uint8_t)n;
  return true;
}

static bool SetMusicVolume(const char *v) { return SetPercent(&g_qol.music_volume, v); }

static bool SetSfxVolume(const char *v) { return SetPercent(&g_qol.sfx_volume, v); }

static bool SetMono(const char *v) { return SetBool(&g_qol.mono, v); }

static bool SetCompanionPort(const char *v) { return SetBool(&g_qol.companion_port, v); }

static bool SetCompanionWrites(const char *v) { return SetBool(&g_qol.companion_writes, v); }
static bool SetCompanionSettings(const char *v) { return SetBool(&g_qol.companion_settings, v); }

static const QolKey kQolKeys[] = {
  { "Continue", "continue", true, SetContinue },
  { "SaveAfterLevel", "save-after-level", true, SetSaveEveryExit },
  { "Retry", "retry", true, SetRetry },
  { "SkipTally", "skip-tally", true, SetSkipTally },
  { "SkipIntro", "skip-intro", true, SetSkipIntro },
  { "SkipSeenMessages", "skip-seen-messages", true, SetSkipSeenMessages },
  { "MapSpeed", "map-speed", false, SetMapSpeed },
  { "ExitAnywhere", "exit-anywhere", true, SetExitAnywhere },
  { "Rewind", "rewind", true, SetRewind },
  { "RewindSeconds", "rewind-seconds", false, SetRewindSeconds },
  { "Hud", "hud", false, SetHud },
  { "HudHide", "hud-hide", false, SetHudHide },
  { "PlayTime", "play-time", true, SetPlayTime },
  { "Achievements", "achievements", true, SetAchievements },
  { "AchievementSet", "achievement-set", false, SetAchievementSet },
  { "Crt", "crt", false, SetCrt },
  { "NativeToggle", "native-toggle", true, SetNativeToggle },
  { "MusicVolume", "music-volume", false, SetMusicVolume },
  { "SfxVolume", "sfx-volume", false, SetSfxVolume },
  { "Mono", "mono", true, SetMono },
  { "CompanionPort", "companion-port", true, SetCompanionPort },
  { "CompanionWrites", "companion-writes", true, SetCompanionWrites },
  { "CompanionSettings", "companion-settings", true, SetCompanionSettings },
  { NULL },
};
enum { kQolKeyCount = sizeof(kQolKeys) / sizeof(kQolKeys[0]) - 1 };

bool Qol_SetKey(const char *key, const char *value) {
  for (int i = 0; i < kQolKeyCount; i++)
    if (EqNoCase(key, kQolKeys[i].ini))
      return kQolKeys[i].set(value);
  return false;
}

enum { kMaxFlags = 32 };
typedef struct QolFlag { const QolKey *key; const char *value; } QolFlag;
static QolFlag g_flags[kMaxFlags];
static int g_flag_count;

int Qol_TakeFlag(int argc, char **argv, char *msg, size_t msg_size) {
  if (argc < 1 || strncmp(argv[0], "--", 2) != 0)
    return 0;
  const QolKey *k = NULL;
  for (int i = 0; i < kQolKeyCount && !k; i++)
    if (strcmp(argv[0] + 2, kQolKeys[i].flag) == 0)
      k = &kQolKeys[i];
  if (!k)
    return 0;
  bool b;
  bool has_value = argc >= 2 && strncmp(argv[1], "--", 2) != 0 &&
                   (!k->value_optional || Qol_ParseBool(argv[1], &b));
  if (!has_value && !k->value_optional) {
    snprintf(msg, msg_size, "%s needs a value", argv[0]);
    return -1;
  }
  const char *value = has_value ? argv[1] : "On";
  QolConfig probe = g_qol;  // check the value now, apply it after the ini
  bool ok = k->set(value);
  g_qol = probe;
  if (!ok) {
    snprintf(msg, msg_size, "%s: bad value %s", argv[0], value);
    return -1;
  }
  if (g_flag_count < kMaxFlags)
    g_flags[g_flag_count++] = (QolFlag){ k, value };
  return has_value ? 2 : 1;
}

void Qol_ApplyFlags(void) {
  for (int i = 0; i < g_flag_count; i++)
    g_flags[i].key->set(g_flags[i].value);
}

QolRect Qol_ToastPlan(int cw, int ch, int chars) {
  QolRect r = { 0, 0, chars * 8 + 2 * kQolToastPad, 8 + 2 * kQolToastPad };
  if (r.w > cw) r.w = cw;
  if (r.h > ch) r.h = ch;
  r.x = (cw - r.w) / 2;
  r.y = ch - kQolToastInset - r.h;
  if (r.y < 0) r.y = 0;
  return r;
}

uint8_t Qol_HudHidden(void) {
  static const uint8_t kByMode[3] = { 0, kQolHud_Bonus | kQolHud_Score | kQolHud_YoshiCoins, kQolHud_All };
  return (g_qol.hud < 3 ? kByMode[g_qol.hud] : 0) | g_qol.hud_hide;
}

uint16_t Qol_VolumeGain(uint8_t percent) {
  return percent >= 100 ? 256 : (uint16_t)(percent * 256 / 100);
}

void Qol_MixMono(int16_t *s, int frames) {
  for (int i = 0; i < frames; i++) {
    int m = (s[2 * i] + s[2 * i + 1]) >> 1;
    s[2 * i] = s[2 * i + 1] = (int16_t)m;
  }
}

// --- sidecar ---

void Qol_ClearFile(QolFileState *f) {
  memset(f, 0, sizeof(*f));
}

typedef struct Out { char *p; size_t n, cap; bool full; } Out;

static void Put(Out *o, const char *fmt, ...) {
  if (o->full)
    return;
  va_list ap;
  va_start(ap, fmt);
  int k = vsnprintf(o->p + o->n, o->cap - o->n, fmt, ap);
  va_end(ap);
  if (k < 0 || (size_t)k >= o->cap - o->n)
    o->full = true;
  else
    o->n += (size_t)k;
}

static bool AllZero(const uint8_t *p, size_t n) {
  for (size_t i = 0; i < n; i++)
    if (p[i])
      return false;
  return true;
}

size_t Qol_Serialize(const QolSave *s, char *buf, size_t cap) {
  Out o = { buf, 0, cap, cap == 0 };
  Put(&o, "smw-qol %d\n", kQolSidecarVersion);
  Put(&o, "last-file %d\n", s->last_file);
  for (int f = 0; f < kQolFiles; f++) {
    const QolFileState *st = &s->file[f];
    Put(&o, "file %c\n", 'A' + f);
    if (!AllZero(st->seen, sizeof(st->seen))) {
      Put(&o, "seen ");
      for (size_t i = 0; i < sizeof(st->seen); i++)
        Put(&o, "%02x", st->seen[i]);
      Put(&o, "\n");
    }
    if (st->play_frames)
      Put(&o, "time %llu\n", (unsigned long long)st->play_frames);
    for (int i = 0; i < st->unlocks && i < kQolMaxUnlocks; i++)
      Put(&o, "unlock %u\n", (unsigned)st->unlock_id[i]);
  }
  return o.full ? 0 : o.n;
}

static int HexDigit(char c) {
  return c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : -1;
}

bool Qol_Parse(const char *text, QolSave *out) {
  memset(out, 0, sizeof(*out));
  out->last_file = -1;
  int version;
  if (sscanf(text, "smw-qol %d", &version) != 1 || version != kQolSidecarVersion)
    return false;
  int file = -1;
  for (const char *line = text; line && *line; line = strchr(line, '\n') ? strchr(line, '\n') + 1 : NULL) {
    char c;
    int n;
    unsigned long long v;
    if (sscanf(line, "file %c", &c) == 1 && c >= 'A' && c < 'A' + kQolFiles) {
      file = c - 'A';
    } else if (sscanf(line, "last-file %d", &n) == 1) {
      out->last_file = n >= 0 && n < kQolFiles ? n : -1;
    } else if (file >= 0 && strncmp(line, "seen ", 5) == 0) {
      QolFileState *st = &out->file[file];
      const char *p = line + 5;
      for (size_t i = 0; i < sizeof(st->seen); i++, p += 2) {
        int hi = HexDigit(p[0]), lo = hi < 0 ? -1 : HexDigit(p[1]);
        if (lo < 0)
          break;
        st->seen[i] = (uint8_t)(hi << 4 | lo);
      }
    } else if (file >= 0 && sscanf(line, "time %llu", &v) == 1) {
      out->file[file].play_frames = v;
    } else if (file >= 0 && sscanf(line, "unlock %llu", &v) == 1) {
      QolFileState *st = &out->file[file];
      if (st->unlocks < kQolMaxUnlocks)
        st->unlock_id[st->unlocks++] = (uint32_t)v;
    }
  }
  return true;
}
