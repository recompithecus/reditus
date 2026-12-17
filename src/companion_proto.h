#ifndef SMW_COMPANION_PROTO_H_
#define SMW_COMPANION_PROTO_H_

// The companion port's wire format (docs/companion-port.md), pure: no sockets, no game.
// Each message is a 4-byte little-endian length, then that many bytes of one JSON object.
// The parser reads only what the protocol uses (type, id, ranges, writes) and rejects
// anything else it cannot read.

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum {
  kCompanionProto = 0,
  kCompanionMaxMessage = 65536,
  kCompanionMaxRanges = 64,
  kCompanionMaxRead = 0x20000,   // bytes per read, all ranges together
  kCompanionMaxWrite = 256,      // bytes per write request, all writes together
};

typedef enum CompanionType {
  kCompanionType_Bad = 0,
  kCompanionType_Read,          // {"type":"read","id":N,"ranges":[[addr,len],...]}
  kCompanionType_State,         // {"type":"state","id":N}
  kCompanionType_UnlockWrites,  // {"type":"unlock_writes","id":N}
  kCompanionType_Write,         // {"type":"write","id":N,"writes":[[addr,"base64"],...]}
  kCompanionType_Subscribe,     // {"type":"subscribe","id":N,"topic":"collectibles"|"settings"}
  kCompanionType_SettingsList,  // {"type":"settings.list","id":N}
  kCompanionType_SettingsGet,   // {"type":"settings.get","id":N[,"key":"Enhancements.Crt"]}
  kCompanionType_SettingsSet,   // {"type":"settings.set","id":N,"key":"Enhancements.Crt","value":"Scanlines"}
} CompanionType;

typedef struct CompanionRange {
  uint32_t addr, len;
  uint8_t *data;  // write: the bytes to write (len of them)
} CompanionRange;

typedef struct CompanionRequest {
  CompanionType type;
  uint64_t id;
  int count;
  CompanionRange range[kCompanionMaxRanges];
  uint8_t write_bytes[kCompanionMaxWrite];  // the data of the writes
  char topic[32];     // subscribe: the topic
  char key[64];       // settings: the key ("" when not given)
  char value[64];     // settings.set: the value as text (a string, a number, true or false)
  const char *error;  // when type is Bad: why
} CompanionRequest;

// Parses one message (json, n bytes, not NUL-terminated).
void CompanionProto_Parse(const char *json, size_t n, CompanionRequest *out);

// Base64 (RFC 4648, with padding). Encode returns the length written (dst holds at least
// 4 * ((n + 2) / 3) + 1 bytes, NUL-terminated). Decode returns the byte count, or -1.
size_t CompanionProto_Base64Encode(const uint8_t *src, size_t n, char *dst);
int CompanionProto_Base64Decode(const char *src, size_t n, uint8_t *dst, size_t cap);

#endif  // SMW_COMPANION_PROTO_H_
