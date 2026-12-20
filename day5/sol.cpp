#include "sol.hpp"

#include <charconv>
#include <functional>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>
#include <set>
#include <algorithm>
#include <stdexcept>

void A(long long& nr, short v)
{
    nr = nr * 10 + v;
}

void AStar(long long&nr, short v)
{
    nr = nr * v;
}

void DivA(long long& nr, short v)
{
    nr = nr / v;
}

void AToB(long long& nr, short a, short b)
{
    long long sum = 0;
    long long pow = 1;
    
    do
    {
        int val = nr % 10;
        val = val == a ? b : val;
        sum += val * pow;
        nr /= 10;
        pow *= 10;
    } while (nr != 0);
    
    nr = sum;
}

void oct(long long& nr)
{
    long long sum = 0;
    long long pow = 1;
    while(nr != 0)
    {
        int val = nr % 8;
        sum += val * pow;
        nr /= 8;
        pow *= 10;
    }
    nr = sum;
}

void bksp(long long& nr)
{
    nr /= 10;
}


using Operation = std::function<void(long long&)>;

bool is_digit(char c)
{
    return c >= '0' && c <= '9';
}

std::optional<Operation> parse_op(std::string_view token)
{
    if (token.size() < 3 || token.front() != '[' || token.back() != ']')
    {
        return std::nullopt;
    }

    const auto op = token.substr(1, token.size() - 2);
    if (op == "bksp")
    {
        return bksp;
    }
    if (op == "oct")
    {
        return oct;
    }

    if (op.size() == 1 && is_digit(op[0]))
    {
        const short digit = op[0] - '0';
        return [digit](long long& nr) { A(nr, digit); };
    }
    if (op.size() == 4 && is_digit(op[0]) && op.substr(1, 2) == "->" && is_digit(op[3]))
    {
        const short from = op[0] - '0';
        const short to = op[3] - '0';
        return [from, to](long long& nr) { AToB(nr, from, to); };
    }

    if (op.front() == '*' || op.front() == '/')
    {
        short operand = 0;
        const auto end = op.data() + op.size();
        const auto [ptr, error] = std::from_chars(op.data() + 1, end, operand);
        if (error == std::errc{} && ptr == end)
        {
            if (op.front() == '*')
            {
                return [operand](long long& nr) { AStar(nr, operand); };
            }
            if (operand != 0)
            {
                return [operand](long long& nr) { DivA(nr, operand); };
            }
        }
    }

    throw std::runtime_error("Unknown operation: " + std::string(token));
}

void backtrack(const std::vector<Operation>& ops, long long nr, std::set<long long>& results, short nr_ops_used = 0)
{        
    results.insert(nr);
    if (nr_ops_used == 3)
    {
        return;
    }
    
    for (int i = 0; i < ops.size(); i++)
    {
        auto op = ops[i];
        auto nr_copy = nr;
        op(nr_copy);
        backtrack(ops, nr_copy, results, nr_ops_used + 1);
    }
}

void backtrack_part2(const std::vector<Operation>& ops, long long nr, std::set<long long>& results)
{        
    results.insert(nr);
    
    for (int i = 0; i < ops.size(); i++)
    {
        auto op = ops[i];
        auto nr_copy = nr;
        op(nr_copy);
        if (nr_copy / 10000 != 0 || results.find(nr_copy) != results.end())
        {
            continue;
        }
        
        backtrack_part2(ops, nr_copy, results);
    }
}


void solve(std::ifstream& input)
{
    std::vector<Operation> ops;
    for (std::string token; input >> token;)
    {
        auto op = parse_op(token);
        if (!op)
        {
            std::cerr << "Invalid Day 5 operation: " << token << '\n';
            return;
        }
        ops.push_back(std::move(*op));
    }

    if (input.bad() || !input.eof())
    {
        std::cerr << "Could not read Day 5 operations.\n";
    }
    
    std::cout << "Parsed " << ops.size() << " operations.\n";
    
    std::set<long long> results;
    backtrack(ops, 0, results);
    
    long long sum = 0;
    std::for_each(results.begin(), results.end(), [&](long long result) { sum += result; });
    std::cout << "Part 1: " << sum << '\n';
    
    std::set<long long> results2;
    backtrack_part2(ops, 0, results2);
    
    long long sum2 = 0;
    std::for_each(results2.begin(), results2.end(), [&](long long result) { sum2 += result; });
    std::cout << "Part 2: " << sum2 << '\n';
    
}
