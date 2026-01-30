#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

#include "lfds/alignment.hpp"

namespace lfds {

template <typename T>
class SpscRing {
 public:
  explicit SpscRing(std::size_t capacity_pow2)
      : capacity_(normalize_capacity(capacity_pow2)),
        mask_(capacity_ - 1),
        storage_(std::make_unique<Storage[]>(capacity_)) {}

  ~SpscRing() {
    drain_destroy();
  }

  SpscRing(const SpscRing&) = delete;
  SpscRing& operator=(const SpscRing&) = delete;

  bool try_push(const T& v) {
    return emplace(v);
  }

  bool try_push(T&& v) {
    return emplace(std::move(v));
  }

  bool try_pop(T& out) {
    auto head = head_.value.load(std::memory_order_relaxed);
    auto tail = tail_.value.load(std::memory_order_acquire);
    if (tail == head) {
      return false;
    }

    auto& slot = storage_[head & mask_];
    T* ptr = std::launder(reinterpret_cast<T*>(&slot));
    out = std::move(*ptr);
    std::destroy_at(ptr);

    head_.value.store(head + 1, std::memory_order_release);
    return true;
  }

  std::size_t capacity() const noexcept {
    return capacity_;
  }

  std::size_t approx_size() const noexcept {
    auto head = head_.value.load(std::memory_order_acquire);
    auto tail = tail_.value.load(std::memory_order_acquire);
    return static_cast<std::size_t>(tail - head);
  }

 private:
  using Storage = std::aligned_storage_t<sizeof(T), alignof(T)>;

  template <typename U>
  bool emplace(U&& v) {
    auto tail = tail_.value.load(std::memory_order_relaxed);
    auto head = head_.value.load(std::memory_order_acquire);
    if (static_cast<std::size_t>(tail - head) >= capacity_) {
      return false;
    }

    auto& slot = storage_[tail & mask_];
    std::construct_at(std::launder(reinterpret_cast<T*>(&slot)), std::forward<U>(v));
    tail_.value.store(tail + 1, std::memory_order_release);
    return true;
  }

  void drain_destroy() {
    auto head = head_.value.load(std::memory_order_relaxed);
    auto tail = tail_.value.load(std::memory_order_relaxed);
    while (head != tail) {
      auto& slot = storage_[head & mask_];
      T* ptr = std::launder(reinterpret_cast<T*>(&slot));
      std::destroy_at(ptr);
      ++head;
    }
  }

  static std::size_t normalize_capacity(std::size_t n) {
    if (n < 2) {
      return 2;
    }
    if ((n & (n - 1)) == 0) {
      return n;
    }
    std::size_t pow2 = 1;
    while (pow2 < n) {
      pow2 <<= 1;
    }
    return pow2;
  }

  const std::size_t capacity_;
  const std::size_t mask_;

  cacheline_padded<std::atomic<std::uint32_t>> head_{0};
  cacheline_padded<std::atomic<std::uint32_t>> tail_{0};

  std::unique_ptr<Storage[]> storage_;
};

} // namespace lfds
