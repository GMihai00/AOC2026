#include "sol.hpp"
#include <string>
#include <sstream>
#include <algorithm>
#include <iostream>
#include <list>


void parse_input(std::ifstream& input, std::string& seed, long long& password_start, long long& password_length)
{
    std::string line;
    
    std::getline(input, line);
    auto separator = line.find(':');
    seed = line.substr(separator + 2, line.size() - separator - 2);
    
    std::getline(input, line);
    separator = line.find(':');
    password_start = std::stoll(line.substr(separator + 2, line.size() - separator - 2));
    
    std::getline(input, line);
    separator = line.find(':');
    password_length = std::stoll(line.substr(separator + 2, line.size() - separator - 2));
}

std::string generate_password(const std::string& seed, long long password_start, long long password_length)
{
    std::list<char> temp_seed;
    temp_seed.insert(temp_seed.end(), seed.begin(), seed.end());
    
    long long poz = 1;
    long long size = seed.size();
    
    while(size < password_start + password_length)
    {
        auto it = temp_seed.begin();
        std::list<char> append_data;
        for(long long i = 0; i < poz; ++i, ++it)
            append_data.push_back(*it);
        append_data.reverse();
        temp_seed.insert(temp_seed.end(), append_data.begin(), append_data.end());
        
        // strip away unneeded chars from the left
        temp_seed.pop_front();
        size += poz;
        poz++;
    }

    auto it = temp_seed.begin();
    std::advance(it, password_start - 1 - (poz - 1));
    std::string result;
    for(long long i = 0; i < password_length && it != temp_seed.end(); ++i, ++it)
        result.push_back(*it);
    return result;
}

void solve(std::ifstream& input)
{
    std::string seed;
    long long password_start;
    long long password_length;
    parse_input(input, seed, password_start, password_length);
    
    auto password = generate_password(seed, password_start, password_length);
    std::cout << "Part 1: " << password << std::endl;
        
    // heap data way too big, need to find recursive pattern
    // password = generate_password(seed, password_start + 1e14, password_length);
    // std::cout << "Part 2: " << password << std::endl;
    
    
}
