#include <chrono>
#include <cstdint>
#include <iostream>

#include "lfds/hazard_ptr.hpp"

struct Node {
  std::uint64_t value = 0;
};

int main() {
  constexpr std::uint64_t iters = 100'000;

  lfds::hp::ThreadContext ctx;

  auto t0 = std::chrono::steady_clock::now();
  for (std::uint64_t i = 0; i < iters; ++i) {
    Node* n = new Node{i};
    lfds::hp::retire(ctx, n, [](Node* p) { delete p; });
  }
  lfds::hp::scan(ctx);
  auto t1 = std::chrono::steady_clock::now();

  auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();
  double ops = static_cast<double>(iters) / (static_cast<double>(ns) / 1e9);

  std::cout << "Reclamation ops/sec: " << ops << "\n";
  return 0;
}
