#pragma once

#include <atomic>
#include <cstddef>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

#include "lfds/object_pool.hpp"

namespace lfds {

template <typename T, template <typename> class Alloc = ObjectPoolAllocator>
class MpscQueue {
 public:
  explicit MpscQueue(std::size_t pool_size = 1024, bool fallback = true)
      : alloc_(pool_size, fallback) {
    Node* stub = alloc_.create();
    head_ = stub;
    tail_.store(stub, std::memory_order_relaxed);
  }

  ~MpscQueue() {
    Node* node = head_;
    while (node) {
      Node* next = node->next.load(std::memory_order_relaxed);
      node->destroy_value();
      alloc_.destroy(node);
      node = next;
    }
  }

  MpscQueue(const MpscQueue&) = delete;
  MpscQueue& operator=(const MpscQueue&) = delete;

  bool enqueue(const T& v) {
    return emplace(v);
  }

  bool enqueue(T&& v) {
    return emplace(std::move(v));
  }

  bool try_dequeue(T& out) {
    Node* head = head_;
    Node* next = head->next.load(std::memory_order_acquire);
    if (!next) {
      return false;
    }

    T* value = next->ptr();
    out = std::move(*value);
    next->destroy_value();

    head_ = next;
    alloc_.destroy(head);
    return true;
  }

 private:
  struct Node {
    std::atomic<Node*> next{nullptr};
    bool has_value = false;
    std::aligned_storage_t<sizeof(T), alignof(T)> storage;

    Node() = default;

    template <typename... Args>
    explicit Node(std::in_place_t, Args&&... args) : has_value(true) {
      std::construct_at(ptr(), std::forward<Args>(args)...);
    }

    T* ptr() {
      return std::launder(reinterpret_cast<T*>(&storage));
    }

    void destroy_value() {
      if (has_value) {
        std::destroy_at(ptr());
        has_value = false;
      }
    }
  };

  template <typename U>
  bool emplace(U&& v) {
    Node* node = alloc_.create(std::in_place, std::forward<U>(v));
    if (!node) {
      return false;
    }
    node->next.store(nullptr, std::memory_order_relaxed);
    Node* prev = tail_.exchange(node, std::memory_order_acq_rel);
    prev->next.store(node, std::memory_order_release);
    return true;
  }

  Alloc<Node> alloc_;
  std::atomic<Node*> tail_{nullptr};
  Node* head_ = nullptr;
};

} // namespace lfds
