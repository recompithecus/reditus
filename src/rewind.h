#ifndef SMW_REWIND_H_
#define SMW_REWIND_H_

// Rewind buffer: the game state of the last N recorded steps, kept as the newest full
// state plus, per step, the XOR of that step with the step before it, run-length coded
// (most of a state does not change between two frames). Stepping back XORs the newest
// delta into the full state and drops it, so a step back costs one pass over the state.
// Pure: no SDL and no game state.

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct RewindDelta {
  uint8_t *data;
  size_t size;
} RewindDelta;

typedef struct Rewind {
  size_t state_size;       // every state has this size (0 until the first push)
  uint8_t *full;           // the newest state
  RewindDelta *ring;       // deltas, oldest first from `head`
  int cap, head, count;    // ring capacity (steps), index of the oldest, deltas held
  size_t bytes, max_bytes; // delta bytes held, and the cap (the oldest go first)
  uint8_t *scratch;        // encode buffer
} Rewind;

// cap: steps kept; max_bytes: memory cap for the deltas.
void Rewind_Init(Rewind *r, int cap, size_t max_bytes);
void Rewind_Free(Rewind *r);
void Rewind_Clear(Rewind *r);
// Records a state. A state of a new size starts the buffer over. False when out of
// memory (the buffer is cleared).
bool Rewind_Push(Rewind *r, const uint8_t *state, size_t size);
// Steps back: drops the newest state and returns the one before it (in r->full), or NULL
// when there is none.
const uint8_t *Rewind_Back(Rewind *r);
// Steps held (the states before the newest).
int Rewind_Steps(const Rewind *r);

// The coding of one delta (exposed for tests): pairs of (zero run, literal run) lengths
// as LEB128, each literal run followed by its bytes. Encode returns the size written
// (dst holds at least 2 * n + 16 bytes); Decode XORs the delta into dst (n bytes) and
// returns false on a malformed delta.
size_t Rewind_EncodeXor(const uint8_t *a, const uint8_t *b, size_t n, uint8_t *dst);
bool Rewind_ApplyXor(uint8_t *dst, size_t n, const uint8_t *delta, size_t delta_size);

#endif  // SMW_REWIND_H_
