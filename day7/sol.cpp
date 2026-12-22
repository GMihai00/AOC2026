#include "sol.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <string>
#include <optional>
#include <map>
#include <regex>
#include <stdexcept>
#include <utility>
#include <iostream>
#include <limits>
#include <array>
#include <fstream>

class MapNode;
using Position = std::pair<long long, long long>;
using MapNodes = std::map<std::string, std::vector<std::shared_ptr<MapNode>>>;
using Wide = __int128;

static std::optional<Position> checked_position(Wide x, Wide y)
{
    const auto fits = [](Wide value)
    {
        return value >= std::numeric_limits<long long>::min() &&
               value <= std::numeric_limits<long long>::max();
    };
    if (!fits(x) || !fits(y))
        return std::nullopt;
    return Position{static_cast<long long>(x), static_cast<long long>(y)};
}

class Fraction
{
    Wide numerator = 0;
    Wide denominator = 1;

    static Wide gcd(Wide a, Wide b)
    {
        if (a < 0) a = -a;
        if (b < 0) b = -b;
        while (b != 0)
        {
            const Wide t = a % b;
            a = b;
            b = t;
        }
        return a;
    }

public:
    Fraction(Wide value = 0, Wide divisor = 1)
    {
        if (divisor == 0)
            throw std::runtime_error("Division by zero in linear solver");
        if (divisor < 0)
        {
            value = -value;
            divisor = -divisor;
        }
        const Wide common = gcd(value, divisor);
        numerator = common ? value / common : 0;
        denominator = common ? divisor / common : 1;
    }

    bool is_zero() const { return numerator == 0; }
    bool is_integer() const { return denominator == 1; }
    Wide value() const { return numerator; }

    friend Fraction operator+(const Fraction& a, const Fraction& b) { return {a.numerator * b.denominator + b.numerator * a.denominator, a.denominator * b.denominator}; }
    friend Fraction operator-(const Fraction& a, const Fraction& b) { return {a.numerator * b.denominator - b.numerator * a.denominator, a.denominator * b.denominator}; }
    friend Fraction operator*(const Fraction& a, const Fraction& b) { return {a.numerator * b.numerator, a.denominator * b.denominator}; }
    friend Fraction operator/(const Fraction& a, const Fraction& b) { return {a.numerator * b.denominator, a.denominator * b.numerator}; }
};

// Solves all map statements simultaneously, for positions that need several equations combined.
class LinearSystem
{
    using Row = std::map<std::string, Fraction>;
    using Rhs = std::array<Fraction, 2>;

    std::map<std::string, std::pair<Row, Rhs>> pivots;

    static void add_scaled(Row& row, const Row& other, const Fraction& factor)
    {
        for (const auto& [name, coefficient] : other)
        {
            const auto updated = row[name] - factor * coefficient;
            if (updated.is_zero())
                row.erase(name);
            else
                row[name] = updated;
        }
    }

public:
    void add_equation(const std::vector<std::pair<std::string, long long>>& terms, Position rhs_position)
    {
        Row row;
        for (const auto& [name, coefficient] : terms)
            row[name] = row[name] + Fraction(coefficient);
        for (auto it = row.begin(); it != row.end();)
            it = it->second.is_zero() ? row.erase(it) : std::next(it);
        Rhs rhs{Fraction(rhs_position.first), Fraction(rhs_position.second)};

        for (auto it = row.begin(); it != row.end();)
        {
            const auto pivot = pivots.find(it->first);
            if (pivot == pivots.end())
            {
                ++it;
                continue;
            }
            const auto factor = it->second;
            row.erase(it);
            add_scaled(row, pivot->second.first, factor);
            for (int axis = 0; axis < 2; ++axis)
                rhs[axis] = rhs[axis] - factor * pivot->second.second[axis];
            it = row.begin();
        }

        if (row.empty())
        {
            if (!rhs[0].is_zero() || !rhs[1].is_zero())
                throw std::runtime_error("Map statements are inconsistent");
            return;
        }

        const auto name = row.begin()->first;
        const auto scale = row.begin()->second;
        row.erase(row.begin());
        for (auto& entry : row)
            entry.second = entry.second / scale;
        for (auto& value : rhs)
            value = value / scale;

        for (auto& entry : pivots)
        {
            auto& [pivot_row, pivot_rhs] = entry.second;
            const auto found = pivot_row.find(name);
            if (found == pivot_row.end())
                continue;
            const auto factor = found->second;
            pivot_row.erase(found);
            add_scaled(pivot_row, row, factor);
            for (int axis = 0; axis < 2; ++axis)
                pivot_rhs[axis] = pivot_rhs[axis] - factor * rhs[axis];
        }
        pivots.emplace(name, std::make_pair(std::move(row), rhs));
    }

