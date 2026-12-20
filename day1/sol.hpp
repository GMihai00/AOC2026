#ifndef DAY1_SOL_HPP
#define DAY1_SOL_HPP

#include "solver.h"

#include <utility>

struct CompareByNumber {
    bool operator()(const std::pair<long long, long long>& a, const std::pair<long long, long long>& b) const {
        return a.second < b.second;
        // for Point B 
        // return a.second > b.second;
    }
};

#endif // DAY1_SOL_HPP