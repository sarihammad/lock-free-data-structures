#pragma once

#include <atomic>
#include <cstdint>

namespace lfds {

struct Counters {
  std::atomic<std::uint64_t> pushes{0};
  std::atomic<std::uint64_t> pops{0};
  std::atomic<std::uint64_t> cas_failures{0};
  std::atomic<std::uint64_t> drops{0};
};

} // namespace lfds
