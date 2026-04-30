#include "CacheManager.h"

#include <iostream>
#include <iomanip>
#include <algorithm>
#include <stdexcept>
#include <sstream>
#include <cmath>

// ── Construction ──────────────────────────────────────────────────────────────

CacheManager::CacheManager(double capacityKB, double alpha)
    : capacityKB_(capacityKB)
    , usedKB_(0.0)
    , alpha_(alpha)
    , hits_(0)
    , misses_(0)
    , insertionOrder_(0)
{
    if (capacityKB_ <= 0.0)
        throw std::invalid_argument("Cache capacity must be positive.");
    if (alpha_ < 0.0 || alpha_ > 1.0)
        throw std::invalid_argument("Alpha must be in [0, 1].");
}

// ── Core Operations ───────────────────────────────────────────────────────────

bool CacheManager::access(const std::string& key) {
    auto it = cache_.find(key);
    if (it != cache_.end()) {
        it->second.incrementFrequency();
        ++hits_;
        std::cout << "  [HIT]  key=\"" << key << "\""
                  << "  freq=" << it->second.getFrequency()
                  << "  utility=" << std::fixed << std::setprecision(4)
                  << it->second.computeUtility(alpha_) << "\n";
        return true;
    }
    ++misses_;
    std::cout << "  [MISS] key=\"" << key << "\"\n";
    return false;
}

void CacheManager::insert(DataItem item) {
    const std::string& key = item.getKey();

    // ── Update existing item ─────────────────────────────────────────────────
    auto it = cache_.find(key);
    if (it != cache_.end()) {
        double oldSize = it->second.getSizeKB();
        usedKB_ -= oldSize;
        it->second = item;
        usedKB_ += item.getSizeKB();
        std::cout << "  [UPDATE] key=\"" << key << "\""
                  << "  new_size=" << std::fixed << std::setprecision(2)
                  << item.getSizeKB() << " KB\n";
        return;
    }

    // ── Need more space? ─────────────────────────────────────────────────────
    if (usedKB_ + item.getSizeKB() > capacityKB_) {
        greedyEvict(item.getSizeKB());
    }

    // ── Final capacity check ─────────────────────────────────────────────────
    if (usedKB_ + item.getSizeKB() > capacityKB_) {
        std::cout << "  [REJECT] key=\"" << key
                  << "\" — item too large for cache ("
                  << item.getSizeKB() << " KB requested, "
                  << (capacityKB_ - usedKB_) << " KB free).\n";
        return;
    }

    cache_.emplace(key, item);
    usedKB_ += item.getSizeKB();
    ++insertionOrder_;
    std::cout << "  [INSERT] key=\"" << key << "\""
              << "  size=" << std::fixed << std::setprecision(2)
              << item.getSizeKB() << " KB"
              << "  used=" << usedKB_ << "/" << capacityKB_ << " KB\n";
}

bool CacheManager::evict(const std::string& key) {
    auto it = cache_.find(key);
    if (it == cache_.end()) return false;
    usedKB_ -= it->second.getSizeKB();
    evictLog_.push_back(key);
    cache_.erase(it);
    return true;
}

// ── Greedy Eviction ───────────────────────────────────────────────────────────

/**
 * Build a min-heap ordered by utility (lowest-utility items at the top).
 * Pop items until 'requiredKB' of space has been freed.
 *
 * This is the core greedy step: at each iteration we remove the item
 * with the LEAST value-per-space, which is locally optimal and mirrors
 * the fractional-knapsack greedy approach.
 *
 * Time complexity: O(n log n) for heap construction + O(k log n) for
 * k evictions.  In practice k is small.
 */
void CacheManager::greedyEvict(double requiredKB) {
    std::cout << "  [EVICT_START] Need " << std::fixed << std::setprecision(2)
              << requiredKB << " KB, currently used=" << usedKB_
              << "/" << capacityKB_ << " KB\n";

    EvictionQueue pq = buildEvictionQueue();

    double freed = 0.0;
    while (!pq.empty() && (usedKB_ + requiredKB - freed) > capacityKB_) {
        auto [util, key] = pq.top();
        pq.pop();

        auto it = cache_.find(key);
        if (it == cache_.end()) continue; // stale entry

        double sz = it->second.getSizeKB();
        std::cout << "    [EVICT]  key=\"" << key << "\""
                  << "  utility=" << std::fixed << std::setprecision(4) << util
                  << "  size=" << std::fixed << std::setprecision(2) << sz << " KB\n";

        evictLog_.push_back(key);
        usedKB_ -= sz;
        freed   += sz;
        cache_.erase(it);
    }

    std::cout << "  [EVICT_END]  Freed=" << std::fixed << std::setprecision(2)
              << freed << " KB, used=" << usedKB_ << "/" << capacityKB_ << " KB\n";
}

