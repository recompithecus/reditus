#ifndef SMW_COMPANION_PORT_H_
#define SMW_COMPANION_PORT_H_

// The companion port: an in-process server on a local Unix socket for a second-screen
// companion (docs/companion-port.md). A server thread owns the socket and the clients;
// every request waits for the game's main thread, which answers it between two frames,
// so all bytes of one answer come from one finished frame and writes land between
// frames. Linux only (elsewhere Start returns false).

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// The game side, called on the main thread from CompanionPort_Between.
typedef struct CompanionGame {
  // Copies len bytes at a game address; false when the range is not readable.
  bool (*read)(uint32_t addr, uint8_t *dst, uint32_t len);
  // The "state" answer's fields as JSON members ("\"mode\":14,..."), into buf.
  void (*state)(char *buf, size_t cap);
  // Before the first write of a session: false refuses (why says so). The game side backs
  // up the saves here.
  bool (*unlock_writes)(char *why, size_t cap);
  // Writes len bytes; false when the range is not writable.
  bool (*write)(uint32_t addr, const uint8_t *src, uint32_t len);
  // Settings (the game's settings service): the schema as a JSON array, the values as a
  // JSON object (key NULL: all; 0 when the key is unknown), and a change by key and text
  // (false with why). A change is a separate permission from memory writes.
  size_t (*settings_list)(char *out, size_t cap);
  size_t (*settings_get)(const char *key, char *out, size_t cap);
  bool (*settings_set)(const char *key, const char *value, const char **why);
  // The hello's "game" object, as JSON.
  const char *game_json;
  bool writes_allowed;    // CompanionWrites: without it unlock_writes is refused
  bool settings_allowed;  // CompanionSettings: without it settings.set is refused
} CompanionGame;

// Starts the server on path. False when it cannot (the reason goes to stderr).
bool CompanionPort_Start(const CompanionGame *game, const char *path);
// Main thread, between two frames: answers the waiting requests (reads, state, the write
// unlock) and applies the waiting writes. frame: the number of the frame just finished.
void CompanionPort_Between(uint32_t frame);
// True when requests wait (the caller then runs Between inside its RAM recorder, so the
// writes go into the replay log).
bool CompanionPort_Pending(void);
// Sends {"type":"event","topic":TOPIC,"data":JSON} to every client subscribed to topic
// (any thread). The collectibles tracker publishes "collectibles", the settings service
// "settings".
void CompanionPort_Publish(const char *topic, const char *json);
void CompanionPort_Stop(void);

#endif  // SMW_COMPANION_PORT_H_
