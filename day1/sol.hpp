#ifndef DAY1_SOL_HPP
#define DAY1_SOL_HPP

#include <fstream>

struct CompareByNumber {
    bool operator()(const std::pair<long long, long long>& a, const std::pair<long long, long long>& b) const {
        return a.second < b.second;
        // for Point B 
        // return a.second > b.second;
    }
};

extern "C" void solve(std::ifstream &input);

#endif // DAY1_SOL_HPP