#ifndef SMW_SMW_SETTINGS_H_
#define SMW_SMW_SETTINGS_H_

// The settings service: the one path through which every live setting changes (the
// registry is settings_registry.h). Its clients: the ini at start (source "ini"), the
// options menu ("menu") and the companion port ("port"). A change is validated, applied
// at once where that is safe (or kept pending until the next level or start), written to
// the config file it came from (the same keys, ini_rewrite.c keeps the rest), and sent as
// one event to every listener: key, old and new value, source, and when it takes effect.

#include <stdbool.h>
#include <stddef.h>
#include "settings_registry.h"

typedef enum SettingSource { kSettingSource_Ini, kSettingSource_Menu, kSettingSource_Port } SettingSource;

typedef struct SettingEvent {
  const SettingDef *def;
  int old_value, new_value;
  SettingSource source;
  SettingApply applies;  // when the new value takes effect
} SettingEvent;

typedef void SettingListener(const SettingEvent *e, void *ctx);

int Settings_Get(SettingId id);
// Sets a value (validated against the registry) and applies it, with its event, at once.
// The menu's changes are written when it closes (Settings_Flush); the port's 1 s after the
// last of a burst (Settings_Tick), at the menu's close or at exit, each key once with its
// last value; the ini's never (they came from it). False
// for a value out of range; true and no event when the value does not change.
bool Settings_Set(SettingId id, int value, SettingSource source);
// The same by key name and text ("Enhancements.Crt", "Scanlines"). why: the reason when false.
bool Settings_SetText(const char *key, const char *text, SettingSource source, const char **why);
// At start, from the config file: true when the service owns [section] key (it then holds
// the value, with no event and no write).
bool Settings_SetIni(const char *section, const char *key, char *value);
// When a change to this setting takes effect now (a collectibles change waits for the next
// start when the collectibles were all off at start).
SettingApply Settings_Applies(SettingId id);
// A change made in this session that waits for the next level or start.
bool Settings_Pending(SettingId id);
void Settings_Subscribe(SettingListener *listener, void *ctx);
// Writes the changed keys to the config file. False when it could not.
bool Settings_Flush(void);
// Once per frame: writes the port's changes when none came for 1 s.
void Settings_Tick(void);
const char *Settings_SourceName(SettingSource s);
const char *Settings_AppliesName(SettingApply a);
// JSON for clients: the schema (an array of settings) and the current values (an object;
// key NULL: all). Return the length written, 0 when cap is too small.
size_t Settings_SchemaJson(char *out, size_t cap);
size_t Settings_ValuesJson(const char *key, char *out, size_t cap);
size_t Settings_EventJson(const SettingEvent *e, char *out, size_t cap);

#endif  // SMW_SMW_SETTINGS_H_
