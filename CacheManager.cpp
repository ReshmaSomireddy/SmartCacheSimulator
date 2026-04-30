#pragma once
#ifndef DATAITEM_H
#define DATAITEM_H

#include <string>
#include <chrono>
#include <ctime>

/**
 * @class DataItem
 * @brief Represents a single cacheable data item.
 *
 * Each item tracks its key, value, size (KB), access frequency,
 * and the last time it was accessed (Unix timestamp).
 * The "utility" score drives the greedy eviction decision:
 *
 *   utility = (alpha * frequency) / size  +  (1 - alpha) * recency_factor
 *
 * where recency_factor decays as the item ages.
 * Higher utility  =>  item is more worth keeping in cache.
 */
class DataItem {
public:
    // ── Construction ────────────────────────────────────────────────────────
    DataItem(const std::string& key,
             const std::string& value,
             double             sizekb,
             int                initialFrequency = 1);

    // ── Accessors ───────────────────────────────────────────────────────────
    const std::string& getKey()           const { return key_;           }
    const std::string& getValue()         const { return value_;         }
    double             getSizeKB()        const { return sizeKB_;        }
    int                getFrequency()     const { return frequency_;     }
    std::time_t        getLastAccess()    const { return lastAccess_;    }

    // ── Mutators ─────────────────────────────────────────────────────────────
    void incrementFrequency();
    void touch();                       ///< Update last-access timestamp.
    void setValue(const std::string& v) { value_ = v; }

    // ── Priority / Utility ───────────────────────────────────────────────────
    /**
     * @brief Compute the greedy utility score.
     *
     * @param alpha  Weight [0,1] for frequency vs. recency (default 0.6).
     * @param now    Reference timestamp (defaults to current time).
     * @return       Utility score — higher means "keep this item".
     */
    double computeUtility(double alpha = 0.6,
                          std::time_t now = std::time(nullptr)) const;

    // ── Display ──────────────────────────────────────────────────────────────
    void print() const;

private:
    std::string key_;
    std::string value_;
    double      sizeKB_;
    int         frequency_;
    std::time_t lastAccess_;
};

#endif // DATAITEM_H
