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
class MpmcBoundedQueue {
 public:
  explicit MpmcBoundedQueue(std::size_t capacity_pow2)
      : capacity_(normalize_capacity(capacity_pow2)),
        mask_(capacity_ - 1),
        buffer_(std::make_unique<Cell[]>(capacity_)) {
    for (std::size_t i = 0; i < capacity_; ++i) {
      buffer_[i].seq.store(i, std::memory_order_relaxed);
    }
  }

  ~MpmcBoundedQueue() {
    drain_destroy();
  }

  MpmcBoundedQueue(const MpmcBoundedQueue&) = delete;
  MpmcBoundedQueue& operator=(const MpmcBoundedQueue&) = delete;

  bool try_enqueue(const T& v) {
    return emplace(v);
  }

  bool try_enqueue(T&& v) {
    return emplace(std::move(v));
  }

  bool try_dequeue(T& out) {
    Cell* cell = nullptr;
    std::size_t pos = dequeue_pos_.value.load(std::memory_order_relaxed);
    for (;;) {
      cell = &buffer_[pos & mask_];
      auto seq = cell->seq.load(std::memory_order_acquire);
      auto diff = static_cast<std::intptr_t>(seq) - static_cast<std::intptr_t>(pos + 1);
      if (diff == 0) {
        if (dequeue_pos_.value.compare_exchange_weak(
                pos, pos + 1, std::memory_order_relaxed)) {
          break;
        }
      } else if (diff < 0) {
        return false;
      } else {
        pos = dequeue_pos_.value.load(std::memory_order_relaxed);
      }
    }

    T* ptr = std::launder(reinterpret_cast<T*>(&cell->storage));
    out = std::move(*ptr);
    std::destroy_at(ptr);
    cell->seq.store(pos + capacity_, std::memory_order_release);
    return true;
  }

  std::size_t capacity() const noexcept {
    return capacity_;
  }

 private:
  struct Cell {
    std::atomic<std::size_t> seq;
    std::aligned_storage_t<sizeof(T), alignof(T)> storage;
  };

  template <typename U>
  bool emplace(U&& v) {
    Cell* cell = nullptr;
    std::size_t pos = enqueue_pos_.value.load(std::memory_order_relaxed);
    for (;;) {
      cell = &buffer_[pos & mask_];
      auto seq = cell->seq.load(std::memory_order_acquire);
      auto diff = static_cast<std::intptr_t>(seq) - static_cast<std::intptr_t>(pos);
      if (diff == 0) {
        if (enqueue_pos_.value.compare_exchange_weak(
                pos, pos + 1, std::memory_order_relaxed)) {
          break;
        }
      } else if (diff < 0) {
        return false;
      } else {
        pos = enqueue_pos_.value.load(std::memory_order_relaxed);
      }
    }

    std::construct_at(std::launder(reinterpret_cast<T*>(&cell->storage)),
                      std::forward<U>(v));
    cell->seq.store(pos + 1, std::memory_order_release);
    return true;
  }

  void drain_destroy() {
    auto head = dequeue_pos_.value.load(std::memory_order_relaxed);
    auto tail = enqueue_pos_.value.load(std::memory_order_relaxed);
    while (head != tail) {
      Cell& cell = buffer_[head & mask_];
      T* ptr = std::launder(reinterpret_cast<T*>(&cell.storage));
      std::destroy_at(ptr);
      cell.seq.store(head + capacity_, std::memory_order_relaxed);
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

  cacheline_padded<std::atomic<std::size_t>> enqueue_pos_{0};
  cacheline_padded<std::atomic<std::size_t>> dequeue_pos_{0};

  std::unique_ptr<Cell[]> buffer_;
};

} // namespace lfds
