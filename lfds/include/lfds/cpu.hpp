#pragma once

#include <thread>

#if defined(__x86_64__) || defined(_M_X64) || defined(__i386) || defined(_M_IX86)
  #include <immintrin.h>
#endif

namespace lfds {

inline void cpu_relax() noexcept {
#if defined(__x86_64__) || defined(_M_X64) || defined(__i386) || defined(_M_IX86)
  _mm_pause();
#else
  std::this_thread::yield();
#endif
}

} // namespace lfds
