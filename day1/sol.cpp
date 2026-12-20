#include "sol.hpp"
#include <iostream>
#include <map>

#include <queue>


void solve(std::ifstream& input)
{
    long long nr = 0;
    
    std::map<long long, long long> counts;
    while (input >> nr)
    {
        counts[nr]++;
    }
    
    std::priority_queue<std::pair<long long, long long>, std::vector<std::pair<long long, long long>>, CompareByNumber> pq;
    for (const auto& [num, count] : counts)
    {
        pq.push({num, count});
    }
    
    long long total = 1;
    for (int i = 0; i < 3 && !pq.empty(); ++i)
    {
        const auto& [num, count] = pq.top();
        std::cout << num << " appears " << count << " times\n";
        total *= num;
        pq.pop();
    }
    
    std::cout << total;
}