    std::optional<Position> position_of(const std::string& name) const
    {
        const auto pivot = pivots.find(name);
        if (pivot == pivots.end() || !pivot->second.first.empty())
            return std::nullopt;
        const auto& [x, y] = pivot->second.second;
        if (!x.is_integer() || !y.is_integer())
            return std::nullopt;
        return checked_position(x.value(), y.value());
    }
};

struct Relation
{
    using Transform = std::function<std::optional<Position>(const std::vector<Position>&)>;

    std::vector<std::shared_ptr<MapNode>> children;
    std::vector<std::string> children_names;
    Transform pos_relation;

    Relation(std::vector<std::string> children_names, Transform pos_relation)
        : children_names(std::move(children_names)), pos_relation(std::move(pos_relation))
    {
    }
};

class MapNode
{
private:
    std::string name;
    std::vector<Relation> relations;
    std::optional<std::pair<long long, long long>> position;
    bool computing_position = false;

public:
    explicit MapNode(const std::string& name)
        : name(name)
    {
    }

    void set_known_position(std::pair<long long, long long> coordinates)
    {
        if (!position)
            position = coordinates;
    }

    void add_relation(Relation relation)
    {
        relations.push_back(std::move(relation));
    }

    std::optional<Position> compute_position(const MapNodes& nodes)
    {
        if (position)
            return position;
        if (computing_position)
            return std::nullopt;

        computing_position = true;
        struct Reset
        {
            bool& active;
            ~Reset() { active = false; }
        } reset{computing_position};

        for (auto& relation : relations)
        {
            std::vector<std::shared_ptr<MapNode>> children;
            std::vector<Position> child_positions;
            for (const auto& child_name : relation.children_names)
            {
                const auto child = nodes.find(child_name);
                if (child == nodes.end() || child->second.empty())
                    break;
                const auto& child_node = child->second.front();
                const auto child_position = child_node->compute_position(nodes);
                if (!child_position)
                    break;
                children.push_back(child_node);
                child_positions.push_back(*child_position);
            }
            if (child_positions.size() != relation.children_names.size())
                continue;

            if (const auto candidate = relation.pos_relation(child_positions))
            {
                // Retain only successful dependencies so reverse links cannot form owning cycles.
                relation.children = std::move(children);
                position = *candidate;
                break;
            }
        }
        return position;
    }
    
    bool operator<(const MapNode& other) const
    {
        return this->name < other.name;
    }
};


