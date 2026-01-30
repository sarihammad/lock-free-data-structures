#pragma once

#include <atomic>
#include <cstddef>
#include <new>
#include <utility>

#include "lfds/hazard_ptr.hpp"
#include "lfds/object_pool.hpp"
#include "lfds/tagged_ptr.hpp"

namespace lfds {

template <typename T, template <typename> class Alloc = ObjectPoolAllocator>
class TreiberStack {
 public:
  explicit TreiberStack(std::size_t pool_size = 1024, bool fallback = true)
      : alloc_(pool_size, fallback) {
    head_.store(nullptr, 0, std::memory_order_relaxed);
  }

  void push(const T& v) {
    emplace(v);
  }

  void push(T&& v) {
    emplace(std::move(v));
  }

  bool try_pop(T& out) {
    auto& ctx = hp::local_thread_context();
    hp::Guard guard(ctx);

    for (;;) {
      auto head = head_.load(std::memory_order_acquire);
      Node* node = head.ptr;
      if (!node) {
        return false;
      }
      guard.protect_ptr(node);
      auto head_check = head_.load(std::memory_order_acquire);
      if (head_check.ptr != node || head_check.tag != head.tag) {
        continue;
      }

      Node* next = node->next.load(std::memory_order_relaxed);
      typename TaggedPtr<Node, 2>::Value desired{next, head.tag + 1};
      if (head_.compare_exchange(head, desired,
                                 std::memory_order_acq_rel,
                                 std::memory_order_acquire)) {
        out = std::move(node->value);
        guard.clear();
        hp::retire(ctx, node, [this](Node* n) { alloc_.destroy(n); });
        return true;
      }
    }
  }

 private:
  struct Node {
    std::atomic<Node*> next{nullptr};
    T value;

    template <typename... Args>
    explicit Node(Args&&... args) : value(std::forward<Args>(args)...) {}
  };

  template <typename U>
  void emplace(U&& v) {
    Node* node = alloc_.create(std::forward<U>(v));
    if (!node) {
      throw std::bad_alloc();
    }
    auto head = head_.load(std::memory_order_acquire);
    for (;;) {
      node->next.store(head.ptr, std::memory_order_relaxed);
      typename TaggedPtr<Node, 2>::Value desired{node, head.tag + 1};
      if (head_.compare_exchange(head, desired,
                                 std::memory_order_release,
                                 std::memory_order_acquire)) {
        return;
      }
    }
  }

  Alloc<Node> alloc_;
  TaggedPtr<Node, 2> head_;
};

} // namespace lfds
