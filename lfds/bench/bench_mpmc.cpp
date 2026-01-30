#include <atomic>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <thread>
#include <vector>

#include "lfds/mpmc_queue.hpp"

int main() {
  constexpr std::size_t capacity = 1024;
  constexpr std::uint64_t iters = 250'000;
  constexpr int producers = 2;
  constexpr int consumers = 2;

  lfds::MpmcBoundedQueue<std::uint64_t> q(capacity);
  std::atomic<bool> start{false};
  std::atomic<std::uint64_t> consumed{0};

  auto t0 = std::chrono::steady_clock::now();

  std::vector<std::thread> threads;
  threads.reserve(producers + consumers);

  for (int p = 0; p < producers; ++p) {
    threads.emplace_back([&] {
      while (!start.load(std::memory_order_acquire)) {
      }
      for (std::uint64_t i = 0; i < iters; ++i) {
        while (!q.try_enqueue(i)) {
        }
      }
    });
  }

  for (int c = 0; c < consumers; ++c) {
    threads.emplace_back([&] {
      std::uint64_t out = 0;
      while (!start.load(std::memory_order_acquire)) {
      }
      while (consumed.load(std::memory_order_acquire) < iters * producers) {
        if (q.try_dequeue(out)) {
          consumed.fetch_add(1, std::memory_order_acq_rel);
        }
      }
    });
  }

  start.store(true, std::memory_order_release);
  for (auto& t : threads) {
    t.join();
  }

  auto t1 = std::chrono::steady_clock::now();
  auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();
  double ops = static_cast<double>(iters * producers) / (static_cast<double>(ns) / 1e9);

  std::cout << "MPMC ops/sec: " << ops << "\n";
  return 0;
}
