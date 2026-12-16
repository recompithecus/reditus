// Unit tests for src/companion_proto.c. Build and run: make tests/companion_test && ./tests/companion_test
#include <stdio.h>
#include <string.h>

#include "src/companion_proto.h"

static int g_fail;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); g_fail++; } } while (0)

static CompanionRequest r;

static void Parse(const char *s) {
  CompanionProto_Parse(s, strlen(s), &r);
}

int main(void) {
  Parse("{\"type\":\"read\",\"id\":7,\"ranges\":[[8257536,2],[8261887,16]]}");
  CHECK(r.type == kCompanionType_Read && r.id == 7 && r.count == 2);
  CHECK(r.range[0].addr == 0x7e0000 && r.range[0].len == 2 && r.range[1].addr == 0x7e10ff && r.range[1].len == 16);
  Parse(" { \"id\" : 3 , \"future\" : {\"a\":[1,\"x\"]}, \"type\" : \"state\" } ");
  CHECK(r.type == kCompanionType_State && r.id == 3);
  Parse("{\"type\":\"unlock_writes\",\"id\":4}");
  CHECK(r.type == kCompanionType_UnlockWrites);
  Parse("{\"type\":\"write\",\"id\":5,\"writes\":[[8257555,\"AQI=\"]]}");
  CHECK(r.type == kCompanionType_Write && r.count == 1 && r.range[0].len == 2 && r.range[0].data[0] == 1 &&
        r.range[0].data[1] == 2);
  Parse("{\"type\":\"subscribe\",\"id\":9,\"topic\":\"collectibles\"}");
  CHECK(r.type == kCompanionType_Subscribe && r.id == 9 && !strcmp(r.topic, "collectibles"));
  Parse("{\"type\":\"subscribe\",\"id\":9,\"topic\":\"weather\"}");
  CHECK(r.type == kCompanionType_Bad);
  // Errors.
  Parse("{\"type\":\"read\",\"id\":1}");
  CHECK(r.type == kCompanionType_Bad && !strcmp(r.error, "bad_range"));
  Parse("{\"type\":\"read\",\"id\":1,\"ranges\":[[1,0]]}");
  CHECK(r.type == kCompanionType_Bad && !strcmp(r.error, "bad_range"));
  Parse("{\"type\":\"read\",\"id\":1,\"ranges\":[[1,200000]]}");
  CHECK(r.type == kCompanionType_Bad);
  Parse("{\"type\":\"fly\",\"id\":1}");
  CHECK(r.type == kCompanionType_Bad && !strcmp(r.error, "unknown_type"));
  Parse("{\"type\":\"state\"}");
  CHECK(r.type == kCompanionType_Bad && !strcmp(r.error, "bad_json"));
  Parse("{\"type\":\"state\",\"id\":-1}");
  CHECK(r.type == kCompanionType_Bad);
  Parse("{\"type\":\"state\",\"id\":1} trailing");
  CHECK(r.type == kCompanionType_Bad);
  Parse("{\"type\":\"write\",\"id\":5,\"writes\":[[1,\"A\"]]}");
  CHECK(r.type == kCompanionType_Bad);
  // Base64 round trip.
  const uint8_t src[5] = { 0, 1, 254, 255, 128 };
  char enc[16];
  uint8_t dec[8];
  CHECK(CompanionProto_Base64Encode(src, 5, enc) == 8 && !strcmp(enc, "AAH+/4A="));
  CHECK(CompanionProto_Base64Decode(enc, 8, dec, sizeof(dec)) == 5 && !memcmp(dec, src, 5));
  CHECK(CompanionProto_Base64Decode("AA=A", 4, dec, sizeof(dec)) == -1);
  CHECK(CompanionProto_Base64Decode(enc, 8, dec, 4) == -1);
  printf("%s\n", g_fail ? "companion_test: FAILED" : "companion_test: ok");
  return g_fail != 0;
}
