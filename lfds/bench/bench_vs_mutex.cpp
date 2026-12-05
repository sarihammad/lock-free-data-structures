// Independent harness for sarihammad/lock-free-data-structures.
// Measures the library's SpscRing and MpmcBoundedQueue against a mutex+std::queue baseline.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

#include "lfds/mpmc_queue.hpp"
#include "lfds/spsc_ring.hpp"

using clk = std::chrono::steady_clock;

template <typename Q>
struct MpmcAdapter {
  explicit MpmcAdapter(std::size_t cap) : q(cap) {}
  bool try_push(const std::uint64_t& v) { return q.try_enqueue(v); }
  bool try_pop(std::uint64_t& o) { return q.try_dequeue(o); }
  Q q;
};

template <typename T>
struct MutexQueue {
  explicit MutexQueue(std::size_t cap) : cap_(cap) {}
  bool try_push(const T& v) {
    std::lock_guard<std::mutex> g(m_);
    if (q_.size() >= cap_) return false;
    q_.push(v);
    return true;
  }
  bool try_pop(T& out) {
    std::lock_guard<std::mutex> g(m_);
    if (q_.empty()) return false;
    out = q_.front();
    q_.pop();
    return true;
  }
  std::mutex m_;
  std::queue<T> q_;
  std::size_t cap_;
};

template <typename Q>
double spsc_throughput(std::uint64_t n) {
  Q q(1024);
  std::atomic<bool> go{false};
  std::uint64_t sink = 0;
  std::thread c([&] {
    while (!go.load(std::memory_order_acquire)) {}
    std::uint64_t v;
    for (std::uint64_t i = 0; i < n; ++i) { while (!q.try_pop(v)) {} sink += v; }
  });
  auto t0 = clk::now();
  go.store(true, std::memory_order_release);
  for (std::uint64_t i = 0; i < n; ++i) { while (!q.try_push(i)) {} }
  c.join();
  double s = std::chrono::duration<double>(clk::now() - t0).count();
  if (sink == 42) std::puts("");
  return n / s;
}

// Ping-pong: round trip through two queues. Returns mean RTT in ns (batch-timed).
template <typename Q>
double spsc_rtt_ns(std::uint64_t n) {
  Q a(1024), b(1024);
  std::thread echo([&] {
    std::uint64_t v;
    for (std::uint64_t i = 0; i < n; ++i) { while (!a.try_pop(v)) {} while (!b.try_push(v)) {} }
  });
  std::uint64_t v;
  for (int i = 0; i < 10000 && i < (int)n; ++i) {}  // no-op
  auto t0 = clk::now();
  for (std::uint64_t i = 0; i < n; ++i) { while (!a.try_push(i)) {} while (!b.try_pop(v)) {} }
  double ns = std::chrono::duration<double, std::nano>(clk::now() - t0).count();
  echo.join();
  return ns / n;
}

template <typename Q>
double mpmc_throughput(int P, int C, std::uint64_t per_producer) {
  Q q(1024);
  std::atomic<bool> go{false};
  std::atomic<std::uint64_t> consumed{0};
  const std::uint64_t total = per_producer * P;
  std::vector<std::thread> ts;
  for (int p = 0; p < P; ++p)
    ts.emplace_back([&] {
      while (!go.load(std::memory_order_acquire)) {}
      for (std::uint64_t i = 0; i < per_producer; ++i) { while (!q.try_push(i)) {} }
    });
  for (int c = 0; c < C; ++c)
    ts.emplace_back([&] {
      while (!go.load(std::memory_order_acquire)) {}
      std::uint64_t v;
      while (consumed.load(std::memory_order_relaxed) < total) {
        if (q.try_pop(v)) consumed.fetch_add(1, std::memory_order_relaxed);
      }
    });
  auto t0 = clk::now();
  go.store(true, std::memory_order_release);
  for (auto& t : ts) t.join();
  double s = std::chrono::duration<double>(clk::now() - t0).count();
  return total / s;
}

template <typename F>
double median_of(int runs, F f) {
  std::vector<double> v;
  for (int i = 0; i < runs; ++i) v.push_back(f());
  std::sort(v.begin(), v.end());
  return v[v.size() / 2];
}

int main() {
  const int R = 7;
  using Spsc = lfds::SpscRing<std::uint64_t>;
  using Mpmc = MpmcAdapter<lfds::MpmcBoundedQueue<std::uint64_t>>;
  using Mtx = MutexQueue<std::uint64_t>;

  double s1 = median_of(R, [] { return spsc_throughput<Spsc>(50'000'000); });
  double s2 = median_of(R, [] { return spsc_throughput<Mtx>(5'000'000); });
  std::printf("SPSC throughput  lfds=%.1f M/s  mutex=%.1f M/s  speedup=%.1fx\n", s1 / 1e6, s2 / 1e6, s1 / s2);

  double r1 = median_of(R, [] { return spsc_rtt_ns<Spsc>(2'000'000); });
  double r2 = median_of(R, [] { return spsc_rtt_ns<Mtx>(500'000); });
  std::printf("SPSC round-trip  lfds=%.0f ns  mutex=%.0f ns  (one-way ~%.0f ns)\n", r1, r2, r1 / 2);

  double m1 = median_of(R, [] { return mpmc_throughput<Mpmc>(2, 2, 10'000'000); });
  double m2 = median_of(R, [] { return mpmc_throughput<Mtx>(2, 2, 2'000'000); });
  std::printf("MPMC 2P/2C       lfds=%.1f M/s  mutex=%.1f M/s  speedup=%.1fx\n", m1 / 1e6, m2 / 1e6, m1 / m2);
  double m3 = median_of(R, [] { return mpmc_throughput<Mpmc>(4, 4, 5'000'000); });
  double m4 = median_of(R, [] { return mpmc_throughput<Mtx>(4, 4, 1'000'000); });
  std::printf("MPMC 4P/4C       lfds=%.1f M/s  mutex=%.1f M/s  speedup=%.1fx\n", m3 / 1e6, m4 / 1e6, m3 / m4);
}
