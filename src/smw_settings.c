#include "netplay.h"
// The settings service: see smw_settings.h. The registry (settings_registry.c) says what
// each setting is; this file binds each to the variable it sets and is the only code that
// changes one during play.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdarg.h>
#include <time.h>

#include "smw_settings.h"
#include "smw_qol.h"
#include "common_rtl.h"
#include "config.h"
#include "coop.h"
#include "ini_rewrite.h"
#include "smw_collect.h"
#include "smw_rtl.h"
#include "util.h"
#include "variables.h"

bool Frontend_SetMotionInterpolation(bool on);

enum { kModeInLevel = 0x14, kMaxListeners = 4 };
// The port's changes are written this long after the last one (a client dragging a slider
// sends many), and at the menu's close and at exit.
static const double kPortWriteDelay = 1.0;
static double g_port_write_at;  // seconds on the monotonic clock; 0: nothing waits

static bool g_dirty[kSet_Count], g_pending[kSet_Count], g_collect_at_start, g_started;
// A change that applies at the next start: the session keeps the value it started with,
// the change is kept here (and written to the ini) until then.
static int g_next_start[kSet_Count];
static struct { SettingListener *fn; void *ctx; } g_listeners[kMaxListeners];
static int g_nlisteners;


static int HudBit(SettingId id) { return 1 << (id - kSet_HideLives); }

static int LiveValue(SettingId id);

int Settings_Get(SettingId id) {
  if (id >= 0 && id < kSet_Count && g_pending[id] && Settings_Applies(id) == kApplyNextLaunch)
    return g_next_start[id];
  return LiveValue(id);
}

static int LiveValue(SettingId id) {
  switch (id) {
  case kSet_SaveAfterLevel: return g_qol.save_every_exit;
  case kSet_Retry: return g_qol.retry;
  case kSet_SkipTally: return g_qol.skip_tally;
  case kSet_SkipSeenMessages: return g_qol.skip_seen_messages;
  case kSet_ExitAnywhere: return g_qol.exit_anywhere;
  case kSet_MapSpeed: return g_qol.map_speed ? g_qol.map_speed : 1;
  case kSet_Rewind: return g_qol.rewind;
  case kSet_RewindSeconds: return g_qol.rewind_seconds ? g_qol.rewind_seconds : 10;
  case kSet_Continue: return g_qol.continue_latest;
  case kSet_SkipIntro: return g_qol.skip_intro;
  case kSet_ScreenShape: return g_config.screen_shape;
  case kSet_Motion: return g_config.motion_interpolation;
  case kSet_Crt: return g_qol.crt;
  case kSet_NativeToggle: return g_qol.native_toggle;
  case kSet_Hud: return g_qol.hud;
  case kSet_MusicVolume: return g_qol.music_volume;
  case kSet_SfxVolume: return g_qol.sfx_volume;
  case kSet_Mono: return g_qol.mono;
  case kSet_PlayTime: return g_qol.play_time;
  case kSet_Achievements: return g_qol.achievements;
  case kSet_Checklist: return g_config.collect_checklist;
  case kSet_Coins: return g_config.collect_coins;
  case kSet_Banner: return g_config.collect_banner;
  case kSet_CollectHud: return g_config.collect_hud;
  case kSet_Marks: return g_config.collect_marks;
  case kSet_Tracker: return g_config.collect_tracker;
  case kSet_CompanionPort: return g_qol.companion_port;
  case kSet_CompanionWrites: return g_qol.companion_writes;
  case kSet_CompanionSettings: return g_qol.companion_settings;
  case kSet_Coop: return g_coop_enabled;
  case kSet_CatchUp: return g_coop_warp;
  case kSet_Markers: return g_coop_markers;
  default:
    return id >= kSet_HideLives && id <= kSet_HideYoshiCoins ? (g_qol.hud_hide & HudBit(id)) != 0 : 0;
  }
}

static bool InGame(void) {
  return misc_game_mode >= 0x0b && misc_game_mode <= kModeInLevel;
}

