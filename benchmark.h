#pragma once
#include "avl.h"
#include "car.h"
#include "hashtable.h"
#include "sort.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

// Builds n random cars (separate from your real data) and times the structures
// against the simple approach. Returns the results as JSON.
namespace bench_detail {

template <typename F>
double timeMs(F work) {
    auto t0 = std::chrono::steady_clock::now();
    work();
    auto t1 = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

inline std::string num(double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.3f", v);
    return buf;
}

inline std::string yesNo(bool b) { return b ? "true" : "false"; }

}  // namespace bench_detail

inline std::string runBenchmark(int n) {
    using namespace bench_detail;
    std::mt19937 rng(2026);                      // fixed seed: same data every run

    std::vector<Car> cars(n);
    for (int i = 0; i < n; i++) {
        cars[i].id = i + 1;
        cars[i].price = 500000 + static_cast<long long>(rng() % 19500) * 1000;
        cars[i].year = 2005 + static_cast<int>(rng() % 21);
        cars[i].km = static_cast<int>(rng() % 250000);
    }

    // ---- 1. sorting n cars by price ----
    std::vector<const Car*> base;
    for (const Car& c : cars) base.push_back(&c);
    auto less = [](const Car* a, const Car* b) {
        return a->price != b->price ? a->price < b->price : a->id < b->id;
    };
    std::vector<const Car*> m = base, q = base, ins = base;
    double tMerge = timeMs([&] { mergeSort(m, less); });
    double tQuick = timeMs([&] { quickSort(q, less); });
    double tIns = timeMs([&] { insertionSort(ins, less); });
    bool sortOk = (m == q) && (m == ins);

    // ---- 2. finding cars by id: hash table vs scanning the list ----
    HashTable ht;
    for (const Car& c : cars) ht.insert(c);
    int lookups = std::min(n, 2000);
    std::vector<int> targets(lookups);
    for (int& t : targets) t = 1 + static_cast<int>(rng() % n);
    long long sumHash = 0, sumLinear = 0;
    double tHash = timeMs([&] {
        for (int id : targets) {
            const Car* c = ht.find(id);
            if (c) sumHash += c->price;
        }
    });
    double tLinear = timeMs([&] {
        for (int id : targets)
            for (const Car& c : cars)
                if (c.id == id) { sumLinear += c.price; break; }
    });

    // ---- 3. price range queries: AVL tree vs scanning the list ----
    AVLTree tree;
    for (const Car& c : cars) tree.insert(c.price, c.id);
    const int queries = 200;
    const long long window = 500000;             // each query asks for a Rs 500,000 price window
    std::vector<long long> los(queries);
    for (long long& lo : los) lo = 500000 + static_cast<long long>(rng() % 19000) * 1000;
    size_t hitsTree = 0, hitsLinear = 0;
    double tTree = timeMs([&] {
        for (long long lo : los) hitsTree += tree.rangeIds(lo, lo + window).size();
    });
    double tScan = timeMs([&] {
        for (long long lo : los)
            for (const Car& c : cars)
                if (c.price >= lo && c.price <= lo + window) hitsLinear++;
    });

    std::string j = "{\"n\":" + std::to_string(n);
    j += ",\"sort\":{\"merge\":" + num(tMerge) + ",\"quick\":" + num(tQuick) +
         ",\"insertion\":" + num(tIns) + ",\"match\":" + yesNo(sortOk) + "}";
    j += ",\"lookup\":{\"count\":" + std::to_string(lookups) + ",\"hash\":" + num(tHash) +
         ",\"linear\":" + num(tLinear) + ",\"match\":" + yesNo(sumHash == sumLinear) + "}";
    j += ",\"range\":{\"queries\":" + std::to_string(queries) + ",\"avl\":" + num(tTree) +
         ",\"linear\":" + num(tScan) + ",\"match\":" + yesNo(hitsTree == hitsLinear) + "}}";
    return j;
}
