// Rewind buffer: see rewind.h.
#include "rewind.h"

#include <stdlib.h>
#include <string.h>

enum { kMinZeroRun = 8 };  // shorter zero runs stay inside a literal run

static uint8_t *PutLeb(uint8_t *p, size_t v) {
  while (v >= 0x80) {
    *p++ = (uint8_t)(v | 0x80);
    v >>= 7;
  }
  *p++ = (uint8_t)v;
  return p;
}

static const uint8_t *GetLeb(const uint8_t *p, const uint8_t *end, size_t *v) {
  size_t r = 0;
  for (int shift = 0; p < end && shift < 64; shift += 7) {
    uint8_t b = *p++;
    r |= (size_t)(b & 0x7f) << shift;
    if (!(b & 0x80)) {
      *v = r;
      return p;
    }
  }
  return NULL;
}

// Bytes from i on where a and b agree (fast over 8-byte words).
static size_t SameRun(const uint8_t *a, const uint8_t *b, size_t i, size_t n) {
  size_t j = i;
  while (j + 8 <= n) {
    uint64_t x, y;
    memcpy(&x, a + j, 8);
    memcpy(&y, b + j, 8);
    if (x != y)
      break;
    j += 8;
  }
  while (j < n && a[j] == b[j])
    j++;
  return j - i;
}

size_t Rewind_EncodeXor(const uint8_t *a, const uint8_t *b, size_t n, uint8_t *dst) {
  uint8_t *p = dst;
  size_t i = 0;
  while (i < n) {
    size_t zeros = SameRun(a, b, i, n);
    i += zeros;
    if (i >= n)
      break;
    // A literal run ends at the next run of kMinZeroRun equal bytes, or the end.
    size_t lit_start = i;
    while (i < n) {
      if (a[i] == b[i]) {
        size_t s = SameRun(a, b, i, n);
        if (s >= kMinZeroRun || i + s >= n)
          break;
        i += s;
      } else {
        i++;
      }
    }
    p = PutLeb(p, zeros);
    p = PutLeb(p, i - lit_start);
    for (size_t k = lit_start; k < i; k++)
      *p++ = a[k] ^ b[k];
  }
  return (size_t)(p - dst);
}

bool Rewind_ApplyXor(uint8_t *dst, size_t n, const uint8_t *d, size_t size) {
  const uint8_t *end = d + size;
  size_t i = 0;
  while (d < end) {
    size_t zeros, lits;
    if (!(d = GetLeb(d, end, &zeros)) || !(d = GetLeb(d, end, &lits)))
      return false;
    if (zeros > n - i || lits > n - i - zeros || lits > (size_t)(end - d))
      return false;
    i += zeros;
    for (size_t k = 0; k < lits; k++)
      dst[i++] ^= *d++;
  }
  return true;
}

void Rewind_Init(Rewind *r, int cap, size_t max_bytes) {
  memset(r, 0, sizeof(*r));
  r->cap = cap;
  r->max_bytes = max_bytes;
  r->ring = calloc((size_t)cap, sizeof(RewindDelta));
}

void Rewind_Clear(Rewind *r) {
  for (int i = 0; i < r->count; i++) {
    RewindDelta *d = &r->ring[(r->head + i) % r->cap];
    free(d->data);
    d->data = NULL;
  }
  r->head = r->count = 0;
  r->bytes = 0;
  free(r->full);
  free(r->scratch);
  r->full = r->scratch = NULL;
  r->state_size = 0;
}

void Rewind_Free(Rewind *r) {
  Rewind_Clear(r);
  free(r->ring);
  r->ring = NULL;
}

static void DropOldest(Rewind *r) {
  RewindDelta *d = &r->ring[r->head];
  r->bytes -= d->size;
  free(d->data);
  d->data = NULL;
  r->head = (r->head + 1) % r->cap;
  r->count--;
}

bool Rewind_Push(Rewind *r, const uint8_t *state, size_t size) {
  if (!r->ring || r->cap <= 0)
    return false;
  if (size != r->state_size) {
    Rewind_Clear(r);
    r->full = malloc(size);
    r->scratch = malloc(2 * size + 16);
    if (!r->full || !r->scratch) {
      Rewind_Clear(r);
      return false;
    }
    memcpy(r->full, state, size);
    r->state_size = size;
    return true;
  }
  size_t n = Rewind_EncodeXor(state, r->full, size, r->scratch);
  uint8_t *data = malloc(n ? n : 1);
  if (!data) {
    Rewind_Clear(r);
    return false;
  }
  memcpy(data, r->scratch, n);
  if (r->count == r->cap)
    DropOldest(r);
  while (r->count > 0 && r->bytes + n > r->max_bytes)
    DropOldest(r);
  r->ring[(r->head + r->count) % r->cap] = (RewindDelta){ data, n };
  r->count++;
  r->bytes += n;
  memcpy(r->full, state, size);
  return true;
}

const uint8_t *Rewind_Back(Rewind *r) {
  if (r->count == 0)
    return NULL;
  RewindDelta *d = &r->ring[(r->head + r->count - 1) % r->cap];
  bool ok = Rewind_ApplyXor(r->full, r->state_size, d->data, d->size);
  r->bytes -= d->size;
  free(d->data);
  d->data = NULL;
  r->count--;
  if (!ok) {
    Rewind_Clear(r);
    return NULL;
  }
  return r->full;
}

int Rewind_Steps(const Rewind *r) {
  return r->count;
}
