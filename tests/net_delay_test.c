#include "src/net_delay.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
  unsigned samples[kProbeCount];
  for (int i = 0; i < kProbeCount; i++) samples[i] = 83;
  samples[0] = 500;
  assert(NetDelay_P95(samples) == 83);
  assert(NetDelay_Min(2, 0) == 2);
  assert(NetDelay_Min(2, 3) == 3);
  assert(NetDelay_Min(83, 3) == 4);
  assert(NetDelay_Min(120, 0) == 5);
  assert(NetDelay_Min(600, 0) == 12);
  assert(NetDelay_Min(600, 20) == 20);
  NetDelay d = {.minimum = 4, .current = 4};
  assert(NetDelay_Target(&d, 2, 1) == 4);
  assert(NetDelay_Target(&d, 0, 3) == 5);
  d.current = 5;
  assert(NetDelay_Target(&d, 0, 0) == 5);
  assert(NetDelay_Target(&d, 1, 0) == 5);
  for (int i = 0; i < 2; i++) assert(NetDelay_Target(&d, 0, 0) == 5);
  assert(NetDelay_Target(&d, 0, 0) == 4);
  d.current = 4;
  for (int i = 0; i < 4; i++) assert(NetDelay_Target(&d, 0, 0) == 4);
  d.current = 12;
  assert(NetDelay_Target(&d, 3, 0) == 12);
  puts("delay: ok");
}
