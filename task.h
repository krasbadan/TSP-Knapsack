#pragma once
#include "solution.h"
#include <string>
#include <random>

std::random_device rd;

class Task {
public:
    std::mt19937 rng{rd()};

    virtual ~Task() {}
    virtual void load(const std::string& filename) = 0;
    virtual double f(const Solution& x) const = 0;
    virtual Solution random() = 0;
    virtual bool findBestNeighbor(const Solution& x, Solution& best) = 0;
};