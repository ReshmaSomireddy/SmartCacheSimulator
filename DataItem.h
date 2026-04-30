# Design Notes — Smart Cache Management Simulator

## Motivation

Caching is fundamental to systems performance.  The **eviction policy** — deciding which item to remove when the cache is full — determines the hit rate more than almost any other design choice.

This document covers the theoretical and practical decisions made in this simulator.

---

## Greedy Algorithm vs Dynamic Programming

| Approach | Optimal? | Complexity | Why not chosen |
|---|---|---|---|
| Brute-force | ✓ (exact) | O(2ⁿ) | Infeasible for n > 30 |
| Dynamic Programming (0-1 Knapsack) | ✓ (exact, integral) | O(n·C) — pseudo-polynomial | Capacity C is a real number (KB), not integer; DP over floating-point is impractical |
| **Greedy (this project)** | ≈ optimal | O(n log n) | Simple, fast, works with real-valued sizes |

For the **fractional knapsack** problem (where you can keep a fraction of an item), the greedy algorithm is **provably optimal**.  Our cache eviction is similar: items are either kept or removed whole, but the greedy ranking is an excellent heuristic with strong empirical performance.

---

## Utility Score Design

Three components were considered:

1. **Frequency / Size** — pure value-density metric.  Rewards small, frequently-accessed items.
2. **Recency** — exponential decay penalises stale items.
3. **Hybrid** — weighted sum of (1) and (2), controlled by `alpha`.

The hybrid is superior because:
- Pure frequency ignores temporal locality (a popular item from last week may not be useful now).
- Pure recency ignores items that are accessed infrequently but absolutely must not be evicted (e.g., a config block read once per hour).

---

## Data Structure Choices

### `std::map<string, DataItem>` for cache store

- O(log n) lookup, insert, erase.
- Ordered by key — useful for deterministic state printing.
- Alternative: `std::unordered_map` gives O(1) average but worst-case O(n); also non-deterministic iteration order makes debugging harder.

### `std::priority_queue` (min-heap) for eviction

- Built on-demand when eviction is triggered.
- O(n log n) build, O(log n) per pop.
- Alternative: maintain a persistent ordered structure (e.g., `std::set`) updated on every access.  This would reduce eviction build cost to O(log n) but add O(log n) overhead to every `access()` call, which is far more frequent.

### `std::vector<string>` for eviction log

- O(1) append, O(n) full scan for printing.
- Sufficient for audit/debug purposes.

---

## Edge Cases Handled

| Scenario | Handling |
|---|---|
| Item larger than entire cache | Rejected with `[REJECT]` message |
| Inserting duplicate key | Updates value + size, adjusts `usedKB_` |
| Empty cache access | Returns miss, increments misses counter |
| Zero frequency item | Still assigned recency score; not zero utility |
| Cache exactly full | Eviction runs before new insert |

---

## Future Enhancements

- **Persistence**: serialize cache state to JSON / binary on shutdown and reload on startup.
- **TTL (Time-To-Live)**: automatically expire items after a configurable duration.
- **Multi-tier cache**: L1 (small, fast) + L2 (large, slower) with promotion/demotion.
- **Concurrent access**: `std::shared_mutex` for reader-writer locking.
- **Benchmark mode**: compare hit rates of FIFO, LRU, and Greedy on the same workload.
