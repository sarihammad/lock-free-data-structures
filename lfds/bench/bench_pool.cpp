#include <chrono>
#include <cstdint>
#include <iostream>

#include "lfds/object_pool.hpp"

int main() {
  constexpr std::size_t pool_size = 1 << 16;
  constexpr std::uint64_t iters = 1'000'000;

  lfds::ObjectPool<std::uint64_t> pool(pool_size);

  auto t0 = std::chrono::steady_clock::now();
  for (std::uint64_t i = 0; i < iters; ++i) {
    auto* p = pool.create(i);
    if (!p) {
      break;
    }
    pool.destroy(p);
  }
  auto t1 = std::chrono::steady_clock::now();

  auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();
  double ops = static_cast<double>(iters) / (static_cast<double>(ns) / 1e9);

  std::cout << "Pool ops/sec: " << ops << "\n";
  return 0;
}
