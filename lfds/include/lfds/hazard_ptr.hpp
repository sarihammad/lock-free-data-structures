#pragma once

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <vector>

namespace lfds::hp {

inline constexpr std::size_t kMaxThreads = 128;
inline constexpr std::size_t kHazardSlots = 2;
inline constexpr std::size_t kRetireThreshold = 64;

struct HazardRecord {
  std::atomic<bool> active{false};
  std::atomic<void*> hazards[kHazardSlots];

  HazardRecord() {
    for (auto& h : hazards) {
      h.store(nullptr, std::memory_order_relaxed);
    }
  }
};

inline HazardRecord g_records[kMaxThreads];

struct RetiredNode {
  void* ptr;
  std::function<void(void*)> deleter;
};

class ThreadContext {
 public:
  ThreadContext() {
    acquire_record();
  }

  ~ThreadContext() {
    clear_hazards();
    scan();
    record().active.store(false, std::memory_order_release);
  }

  ThreadContext(const ThreadContext&) = delete;
  ThreadContext& operator=(const ThreadContext&) = delete;

  std::size_t acquire_slot() {
    if (next_slot_ >= kHazardSlots) {
      throw std::runtime_error("hazard pointer slots exhausted");
    }
    return next_slot_++;
  }

  void release_slot(std::size_t slot) {
    record().hazards[slot].store(nullptr, std::memory_order_release);
  }

  void set_hazard(std::size_t slot, void* ptr) {
    record().hazards[slot].store(ptr, std::memory_order_release);
  }

  void clear_hazards() {
    for (auto& h : record().hazards) {
      h.store(nullptr, std::memory_order_release);
    }
  }

  void retire(RetiredNode node) {
    retired_.push_back(std::move(node));
    if (retired_.size() >= kRetireThreshold) {
      scan();
    }
  }

  void scan() {
    std::vector<void*> hazards;
    hazards.reserve(kMaxThreads * kHazardSlots);

    for (std::size_t i = 0; i < kMaxThreads; ++i) {
      if (!g_records[i].active.load(std::memory_order_acquire)) {
        continue;
      }
      for (auto& h : g_records[i].hazards) {
        void* ptr = h.load(std::memory_order_acquire);
        if (ptr) {
          hazards.push_back(ptr);
        }
      }
    }

    auto it = retired_.begin();
    while (it != retired_.end()) {
      if (std::find(hazards.begin(), hazards.end(), it->ptr) == hazards.end()) {
        it->deleter(it->ptr);
        it = retired_.erase(it);
      } else {
        ++it;
      }
    }
  }

 private:
  void acquire_record() {
    for (std::size_t i = 0; i < kMaxThreads; ++i) {
      bool expected = false;
      if (g_records[i].active.compare_exchange_strong(
              expected, true, std::memory_order_acq_rel)) {
        record_index_ = i;
        return;
      }
    }
    throw std::runtime_error("hazard pointer registry full");
  }

  HazardRecord& record() {
    return g_records[record_index_];
  }

  std::size_t record_index_ = 0;
  std::size_t next_slot_ = 0;
  std::vector<RetiredNode> retired_;
};

class Guard {
 public:
  explicit Guard(ThreadContext& ctx) : ctx_(&ctx), slot_(ctx.acquire_slot()) {}

  ~Guard() {
    clear();
  }

  Guard(const Guard&) = delete;
  Guard& operator=(const Guard&) = delete;

  template <typename T>
  T* protect(const std::atomic<T*>& src) {
    T* ptr = nullptr;
    do {
      ptr = src.load(std::memory_order_acquire);
      ctx_->set_hazard(slot_, ptr);
    } while (ptr != src.load(std::memory_order_acquire));
    return ptr;
  }

  template <typename T>
  T* protect_ptr(T* ptr) {
    ctx_->set_hazard(slot_, ptr);
    return ptr;
  }

  void clear() {
    if (ctx_) {
      ctx_->release_slot(slot_);
      ctx_ = nullptr;
    }
  }

 private:
  ThreadContext* ctx_;
  std::size_t slot_;
};

inline ThreadContext& local_thread_context() {
  thread_local ThreadContext ctx;
  return ctx;
}

template <typename T, typename Deleter>
void retire(ThreadContext& ctx, T* ptr, Deleter deleter) {
  if (!ptr) {
    return;
  }
  ctx.retire(RetiredNode{
      static_cast<void*>(ptr),
      [deleter](void* p) { deleter(static_cast<T*>(p)); },
  });
}

inline void scan(ThreadContext& ctx) {
  ctx.scan();
}

} // namespace lfds::hp
