#pragma once

#include <cstddef>
#include <new>

namespace lfds {

inline constexpr std::size_t cacheline =
#ifdef __cpp_lib_hardware_interference_size
    std::hardware_destructive_interference_size;
#else
    64;
#endif

template <typename T>
struct cacheline_padded {
  alignas(cacheline) T value;

  cacheline_padded() = default;
  template <typename U>
  explicit cacheline_padded(U&& v) : value(static_cast<U&&>(v)) {}
};

} // namespace lfds
