#include <atomic>
#include <cassert>
#include <cstdint>
#include <thread>
#include <vector>

#include "lfds/mpsc_queue.hpp"

int main() {
  constexpr int producers = 4;
  constexpr int per_producer = 1000;
  constexpr int total = producers * per_producer;

  lfds::MpscQueue<int> q(2048, true);
  std::atomic<int> consumed{0};
  std::vector<std::atomic<int>> seen(total);
  for (auto& s : seen) {
    s.store(0, std::memory_order_relaxed);
  }

  std::vector<std::thread> threads;
  threads.reserve(producers + 1);

  for (int p = 0; p < producers; ++p) {
    threads.emplace_back([&, p] {
      for (int i = 0; i < per_producer; ++i) {
        int value = p * per_producer + i;
        while (!q.enqueue(value)) {
        }
      }
    });
  }

  threads.emplace_back([&] {
    int value = 0;
    while (consumed.load(std::memory_order_acquire) < total) {
      if (q.try_dequeue(value)) {
        seen[value].fetch_add(1, std::memory_order_acq_rel);
        consumed.fetch_add(1, std::memory_order_acq_rel);
      }
    }
  });

  for (auto& t : threads) {
    t.join();
  }

  for (int i = 0; i < total; ++i) {
    assert(seen[i].load(std::memory_order_relaxed) == 1);
  }

  return 0;
}
