# Lock-Free Data Structures Library (C++23)

Production-grade, header-first lock-free data structures with documented progress guarantees and memory ordering. Minimal dependencies (C++23 only).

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
```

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

## Notes
See `DESIGN.md` for linearization points, memory ordering, and reclamation assumptions.
