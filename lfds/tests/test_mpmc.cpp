#include <cassert>

#include "lfds/mpmc_queue.hpp"

int main() {
  lfds::MpmcBoundedQueue<int> q(8);
  int out = 0;
  assert(!q.try_dequeue(out));

  for (int i = 0; i < 8; ++i) {
    assert(q.try_enqueue(i));
  }
  assert(!q.try_enqueue(9));

  for (int i = 0; i < 8; ++i) {
    assert(q.try_dequeue(out));
  }
  assert(!q.try_dequeue(out));

  return 0;
}