// Stores the value; with live, also what a change during play needs.
static void Store(SettingId id, int v, bool live) {
  bool b = v != 0;
  switch (id) {
  case kSet_SaveAfterLevel: g_qol.save_every_exit = b; break;
  case kSet_Retry: g_qol.retry = b; break;
  case kSet_SkipTally: g_qol.skip_tally = b; break;
  case kSet_SkipSeenMessages: g_qol.skip_seen_messages = b; break;
  case kSet_ExitAnywhere: g_qol.exit_anywhere = b; break;
  case kSet_MapSpeed: g_qol.map_speed = (uint8)v; break;
  case kSet_Rewind: g_qol.rewind = b; break;
  case kSet_RewindSeconds:
    g_qol.rewind_seconds = (uint8)v;
    if (live)
      SmwQolRewind_Restart();
    break;
  case kSet_Continue: g_qol.continue_latest = b; break;
  case kSet_SkipIntro: g_qol.skip_intro = b; break;
  case kSet_ScreenShape: g_config.screen_shape = (uint8)v; break;
  case kSet_Motion: g_config.motion_interpolation = !live || Frontend_SetMotionInterpolation(b) ? b : !b; break;
  case kSet_Crt: g_qol.crt = (uint8)v; break;
  case kSet_NativeToggle: g_qol.native_toggle = b; break;
  case kSet_Hud: g_qol.hud = (uint8)v; break;
  case kSet_MusicVolume: g_qol.music_volume = (uint8)v; break;
  case kSet_SfxVolume: g_qol.sfx_volume = (uint8)v; break;
  case kSet_Mono: g_qol.mono = b; break;
  case kSet_PlayTime: g_qol.play_time = b; break;
  case kSet_Achievements: g_qol.achievements = b; break;
  case kSet_Checklist: g_config.collect_checklist = b; break;
  case kSet_Coins: g_config.collect_coins = (uint8)v; break;
  case kSet_Banner: g_config.collect_banner = b; break;
  case kSet_CollectHud: g_config.collect_hud = b; break;
  case kSet_Marks: g_config.collect_marks = b; break;
  case kSet_Tracker: g_config.collect_tracker = b; break;
  case kSet_CompanionPort: g_qol.companion_port = b; break;
  case kSet_CompanionWrites: g_qol.companion_writes = b; break;
  case kSet_CompanionSettings: g_qol.companion_settings = b; break;
  case kSet_Coop: g_coop_enabled = b; break;
  case kSet_CatchUp: g_coop_warp = b; break;
  case kSet_Markers: g_coop_markers = b; break;
  default:
    if (id >= kSet_HideLives && id <= kSet_HideYoshiCoins)
      g_qol.hud_hide = (uint8)(b ? g_qol.hud_hide | HudBit(id) : g_qol.hud_hide & ~HudBit(id));
  }
  // Per-file features switched on in a game pick up the file being played.
  if (live && b && InGame() && (id == kSet_PlayTime || id == kSet_Achievements || id == kSet_SkipSeenMessages))
    SmwQol_OnFileChosen(misc_current_save_file, true);
}

static void Started(void);

SettingApply Settings_Applies(SettingId id) {
  const SettingDef *it = Settings_Def(id);
  Started();
  if (!strcmp(it->section, "Collectibles") && !g_collect_at_start)
    return kApplyNextLaunch;  // the collectibles load their sidecar at start
  return it->apply;
}

static void IniValue(const SettingDef *it, char *out, int cap) {
  if (it->id >= kSet_HideLives && it->id <= kSet_HideYoshiCoins) {
    static const char *const kNames[] = { "lives", "bonus", "item", "time", "coins", "score", "yoshicoins" };
    int n = 0;
    out[0] = 0;
    for (int i = 0; i < 7; i++)
      if (g_qol.hud_hide & 1 << i)
        n += snprintf(out + n, (size_t)(cap - n), "%s%s", n ? "," : "", kNames[i]);
    if (!n)
      snprintf(out, (size_t)cap, "None");
    return;
  }
  Settings_IniValue(it, Settings_Get(it->id), out, cap);
}

