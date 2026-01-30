#include <atomic>
#include <cassert>

#include "lfds/hazard_ptr.hpp"

struct Node {
  int value = 0;
};

int main() {
  lfds::hp::ThreadContext ctx;
  std::atomic<Node*> ptr{nullptr};
  std::atomic<int> reclaimed{0};

  Node* n = new Node{42};
  ptr.store(n, std::memory_order_release);

  {
    lfds::hp::Guard guard(ctx);
    Node* p = guard.protect(ptr);
    assert(p == n);

    lfds::hp::retire(ctx, n, [&](Node* node) {
      reclaimed.fetch_add(1, std::memory_order_relaxed);
      delete node;
    });

    lfds::hp::scan(ctx);
    assert(reclaimed.load(std::memory_order_relaxed) == 0);
  }

  lfds::hp::scan(ctx);
  assert(reclaimed.load(std::memory_order_relaxed) == 1);

  return 0;
}
