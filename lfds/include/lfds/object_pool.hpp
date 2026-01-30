#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

#include "lfds/freelist.hpp"

namespace lfds {

template <typename T>
class ObjectPool {
 public:
  explicit ObjectPool(std::size_t n) : capacity_(n) {
    if (capacity_ == 0) {
      nodes_ = nullptr;
      return;
    }
    nodes_ = static_cast<Node*>(::operator new[](capacity_ * sizeof(Node),
                                                std::align_val_t{alignof(Node)}));
    for (std::size_t i = 0; i < capacity_; ++i) {
      Node* node = new (&nodes_[i]) Node();
      freelist_.push(node);
    }
  }

  ~ObjectPool() {
    if (!nodes_) {
      return;
    }
    for (std::size_t i = 0; i < capacity_; ++i) {
      Node& node = nodes_[i];
      if (node.in_use.load(std::memory_order_relaxed)) {
        T* ptr = node.ptr();
        std::destroy_at(ptr);
        node.in_use.store(false, std::memory_order_relaxed);
      }
      node.~Node();
    }
    ::operator delete[](nodes_, std::align_val_t{alignof(Node)});
  }

  ObjectPool(const ObjectPool&) = delete;
  ObjectPool& operator=(const ObjectPool&) = delete;

  template <typename... Args>
  T* create(Args&&... args) {
    Node* node = freelist_.pop();
    if (!node) {
      return nullptr;
    }
    node->in_use.store(true, std::memory_order_relaxed);
    T* ptr = node->ptr();
    std::construct_at(ptr, std::forward<Args>(args)...);
    return ptr;
  }

  void destroy(T* ptr) {
    if (!ptr) {
      return;
    }
    Node* node = node_from_ptr(ptr);
    std::destroy_at(ptr);
    node->in_use.store(false, std::memory_order_relaxed);
    freelist_.push(node);
  }

  bool owns(T* ptr) const {
    if (!nodes_) {
      return false;
    }
    auto base = reinterpret_cast<std::byte*>(nodes_);
    auto end = base + capacity_ * sizeof(Node);
    auto p = reinterpret_cast<std::byte*>(ptr);
    return p >= base && p < end;
  }

 private:
  struct Node {
    std::atomic<Node*> next{nullptr};
    std::atomic<bool> in_use{false};
    std::aligned_storage_t<sizeof(T), alignof(T)> storage;

    T* ptr() {
      return std::launder(reinterpret_cast<T*>(&storage));
    }
  };

  static Node* node_from_ptr(T* ptr) {
    auto raw = reinterpret_cast<std::byte*>(ptr);
    return reinterpret_cast<Node*>(raw - offsetof(Node, storage));
  }

  std::size_t capacity_ = 0;
  Node* nodes_ = nullptr;
  FreeList<Node> freelist_;
};

template <typename T>
class ObjectPoolAllocator {
 public:
  explicit ObjectPoolAllocator(std::size_t n, bool fallback = true)
      : pool_(n), fallback_(fallback) {}

  template <typename... Args>
  T* create(Args&&... args) {
    if (T* ptr = pool_.create(std::forward<Args>(args)...)) {
      return ptr;
    }
    if (fallback_) {
      return new T(std::forward<Args>(args)...);
    }
    return nullptr;
  }

  void destroy(T* ptr) {
    if (!ptr) {
      return;
    }
    if (pool_.owns(ptr)) {
      pool_.destroy(ptr);
    } else {
      delete ptr;
    }
  }

 private:
  ObjectPool<T> pool_;
  bool fallback_ = true;
};

} // namespace lfds
