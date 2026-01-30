#pragma once

#include <cstdint>
#include <thread>

#include "lfds/cpu.hpp"

namespace lfds {

class Backoff {
 public:
  explicit Backoff(std::uint32_t spin = 64, std::uint32_t yield = 4)
      : spin_(spin), yield_(yield) {}

  void reset() noexcept {
    step_ = 0;
  }

  void pause() noexcept {
    if (step_ < spin_) {
      for (std::uint32_t i = 0; i < (1u << step_); ++i) {
        cpu_relax();
      }
      if (step_ + 1 < spin_) {
        ++step_;
      }
      return;
    }

    if (yield_ > 0) {
      std::this_thread::yield();
    }
  }

 private:
  std::uint32_t spin_;
  std::uint32_t yield_;
  std::uint32_t step_ = 0;
};

} // namespace lfds
