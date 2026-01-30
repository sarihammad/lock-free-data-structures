#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>

#include "lfds/tagged_ptr.hpp"

namespace lfds {

// Intrusive MPMC freelist: Node must contain std::atomic<Node*> next.
template <typename Node>
class FreeList {
 public:
  static_assert(alignof(Node) >= 4, "Node alignment must be >= 4 for tagging");

  FreeList() : head_(nullptr, 0) {}

  void push(Node* node) {
    auto expected = head_.load(std::memory_order_acquire);
    for (;;) {
      node->next.store(expected.ptr, std::memory_order_relaxed);
      typename TaggedPtr<Node, 2>::Value desired{node, expected.tag + 1};
      if (head_.compare_exchange(expected, desired,
                                 std::memory_order_acq_rel,
                                 std::memory_order_acquire)) {
        return;
      }
    }
  }

  Node* pop() {
    auto expected = head_.load(std::memory_order_acquire);
    for (;;) {
      if (!expected.ptr) {
        return nullptr;
      }
      Node* next = expected.ptr->next.load(std::memory_order_relaxed);
      typename TaggedPtr<Node, 2>::Value desired{next, expected.tag + 1};
      if (head_.compare_exchange(expected, desired,
                                 std::memory_order_acq_rel,
                                 std::memory_order_acquire)) {
        return expected.ptr;
      }
    }
  }

 private:
  TaggedPtr<Node, 2> head_;
};

} // namespace lfds
