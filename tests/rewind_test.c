// Unit tests for src/rewind.c. Build and run: make tests/rewind_test && ./tests/rewind_test
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "src/rewind.h"

static int g_fail;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); g_fail++; } } while (0)

enum { kSize = 70000, kSteps = 50 };

static uint32_t g_seed = 1;
static uint32_t Rand(void) {
  g_seed = g_seed * 1103515245u + 12345u;
  return g_seed >> 8;
}

static void TestCoding(void) {
  static uint8_t a[kSize], b[kSize], c[kSize], buf[2 * kSize + 16];
  for (int i = 0; i < kSize; i++)
    a[i] = b[i] = (uint8_t)Rand();
  CHECK(Rewind_EncodeXor(a, b, kSize, buf) == 0);  // equal: empty delta
  for (int i = 0; i < 300; i++)
    a[Rand() % kSize] ^= (uint8_t)(1 + Rand() % 255);
  a[0] ^= 1;
  a[kSize - 1] ^= 2;
  size_t n = Rewind_EncodeXor(a, b, kSize, buf);
  CHECK(n > 0 && n < 4000);
  memcpy(c, b, kSize);
  CHECK(Rewind_ApplyXor(c, kSize, buf, n) && memcmp(c, a, kSize) == 0);
  CHECK(Rewind_ApplyXor(c, kSize, buf, n) && memcmp(c, b, kSize) == 0);  // XOR twice: back
  // Every byte different: still decodes.
  for (int i = 0; i < kSize; i++)
    c[i] = (uint8_t)~b[i];
  n = Rewind_EncodeXor(c, b, kSize, buf);
  CHECK(n <= 2 * kSize + 16);
  memcpy(a, b, kSize);
  CHECK(Rewind_ApplyXor(a, kSize, buf, n) && memcmp(a, c, kSize) == 0);
  // Malformed: truncated, or a run past the end.
  CHECK(!Rewind_ApplyXor(a, kSize, buf, n - 1) || n < 2);
  uint8_t bad[] = { 0xff, 0xff, 0x7f, 0x01, 0x00 };  // a zero run past the end
  CHECK(!Rewind_ApplyXor(a, kSize, bad, sizeof(bad)));
}

static void TestRing(void) {
  static uint8_t states[kSteps][kSize];
  for (int i = 0; i < kSize; i++)
    states[0][i] = (uint8_t)Rand();
  for (int s = 1; s < kSteps; s++) {
    memcpy(states[s], states[s - 1], kSize);
    for (int k = 0; k < 200; k++)
      states[s][Rand() % kSize] = (uint8_t)Rand();
  }
  Rewind r;
  Rewind_Init(&r, 20, 1 << 30);
  for (int s = 0; s < kSteps; s++)
    CHECK(Rewind_Push(&r, states[s], kSize));
  CHECK(Rewind_Steps(&r) == 20);  // capped at 20 steps back
  for (int s = kSteps - 2; s >= kSteps - 21; s--) {
    const uint8_t *st = Rewind_Back(&r);
    CHECK(st && memcmp(st, states[s], kSize) == 0);
  }
  CHECK(Rewind_Back(&r) == NULL);  // no further
  // Recording again after stepping back continues from the state reached.
  CHECK(Rewind_Push(&r, states[5], kSize) && Rewind_Steps(&r) == 1);
  CHECK(memcmp(Rewind_Back(&r), states[kSteps - 21], kSize) == 0);
  // A byte cap drops the oldest deltas first.
  Rewind_Clear(&r);
  r.max_bytes = 3000;
  for (int s = 0; s < kSteps; s++)
    Rewind_Push(&r, states[s], kSize);
  CHECK(r.bytes <= 3000 && Rewind_Steps(&r) >= 1 && Rewind_Steps(&r) < 20);
  CHECK(memcmp(Rewind_Back(&r), states[kSteps - 2], kSize) == 0);
  // A new state size starts over.
  CHECK(Rewind_Push(&r, states[0], kSize / 2) && Rewind_Steps(&r) == 0);
  Rewind_Free(&r);
}

int main(void) {
  TestCoding();
  TestRing();
  printf("%s\n", g_fail ? "rewind_test: FAILED" : "rewind_test: ok");
  return g_fail != 0;
}