CacheManager::EvictionQueue CacheManager::buildEvictionQueue() const {
    EvictionQueue pq;
    std::time_t now = std::time(nullptr);
    for (const auto& [key, item] : cache_) {
        double util = item.computeUtility(alpha_, now);
        pq.push({util, key});
    }
    return pq;
}

// ── Simulation ────────────────────────────────────────────────────────────────

void CacheManager::simulateAccessSequence(const std::vector<std::string>& sequence,
                                          bool autoInsert) {
    int step = 0;
    for (const auto& key : sequence) {
        ++step;
        std::cout << "\n── Step " << std::setw(3) << step
                  << " ─ access(\"" << key << "\") ──────────────────────\n";

        bool hit = access(key);

        if (!hit && autoInsert) {
            // Auto-generate a small placeholder item on a miss.
            // Size is pseudo-random between 1–10 KB based on key hash.
            double sz = 1.0 + static_cast<double>(
                            std::hash<std::string>{}(key) % 10);
            DataItem placeholder(key, "auto:" + key, sz, 1);
            insert(placeholder);
        }

        printState();
    }
}

// ── Statistics ────────────────────────────────────────────────────────────────

double CacheManager::getHitRatio() const {
    int total = hits_ + misses_;
    return total == 0 ? 0.0 : static_cast<double>(hits_) / total;
}

// ── Display ───────────────────────────────────────────────────────────────────

void CacheManager::printState() const {
    std::cout << "\n  ┌─ Cache State (" << cache_.size() << " items | "
              << std::fixed << std::setprecision(2) << usedKB_
              << "/" << capacityKB_ << " KB used) ─────────────────────────────\n";

    // Display sorted by descending utility for readability.
    std::vector<const DataItem*> sorted;
    sorted.reserve(cache_.size());
    for (const auto& [k, v] : cache_) sorted.push_back(&v);

    std::time_t now = std::time(nullptr);
    std::sort(sorted.begin(), sorted.end(),
              [&](const DataItem* a, const DataItem* b) {
                  return a->computeUtility(alpha_, now) >
                         b->computeUtility(alpha_, now);
              });

    for (const auto* item : sorted) item->print();
    std::cout << "  └────────────────────────────────────────────────────────────\n";
}

void CacheManager::printStatistics() const {
    int total = hits_ + misses_;
    std::cout << "\n╔══════════════════════════════════════════════════════════╗\n"
              << "║              CACHE STATISTICS                           ║\n"
              << "╠══════════════════════════════════════════════════════════╣\n"
              << "║  Total Accesses : " << std::setw(6) << total         << "                                 ║\n"
              << "║  Cache Hits     : " << std::setw(6) << hits_         << "                                 ║\n"
              << "║  Cache Misses   : " << std::setw(6) << misses_        << "                                 ║\n"
              << "║  Hit Ratio      : " << std::setw(6) << std::fixed << std::setprecision(2)
              << getHitRatio() * 100.0 << " %"                           << "                              ║\n"
              << "║  Items in Cache : " << std::setw(6) << cache_.size() << "                                 ║\n"
              << "║  Used / Capacity: " << std::setw(6) << std::fixed << std::setprecision(2)
              << usedKB_ << " / " << capacityKB_ << " KB"               << "                        ║\n"
              << "║  Total Evictions: " << std::setw(6) << evictLog_.size() << "                                 ║\n"
              << "╚══════════════════════════════════════════════════════════╝\n";
}

void CacheManager::printEvictedLog() const {
    std::cout << "\n  Eviction History (" << evictLog_.size() << " items):\n";
    if (evictLog_.empty()) {
        std::cout << "    (none)\n";
        return;
    }
    for (size_t i = 0; i < evictLog_.size(); ++i)
        std::cout << "    " << (i + 1) << ". \"" << evictLog_[i] << "\"\n";
}