bool Settings_Flush(void) {
  const char *path = g_config_path ? g_config_path : "smw.ini";
  char *real = realpath(path, NULL), *text = NULL;
  const char *target = real ? real : path;
  size_t size = 0;
  uint8 *data = ReadWholeFile(target, &size);
  text = data ? (char *)data : strdup("");
  bool any = false, ok = text != NULL;
  for (int i = 0; ok && i < kSet_Count; i++) {
    if (!g_dirty[i])
      continue;
    const SettingDef *it = Settings_Def((SettingId)i);
    char value[96];
    IniValue(it, value, sizeof(value));
    char *next = Ini_Set(text, it->section, it->key, value);
    ok = next != NULL;
    if (ok)
      free(text), text = next;
    any = true;
  }
  if (any && ok) {
    char tmp[4200];
    snprintf(tmp, sizeof(tmp), "%s.tmp", target);
    FILE *f = fopen(tmp, "wb");
    ok = f && fwrite(text, 1, strlen(text), f) == strlen(text);
    if (f)
      ok &= fclose(f) == 0;
    ok = ok && rename(tmp, target) == 0;
    if (!ok)
      remove(tmp);
    fprintf(stderr, "qol: settings %s %s\n", ok ? "written to" : "could not be written to", target);
    if (!ok)
      SmwQolToast_Show("SETTINGS NOT SAVED");
  }
  if (ok)
    memset(g_dirty, 0, sizeof(g_dirty));
  g_port_write_at = 0;  // written, or failed: the next change, close or exit tries again
  free(text);
  free(real);
  return ok;
}


static double Now(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (double)ts.tv_sec + ts.tv_nsec / 1e9;
}

static void FlushAtExit(void) {
  if (g_port_write_at)
    Settings_Flush();
}

void Settings_Tick(void) {
  if (g_port_write_at && Now() >= g_port_write_at)
    Settings_Flush();
}

// The first change during play fixes what the collectibles had at start.
static void Started(void) {
  if (!g_started)
    g_started = true, g_collect_at_start = SmwCollect_Active();
}

bool Settings_Set(SettingId id, int value, SettingSource source) {
  if (net_active && source != kSettingSource_Ini && id != kSet_Crt && id != kSet_Markers &&
      !(id >= kSet_Hud && id <= kSet_Mono)) return false;
  const SettingDef *it = Settings_Def(id);
  if (!it || (it->count ? value < 0 || value >= it->count : value < it->min || value > it->max))
    return false;
  bool live = source != kSettingSource_Ini;
  if (live)
    Started();
  int old = Settings_Get(id);
  if (old == value)
    return true;
  SettingApply applies = live ? Settings_Applies(id) : kApplyNow;
  if (applies == kApplyNextLaunch) {
    g_next_start[id] = value;  // the running game keeps its value
    g_pending[id] = value != LiveValue(id);
  } else {
    Store(id, value, live);
    g_pending[id] = applies != kApplyNow;
  }
  if (!live)
    return true;
  SettingEvent e = { it, old, Settings_Get(id), source, applies };
  g_dirty[id] = true;
  for (int i = 0; i < g_nlisteners; i++)
    g_listeners[i].fn(&e, g_listeners[i].ctx);
  if (source == kSettingSource_Port) {  // one write for a burst; the event went out above
    static bool at_exit;
    if (!at_exit)
      at_exit = true, atexit(&FlushAtExit);
    g_port_write_at = Now() + kPortWriteDelay;
  }
  return true;
}

bool Settings_SetText(const char *key, const char *text, SettingSource source, const char **why) {
  const SettingDef *it = Settings_Find(key);
  int v;
  if (!it)
    return *why = "unknown_key", false;
  if (!Settings_ParseValue(it, text, &v) || !Settings_Set(it->id, v, source))
    return *why = "bad_value", false;
  return true;
}

bool Settings_SetIni(const char *section, const char *key, char *value) {
  if (!strcmp(section, "Enhancements") && !strcmp(key, "HudHide"))
    return Qol_SetKey(key, value);  // the seven groups in one list
  for (int i = 0; i < kSet_Count; i++) {
    const SettingDef *it = Settings_Def((SettingId)i);
    int v;
    if (it->id >= kSet_HideLives && it->id <= kSet_HideYoshiCoins)
      continue;
    char s[64];
    snprintf(s, sizeof(s), "%s", it->section);
    if (!strcmp(s, section) && !strcasecmp(it->key, key))
      return Settings_ParseValue(it, value, &v) && Settings_Set(it->id, v, kSettingSource_Ini);
  }
  return false;
}

