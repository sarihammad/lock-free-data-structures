# Design Notes

This document summarizes linearization points, memory ordering, progress guarantees, and reclamation assumptions for each structure.

## SPSC Ring Queue
- Progress: wait-free for single producer/single consumer.
- Linearization:
  - Enqueue: release store to `tail` after element construction.
  - Dequeue: release store to `head` after element destruction.
- Memory ordering:
  - Producer reads `head` with acquire to observe consumer progress.
  - Consumer reads `tail` with acquire to observe producer writes.
- Reclamation: none (bounded array).

## MPSC Queue (Michael-Scott style, single consumer)
- Progress: lock-free for enqueue; wait-free for single consumer dequeue (bounded by loop-less path).
- Linearization:
  - Enqueue: atomic exchange on `tail` publishes node; release store to `prev->next` links it.
  - Dequeue: acquire load of `head->next` to observe published node.
- Memory ordering:
  - Producers use `tail.exchange` with acq_rel and store `prev->next` with release.
  - Consumer loads `head->next` with acquire and then moves value.
- Reclamation: consumer destroys old head node; nodes allocated via pool and optionally fallback new/delete.

## MPMC Bounded Queue (Vyukov)
- Progress: lock-free for enqueue/dequeue.
- Linearization:
  - Enqueue: release store of slot sequence to `pos+1` after construction.
  - Dequeue: release store of slot sequence to `pos+capacity` after destruction.
- Memory ordering:
  - Acquire load of slot sequence before claiming slot.
  - Release store after publishing or freeing slot.
- Reclamation: none (bounded array).

## Treiber Stack
- Progress: lock-free for push/pop.
- Linearization:
  - Push: successful CAS on head.
  - Pop: successful CAS on head.
- ABA: mitigated with tagged head + hazard pointers for safe reclamation.
- Memory ordering:
  - Push: release CAS to publish node and its contents.
  - Pop: acquire on head load, acq_rel on CAS.
- Reclamation: hazard pointers; nodes retired on pop, reclaimed after scans.

## FreeList (Intrusive MPMC)
- Progress: lock-free push/pop.
- Linearization: successful CAS on tagged head.
- ABA: mitigated with tagged head.
- Reclamation: none (nodes are owned by pool or user).

## ObjectPool
- Progress: lock-free allocate/free (MPMC) with freelist.
- Linearization: freelist CAS.
- Reclamation: pool owns memory; no allocations after init.

## Hazard Pointers
- Model: global registry of hazard records; per-thread guards protect pointers.
- Retire/scan:
  - `retire` appends to per-thread list.
  - `scan` collects hazards and reclaims nodes not currently protected.
- Progress: lock-free scan; allocation for retire list uses `std::function` and `std::vector`.
- Assumptions: threads eventually release guards; thread contexts should be destroyed after concurrency ends.
