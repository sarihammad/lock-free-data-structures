#include <atomic>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <thread>

#include "lfds/spsc_ring.hpp"

int main() {
  constexpr std::size_t capacity = 1024;
  constexpr std::uint64_t iters = 1'000'000;

  lfds::SpscRing<std::uint64_t> q(capacity);
  std::atomic<bool> start{false};

  auto t0 = std::chrono::steady_clock::now();

  std::thread producer([&] {
    while (!start.load(std::memory_order_acquire)) {
    }
    for (std::uint64_t i = 0; i < iters; ++i) {
      while (!q.try_push(i)) {
      }
    }
  });

  std::thread consumer([&] {
    std::uint64_t out = 0;
    while (!start.load(std::memory_order_acquire)) {
    }
    for (std::uint64_t i = 0; i < iters; ++i) {
      while (!q.try_pop(out)) {
      }
    }
  });

  start.store(true, std::memory_order_release);
  producer.join();
  consumer.join();

  auto t1 = std::chrono::steady_clock::now();
  auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();
  double ops = static_cast<double>(iters) / (static_cast<double>(ns) / 1e9);

  std::cout << "SPSC ops/sec: " << ops << "\n";
  return 0;
}
