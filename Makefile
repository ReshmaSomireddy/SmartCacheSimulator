/**
 * @file main.cpp
 * @brief Smart Cache Management Simulator — Entry Point
 *
 * Three simulation scenarios are run in sequence:
 *  1. Manual insertion & access demo (explains greedy eviction visually).
 *  2. Access-sequence simulation with auto-insert (shows hit/miss tracking).
 *  3. Stress scenario with many items & limited capacity.
 */

#include "DataItem.h"
#include "CacheManager.h"

#include <iostream>
#include <vector>
#include <string>

// ── Helpers ───────────────────────────────────────────────────────────────────

static void printBanner(const std::string& title) {
    std::string bar(60, '=');
    std::cout << "\n" << bar << "\n"
              << "  " << title << "\n"
              << bar << "\n";
}

// ── Scenario 1: Manual Demo ───────────────────────────────────────────────────

void scenario1() {
    printBanner("SCENARIO 1 — Manual Insertion & Greedy Eviction Demo");

    // Cache capacity: 30 KB, alpha=0.7 (frequency-heavy)
    CacheManager cache(30.0, 0.7);

    std::cout << "\n--- Inserting initial items ---\n";
    // DataItem(key, value, sizeKB, initialFrequency)
    cache.insert(DataItem("config",    "app_config_v2",  4.0,  5));
    cache.insert(DataItem("user:1001", "Alice",          3.0,  8));
    cache.insert(DataItem("user:1002", "Bob",            3.0,  2));
    cache.insert(DataItem("session:A", "tok_abc",        5.0,  3));
    cache.insert(DataItem("image:bg",  "bg_png_data",    8.0,  1));
    cache.insert(DataItem("css:main",  "styles_v3",      6.0,  6));
    cache.printState();

    std::cout << "\n--- Simulating repeated accesses to boost frequency ---\n";
    for (int i = 0; i < 5; ++i) cache.access("user:1001");
    for (int i = 0; i < 3; ++i) cache.access("config");
    cache.access("image:bg");   // infrequent — low utility
    cache.printState();

    std::cout << "\n--- Inserting a large item that forces eviction ---\n";
    // This should evict low-utility items (image:bg, user:1002) first.
    cache.insert(DataItem("dataset:X", "large_dataset", 12.0, 1));
    cache.printState();

    cache.printStatistics();
    cache.printEvictedLog();
}

// ── Scenario 2: Access-Sequence Simulation ────────────────────────────────────

void scenario2() {
    printBanner("SCENARIO 2 — Access Sequence Simulation (Hit/Miss Tracking)");

    CacheManager cache(25.0, 0.6);

    // Pre-load a few items.
    std::cout << "\n--- Pre-loading cache ---\n";
    cache.insert(DataItem("page:/home",    "html_home",    4.0, 3));
    cache.insert(DataItem("page:/about",   "html_about",   3.5, 1));
    cache.insert(DataItem("api:/users",    "json_users",   2.0, 6));
    cache.insert(DataItem("api:/products", "json_products",5.0, 4));

    // Access sequence (mix of hits and misses).
    std::vector<std::string> sequence = {
        "page:/home",       // HIT
        "api:/users",       // HIT
        "page:/contact",    // MISS → auto-insert
        "api:/orders",      // MISS → auto-insert
        "page:/home",       // HIT
        "page:/home",       // HIT
        "api:/users",       // HIT
        "page:/about",      // HIT
        "api:/orders",      // HIT (just inserted)
        "page:/contact",    // HIT
        "img:/logo.png",    // MISS → auto-insert (may trigger eviction)
        "api:/users",       // HIT
        "page:/home",       // HIT
        "api:/analytics",   // MISS → auto-insert
        "page:/home",       // HIT
    };

    std::cout << "\n--- Running access sequence (" << sequence.size() << " ops) ---\n";
    cache.simulateAccessSequence(sequence, /*autoInsert=*/true);

    cache.printStatistics();
    cache.printEvictedLog();
}

// ── Scenario 3: Stress Test ───────────────────────────────────────────────────

void scenario3() {
    printBanner("SCENARIO 3 — Stress Test (Many Items, Tight Capacity)");

    CacheManager cache(20.0, 0.5);   // balanced alpha

    std::cout << "\n--- Inserting 15 items into 20 KB cache ---\n";

    std::vector<std::tuple<std::string, std::string, double, int>> items = {
        {"k1",  "v1",  2.0,  9},
        {"k2",  "v2",  1.5,  7},
        {"k3",  "v3",  4.0,  1},
        {"k4",  "v4",  3.0,  5},
        {"k5",  "v5",  1.0, 10},
        {"k6",  "v6",  2.5,  2},
        {"k7",  "v7",  3.5,  8},
        {"k8",  "v8",  1.0,  4},
        {"k9",  "v9",  5.0,  1},
        {"k10", "v10", 2.0,  6},
        {"k11", "v11", 1.5,  3},
        {"k12", "v12", 2.0,  7},
        {"k13", "v13", 3.0,  2},
        {"k14", "v14", 1.0,  9},
        {"k15", "v15", 2.0,  5},
    };

    for (const auto& [key, val, sz, freq] : items)
        cache.insert(DataItem(key, val, sz, freq));

    cache.printState();

    std::cout << "\n--- Performing 20 random accesses ---\n";
    std::vector<std::string> accSeq = {
        "k1","k5","k14","k2","k7","k12","k3","k5","k1","k14",
        "k7","k2","k99","k5","k1","k14","k88","k7","k5","k1"
    };
    cache.simulateAccessSequence(accSeq, /*autoInsert=*/false);

    cache.printStatistics();
    cache.printEvictedLog();
}

// ── Main ──────────────────────────────────────────────────────────────────────

int main() {
    std::cout << "\n";
    std::cout << "╔══════════════════════════════════════════════════════════╗\n";
    std::cout << "║       SMART CACHE MANAGEMENT SIMULATOR v1.0             ║\n";
    std::cout << "║  Greedy Algorithm  |  Frequency-Recency Hybrid Utility  ║\n";
    std::cout << "╚══════════════════════════════════════════════════════════╝\n";

    try {
        scenario1();
        scenario2();
        scenario3();
    } catch (const std::exception& ex) {
        std::cerr << "\n[ERROR] " << ex.what() << "\n";
        return 1;
    }

    std::cout << "\n╔══════════════════════════════════════════════════════════╗\n";
    std::cout << "║            Simulation Complete.                         ║\n";
    std::cout << "╚══════════════════════════════════════════════════════════╝\n";

    return 0;
}
