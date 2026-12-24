#pragma once
#include "car.h"
#include <algorithm>

// One car with its "deal score" (lower score = better deal)
struct DealEntry {
    double score = 0;
    int id = 0;
    bool operator<(const DealEntry& o) const {
        return score < o.score || (score == o.score && id < o.id);
    }
};

// Price divided by how much "life" the car has left.
// Life shrinks with age (15-year life) and mileage (300,000 km life).
// So an old, high-mileage car must be much cheaper to count as a good deal.
inline double dealScore(const Car& c, int currentYear) {
    double age = std::max(0, currentYear - c.year);
    double lifeLeft = std::max(0.05, 1.0 - age / 15.0);
    double kmLeft = std::max(0.05, 1.0 - c.km / 300000.0);
    return c.price / (lifeLeft * kmLeft);
}