bool Settings_Pending(SettingId id) {
  return id >= 0 && id < kSet_Count && g_pending[id];
}

void Settings_Subscribe(SettingListener *listener, void *ctx) {
  if (g_nlisteners < kMaxListeners)
    g_listeners[g_nlisteners].fn = listener, g_listeners[g_nlisteners++].ctx = ctx;
}

const char *Settings_SourceName(SettingSource s) {
  return s == kSettingSource_Menu ? "menu" : s == kSettingSource_Port ? "port" : "ini";
}

const char *Settings_AppliesName(SettingApply a) {
  return a == kApplyNextLevel ? "next_level" : a == kApplyNextLaunch ? "restart" : "now";
}

typedef struct Out { char *p; size_t n, cap; bool full; } Out;
static void Put(Out *o, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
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

// A value as clients see it: true/false, the choice's ini name, or the number.
static void PutValue(Out *o, const SettingDef *it, int v) {
  if (it->count == 2 && !strcmp(Settings_TypeName(it), "bool"))
    Put(o, "%s", v ? "true" : "false");
  else if (it->count)
    Put(o, "\"%s\"", it->ini_names[v]);
  else
    Put(o, "%d", v);
}

size_t Settings_SchemaJson(char *out, size_t cap) {
  Out o = { out, 0, cap, cap == 0 };
  Put(&o, "[");
  for (int i = 0; i < kSet_Count; i++) {
    const SettingDef *it = Settings_Def((SettingId)i);
    char key[64];
    Settings_KeyName(it, key, sizeof(key));
    Put(&o, "%s{\"key\":\"%s\",\"type\":\"%s\",\"page\":\"%s\",\"label\":\"%s\",\"default\":", i ? "," : "", key,
        Settings_TypeName(it), Settings_PageName(it->page), it->label);
    PutValue(&o, it, it->def);
    if (it->count && strcmp(Settings_TypeName(it), "bool")) {
      Put(&o, ",\"values\":[");
      for (int k = 0; k < it->count; k++)
        Put(&o, "%s\"%s\"", k ? "," : "", it->ini_names[k]);
      Put(&o, "]");
    } else if (!it->count) {
      Put(&o, ",\"min\":%d,\"max\":%d,\"step\":%d", it->min, it->max, it->step);
    }
    Put(&o, ",\"applies\":\"%s\"}", Settings_AppliesName(Settings_Applies(it->id)));
  }
  Put(&o, "]");
  return o.full ? 0 : o.n;
}

size_t Settings_ValuesJson(const char *key, char *out, size_t cap) {
  Out o = { out, 0, cap, cap == 0 };
  Put(&o, "{");
  int n = 0;
  for (int i = 0; i < kSet_Count; i++) {
    const SettingDef *it = Settings_Def((SettingId)i);
    char name[64];
    Settings_KeyName(it, name, sizeof(name));
    if (key && strcasecmp(key, name))
      continue;
    Put(&o, "%s\"%s\":{\"value\":", n++ ? "," : "", name);
    PutValue(&o, it, Settings_Get(it->id));
    Put(&o, ",\"pending\":%s}", g_pending[i] ? "true" : "false");
  }
  Put(&o, "}");
  return o.full || (key && !n) ? 0 : o.n;
}

size_t Settings_EventJson(const SettingEvent *e, char *out, size_t cap) {
  Out o = { out, 0, cap, cap == 0 };
  char key[64];
  Settings_KeyName(e->def, key, sizeof(key));
  Put(&o, "{\"key\":\"%s\",\"old\":", key);
  PutValue(&o, e->def, e->old_value);
  Put(&o, ",\"new\":");
  PutValue(&o, e->def, e->new_value);
  Put(&o, ",\"source\":\"%s\",\"applies\":\"%s\"}", Settings_SourceName(e->source), Settings_AppliesName(e->applies));
  return o.full ? 0 : o.n;
}
