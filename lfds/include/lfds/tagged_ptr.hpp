#pragma once

#include <atomic>
#include <cstdint>
#include <cstddef>

namespace lfds {

template <typename T, unsigned TagBits>
class TaggedPtr {
 public:
  static_assert(TagBits > 0, "TagBits must be > 0");
  static_assert(sizeof(std::uintptr_t) == 8, "TaggedPtr assumes 64-bit pointers");

  struct Value {
    T* ptr;
    std::uint64_t tag;
  };

  constexpr TaggedPtr() noexcept : packed_(0) {}

  explicit TaggedPtr(T* ptr, std::uint64_t tag = 0) noexcept {
    packed_.store(pack(ptr, tag), std::memory_order_relaxed);
  }

  Value load(std::memory_order order = std::memory_order_acquire) const noexcept {
    auto raw = packed_.load(order);
    return unpack(raw);
  }

  void store(T* ptr, std::uint64_t tag,
             std::memory_order order = std::memory_order_release) noexcept {
    packed_.store(pack(ptr, tag), order);
  }

  bool compare_exchange(Value& expected, Value desired,
                        std::memory_order success = std::memory_order_acq_rel,
                        std::memory_order failure = std::memory_order_acquire) noexcept {
    auto exp_raw = pack(expected.ptr, expected.tag);
    auto des_raw = pack(desired.ptr, desired.tag);
    if (packed_.compare_exchange_strong(exp_raw, des_raw, success, failure)) {
      return true;
    }
    expected = unpack(exp_raw);
    return false;
  }

 private:
  static constexpr std::uintptr_t tag_mask() noexcept {
    return (TagBits >= 64) ? ~std::uintptr_t{0} : ((std::uintptr_t{1} << TagBits) - 1);
  }

  static std::uintptr_t pack(T* ptr, std::uint64_t tag) noexcept {
    auto raw = reinterpret_cast<std::uintptr_t>(ptr);
    auto mask = tag_mask();
    return (raw & ~mask) | (static_cast<std::uintptr_t>(tag) & mask);
  }

  static Value unpack(std::uintptr_t raw) noexcept {
    auto mask = tag_mask();
    return {reinterpret_cast<T*>(raw & ~mask), static_cast<std::uint64_t>(raw & mask)};
  }

  std::atomic<std::uintptr_t> packed_;
};

} // namespace lfds
