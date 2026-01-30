#include <atomic>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <thread>
#include <vector>

#include "lfds/stack.hpp"

int main() {
  constexpr std::size_t pool_size = 8192;
  constexpr std::uint64_t iters = 200'000;
  constexpr int threads = 4;

  lfds::TreiberStack<std::uint64_t> stack(pool_size, true);
  std::atomic<bool> start{false};

  auto t0 = std::chrono::steady_clock::now();

  std::vector<std::thread> workers;
  workers.reserve(threads * 2);

  for (int i = 0; i < threads; ++i) {
    workers.emplace_back([&] {
      while (!start.load(std::memory_order_acquire)) {
      }
      for (std::uint64_t j = 0; j < iters; ++j) {
        stack.push(j);
      }
    });
  }

  std::atomic<std::uint64_t> popped{0};
  for (int i = 0; i < threads; ++i) {
    workers.emplace_back([&] {
      std::uint64_t out = 0;
      while (!start.load(std::memory_order_acquire)) {
      }
      while (popped.load(std::memory_order_acquire) < iters * threads) {
        if (stack.try_pop(out)) {
          popped.fetch_add(1, std::memory_order_acq_rel);
        }
      }
    });
  }

  start.store(true, std::memory_order_release);
  for (auto& t : workers) {
    t.join();
  }

  auto t1 = std::chrono::steady_clock::now();
  auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();
  double ops = static_cast<double>(iters * threads) / (static_cast<double>(ns) / 1e9);

  std::cout << "Stack ops/sec: " << ops << "\n";
  return 0;
}
