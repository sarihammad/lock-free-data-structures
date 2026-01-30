#include <atomic>
#include <cassert>
#include <thread>
#include <vector>

#include "lfds/stack.hpp"

int main() {
  lfds::TreiberStack<int> stack(1024, true);

  stack.push(1);
  stack.push(2);
  stack.push(3);

  int out = 0;
  assert(stack.try_pop(out));
  assert(out == 3);
  assert(stack.try_pop(out));
  assert(out == 2);
  assert(stack.try_pop(out));
  assert(out == 1);
  assert(!stack.try_pop(out));

  constexpr int threads = 4;
  constexpr int per_thread = 1000;
  std::vector<std::thread> workers;
  workers.reserve(threads * 2);

  for (int t = 0; t < threads; ++t) {
    workers.emplace_back([&] {
      for (int i = 0; i < per_thread; ++i) {
        stack.push(i);
      }
    });
  }

  std::atomic<int> popped{0};
  for (int t = 0; t < threads; ++t) {
    workers.emplace_back([&] {
      int value = 0;
      while (popped.load(std::memory_order_acquire) < threads * per_thread) {
        if (stack.try_pop(value)) {
          popped.fetch_add(1, std::memory_order_acq_rel);
        }
      }
    });
  }

  for (auto& t : workers) {
    t.join();
  }

  return 0;
}
