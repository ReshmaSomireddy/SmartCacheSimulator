#pragma once
#ifndef CACHEMANAGER_H
#define CACHEMANAGER_H

#include "DataItem.h"

#include <vector>
#include <map>
#include <queue>
#include <string>
#include <functional>
#include <optional>

/**
 * @class CacheManager
 * @brief Fixed-capacity cache that uses a greedy eviction policy.
 *
 * ── Greedy Choice ─────────────────────────────────────────────────────────
 * When the cache is full and a new item must be inserted, the manager
 * evicts the item(s) with the LOWEST utility score until enough space
 * is freed.  This locally-optimal decision maximises the aggregate
 * utility retained in the cache, approximating the globally optimal
 * arrangement (analogous to the fractional knapsack problem).
 *
 * Utility(item) = alpha * (frequency / maxFreq)
 *               + (1-alpha) * exp(-lambda * age_seconds)
 *
 * ── Comparison with simple strategies ────────────────────────────────────
 *  FIFO : evicts the oldest-inserted item regardless of usage — can evict
 *         a hot item that happened to arrive early.
 *  LRU  : evicts the least-recently-used item, which is better than FIFO
 *         but ignores frequency and size.
 *  Greedy (this) : considers frequency, recency AND size simultaneously,
 *         choosing the item that wastes the least "value per KB" of cache.
 *
 * ── Complexity ────────────────────────────────────────────────────────────
 *  access()  : O(1) lookup via std::map, O(n log n) rebuild of eviction
 *              priority queue only when eviction is needed → amortised O(log n).
 *  insert()  : O(n log n) in the worst case (full rebuild for eviction).
 *  printState(): O(n log n) for the sorted display.
 */
class CacheManager {
public:
    // ── Construction ────────────────────────────────────────────────────────
    explicit CacheManager(double capacityKB, double alpha = 0.6);

    // ── Core Cache Operations ────────────────────────────────────────────────
    /**
     * @brief Access a key.  Returns true (hit) or false (miss).
     *        On a hit the item's frequency and last-access are updated.
     */
    bool access(const std::string& key);

    /**
     * @brief Insert or update an item in the cache.
     *        If the item already exists its value/size are updated.
     *        If capacity is exceeded, greedy eviction runs first.
     */
    void insert(DataItem item);

    /**
     * @brief Manually remove a key from the cache.
     * @return true if the key was present and removed.
     */
    bool evict(const std::string& key);

    // ── Statistics ───────────────────────────────────────────────────────────
    int    getTotalAccesses()   const { return hits_ + misses_; }
    int    getHits()            const { return hits_;   }
    int    getMisses()          const { return misses_; }
    double getHitRatio()        const;
    double getCurrentUsageKB()  const { return usedKB_; }
    double getCapacityKB()      const { return capacityKB_; }
    int    getItemCount()       const { return static_cast<int>(cache_.size()); }

    // ── Display ──────────────────────────────────────────────────────────────
    void printState()      const;
    void printStatistics() const;
    void printEvictedLog() const;

    // ── Simulation Helper ────────────────────────────────────────────────────
    /**
     * @brief Run a pre-built access sequence against the cache.
     *        For each key: if it exists → hit; if not → miss, then
     *        optionally auto-insert a placeholder item.
     */
    void simulateAccessSequence(const std::vector<std::string>& sequence,
                                bool autoInsert = true);

private:
    // ── Internal helpers ──────────────────────────────────────────────────────
    void greedyEvict(double requiredKB);

    // Priority queue type: (utility, key) — smallest utility at top.
    using EvictionQueue =
        std::priority_queue<std::pair<double, std::string>,
                            std::vector<std::pair<double, std::string>>,
                            std::greater<std::pair<double, std::string>>>;

    EvictionQueue buildEvictionQueue() const;

    // ── Members ───────────────────────────────────────────────────────────────
    double capacityKB_;
    double usedKB_;
    double alpha_;          ///< Frequency weight in utility formula.

    std::map<std::string, DataItem> cache_;   ///< key → DataItem
    std::vector<std::string>        evictLog_;///< history of evicted keys

    int hits_;
    int misses_;
    int insertionOrder_;    ///< Monotonic counter for tie-breaking.
};

#endif // CACHEMANAGER_H
