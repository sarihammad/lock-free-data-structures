# Lock-Free Data Structures Library

Lock-free data structures with documented progress guarantees and memory ordering.

## Included

| Structure | Producers | Consumers | Bounded | Progress | Reclamation |
| --- | --- | --- | --- | --- | --- |
| SPSC Ring Queue | 1 | 1 | Yes | Wait-free | None |
| MPSC Queue | N | 1 | Unbounded (pool-backed) | Lock-free | None |
| MPMC Bounded Queue (Vyukov) | N | N | Yes | Lock-free | None |
| Treiber Stack | N | N | Unbounded (pool-backed) | Lock-free | Hazard Pointers |
| FreeList (intrusive) | N | N | Unbounded | Lock-free | None |
| ObjectPool | N | N | Fixed capacity | Lock-free | None |
| Hazard Pointers | - | - | - | Lock-free scan | N/A |

## Build
```
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

## Benchmarks
```
cmake -S . -B build -DLFDS_BUILD_BENCH=ON
cmake --build build
./build/bench_spsc
./build/bench_mpsc
./build/bench_mpmc
./build/bench_stack
./build/bench_pool
./build/bench_reclamation
./build/bench_vs_mutex
```

### Results versus a mutex-guarded queue

`bench_vs_mutex` compares these queues against `std::mutex` + `std::queue` with the same capacity (1024).

| Scenario | lfds | mutex queue | Ratio |
|---|---|---|---|
| SPSC ping-pong round trip (two threads, two queues) | **163 ns** | 14 µs | **~85x lower latency** |
| SPSC throughput, 50M items | 21–23M ops/s | 13M ops/s | 1.7x |
| MPMC throughput, 2 producers / 2 consumers | 13.3M ops/s | 16.0M ops/s | 0.8x |
| MPMC throughput, 4 producers / 4 consumers | 4.6M ops/s | 12.2M ops/s | 0.4x |

**Setup**
- Hardware: Apple M1 (4 performance + 4 efficiency cores), macOS 15.5
- Compiler: Apple clang 17, `-O3`
- Reported value: median of 7 batch-timed runs
- macOS can't pin threads to cores, so the multi-threaded numbers include scheduler noise.

**Reading the results**
- The SPSC ring's advantage is **latency**: a handoff never blocks or enters the kernel.
- Under heavy MPMC contention on this machine, all threads spin on shared cache lines, and the macOS mutex (which parks waiters) delivers more throughput.
- `cpu_relax()` falls back to `std::this_thread::yield()` on non-x86 targets.
- x86-64 Linux numbers with pinned cores will differ.

## Sanitizers
- `LFDS_SANITIZE_ADDRESS=ON`
- `LFDS_SANITIZE_UNDEFINED=ON`
- `LFDS_SANITIZE_THREAD=ON`

## Usage
```cpp
#include "lfds/spsc_ring.hpp"
#include "lfds/stack.hpp"

lfds::SpscRing<int> q(1024);
q.try_push(1);
int out = 0;
q.try_pop(out);

lfds::TreiberStack<int> stack(1024, true);
stack.push(42);
stack.try_pop(out);
```

## Reclamation
Hazard pointers are provided in `lfds/hazard_ptr.hpp`. The Treiber stack uses them internally and retires nodes on pop. If you build custom structures, use `lfds::hp::ThreadContext` + `lfds::hp::Guard` and call `lfds::hp::retire`.

## Known limitations

- **Hazard-pointer slots are never returned.** `ThreadContext::acquire_slot()` only ever increments `next_slot_`, and `release_slot()` clears the pointer but doesn't free the slot.
  - With `kHazardSlots = 2`, the third guarded operation on a thread throws `hazard pointer slots exhausted`. This is why `test_stack` currently fails.
  - Planned fix: track free slots with a bitmask.

## Notes
See `DESIGN.md` for linearization points, memory ordering, and reclamation assumptions.
