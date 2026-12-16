#include <assert.h>
#include <stdio.h>
#include "src/recovery.h"

int main(void) {
  assert(FollowAxis(100, 212, 112, 6, 6, 24, 240, 500) == 100);
  assert(FollowAxis(100, 255, 112, 6, 6, 24, 240, 500) == 106);
  assert(FollowAxis(100, 134, 112, 6, 6, 24, 240, 500) == 94);
  assert(FollowAxis(100, 380, 112, 6, 6, 24, 240, 500) == 140);
  assert(FollowAxis(100, 0, 112, 6, 6, 24, 240, 500) == 0);
  assert(FollowAxis(500, 748, 112, 6, 6, 24, 240, 500) == 500);
  assert(Flight(0, 10, 250) == 10);
  assert(Flight(30, 10, 250) == 130);
  assert(Flight(60, 10, 250) == 250);
  int last = 10;
  for (int i = 1; i <= 60; i++) {
    int x = Flight(i, 10, 250);
    assert(x >= last && x - last <= 6);
    assert(Flight(i, 250, 10) + x == 260);
    last = x;
  }
  for (int h = 224; h <= 432; h++) {
    for (int y = -128; y < h + 128; y++) {
      int cy = MarkerCenter(y, 44, h);
      assert(cy - 16 >= 44 && cy + 16 < h);
    }
  }
  assert(ShowPartner(1, 0, 2) && !ShowPartner(1, 0, 1));
  assert(ShowPartner(1, 1, 1) && !ShowPartner(1, 1, 2));
  assert(ShowPartner(0, 0, 1) && ShowPartner(0, 0, 2));
  puts("recovery: ok");
}