void parse_input(std::ifstream& input, std::map<std::string, std::vector<std::shared_ptr<MapNode>>>& nodes, LinearSystem& system)
{
    static const std::regex absolute(R"(\s*(\S+)\s+is\s+at\s+([+-]?[0-9]+),([+-]?[0-9]+)\s*)");
    static const std::regex relative(R"(\s*(\S+)\s+is\s+([+-][0-9]+),([+-][0-9]+)\s+from\s+(\S+)\s*)");
    static const std::regex midpoint(R"(\s*(\S+)\s+is\s+between\s+(\S+)\s+and\s+(\S+)\s*)");

    std::map<std::string, std::shared_ptr<MapNode>> definitions;
    std::map<std::pair<std::string, std::string>, std::string> midpoint_endpoints;
    const auto get_or_create = [&definitions](const std::string& name) -> MapNode&
    {
        auto& node = definitions[name];
        if (!node)
            node = std::make_shared<MapNode>(name);
        return *node;
    };

    std::string line;
    std::size_t line_number = 0;
    while (std::getline(input, line))
    {
        ++line_number;
        if (line.find_first_not_of(" \t\r") == std::string::npos)
            continue;

        std::smatch match;
        const bool is_absolute = std::regex_match(line, match, absolute);
        if (is_absolute || std::regex_match(line, match, relative))
        {
            std::pair<long long, long long> coordinates;
            try
            {
                coordinates = {std::stoll(match[2].str()), std::stoll(match[3].str())};
            }
            catch (const std::out_of_range&)
            {
                throw std::runtime_error("Coordinates out of range on line " + std::to_string(line_number));
            }
            if (is_absolute)
            {
                get_or_create(match[1].str()).set_known_position(coordinates);
                system.add_equation({{match[1].str(), 1}}, coordinates);
            }
            else
            {
                const auto add_offset = [&](const std::string& target, const std::string& source, int direction)
                {
                    get_or_create(target).add_relation(Relation({source}, [coordinates, direction](const auto& positions)
                    {
                        return checked_position(positions[0].first + Wide{coordinates.first} * direction,
                                                positions[0].second + Wide{coordinates.second} * direction);
                    }));
                };
                add_offset(match[1].str(), match[4].str(), 1);
                add_offset(match[4].str(), match[1].str(), -1);
                system.add_equation({{match[1].str(), 1}, {match[4].str(), -1}}, coordinates);
            }
        }
        else if (std::regex_match(line, match, midpoint))
        {
            const auto middle = match[1].str();
            const auto first = match[2].str();
            const auto second = match[3].str();
            system.add_equation({{middle, 2}, {first, -1}, {second, -1}}, {0, 0});
            get_or_create(middle).add_relation(Relation({first, second}, [](const auto& positions)
            {
                const auto x = Wide{positions[0].first} + positions[1].first;
                const auto y = Wide{positions[0].second} + positions[1].second;
                if (x % 2 != 0 || y % 2 != 0)
                    return std::optional<Position>{};
                return checked_position(x / 2, y / 2);
            }));
            const auto endpoint = [](const auto& positions)
            {
                return checked_position(Wide{positions[0].first} * 2 - positions[1].first,
                                        Wide{positions[0].second} * 2 - positions[1].second);
            };
            get_or_create(first).add_relation(Relation({middle, second}, endpoint));
            get_or_create(second).add_relation(Relation({middle, first}, endpoint));

            const auto link_equal_endpoints = [&](const std::string& shared, const std::string& other)
            {
                const auto [entry, inserted] = midpoint_endpoints.try_emplace({middle, shared}, other);
                if (!inserted && entry->second != other)
                {
                    // Same midpoint and one shared endpoint imply the other endpoints coincide.
                    const auto same_position = [](const auto& positions) { return positions.front(); };
                    get_or_create(other).add_relation(Relation({entry->second}, same_position));
                    get_or_create(entry->second).add_relation(Relation({other}, same_position));
                }
            };
            link_equal_endpoints(first, second);
            link_equal_endpoints(second, first);
        }
        else
        {
            throw std::runtime_error("Invalid map definition on line " + std::to_string(line_number));
        }
    }
    if (!input.eof() || input.bad())
        throw std::runtime_error("Could not read map input");

    MapNodes parsed;
    for (auto& [name, node] : definitions)
        parsed[name].push_back(std::move(node));
    nodes = std::move(parsed);
}

std::optional<std::pair<long long, long long>> determine_target_position(std::map<std::string, std::vector<std::shared_ptr<MapNode>>>& nodes, const std::string& target)
{
    std::optional<std::pair<long long, long long>> result{std::nullopt};
    
    std::vector<int> positions_to_retry;
    
    for (int i = 0; i < nodes[target].size(); i++)
    {
        try
        {
            if (const auto position = nodes[target][i]->compute_position(nodes))
            {
                result = *position;
                break;
            }
            else
            {
                positions_to_retry.push_back(i);
            }
        }
        catch (const std::exception& e)
        {
            std::cerr << "Error processing node " << i << ": " << e.what() << std::endl;
        }
    }
    
    while (!result && !positions_to_retry.empty())
    {
        const int i = positions_to_retry.back();
        positions_to_retry.pop_back();
        try
        {
            if (const auto position = nodes[target][i]->compute_position(nodes))
            {
                result = *position;
                break;
            }
        }
        catch (const std::exception& e)
        {
            std::cerr << "Error processing node " << i << ": " << e.what() << std::endl;
        }
    }
    
    return result;
}


// Disclosure: LinearSystem solution for Part 2 was written by AI
void solve(std::ifstream& input)
{
    std::map<std::string, std::vector<std::shared_ptr<MapNode>>> nodes;
    LinearSystem system;
    parse_input(input, nodes, system);
    
    std::optional<std::pair<long long, long long>> result{std::nullopt};
    
    std::string target = "SHOVEL";
    
    result = determine_target_position(nodes, target);
    if (!result)
        result = system.position_of(target);
    
    if (result)
        std::cout << "Part 1: (" << result->first << ", " << result->second << ")" << std::endl;
    else
        std::cerr << "Failed to compute position for " << target << std::endl;
        
        
    target = "X";
    
    result = determine_target_position(nodes, target);
    if (!result)
        result = system.position_of(target);
    
    if (result)
        std::cout << "Part 2: (" << result->first << ", " << result->second << ")" << std::endl;
    else
        std::cerr << "Failed to compute position for " << target << std::endl;
}
