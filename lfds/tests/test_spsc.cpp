#include <cassert>
#include <cstdint>

#include "lfds/spsc_ring.hpp"

int main() {
  lfds::SpscRing<int> q(8);
  assert(q.capacity() == 8);

  int out = 0;
  assert(!q.try_pop(out));

  for (int i = 0; i < 8; ++i) {
    assert(q.try_push(i));
  }
  assert(!q.try_push(9));

  for (int i = 0; i < 8; ++i) {
    assert(q.try_pop(out));
    assert(out == i);
  }
  assert(!q.try_pop(out));

  return 0;
}
