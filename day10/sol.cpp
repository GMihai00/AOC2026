#include "sol.hpp"
#include <vector>
#include <iostream>
#include <map>
#include <queue>

const std::vector<std::pair<int, int>> directions = {
    {0, 1},
    {1, 0},
    {0, -1},
    {-1, 0}
};

// from a given shelter S location see what robots @ I can reach
// do a BFS to get the shortest path
// after you get  the results, just pair the shelter with the reachable robots so that there is a 1 to 1 mapping


bool is_valid_map_position(const std::vector<std::string>& map, int x, int y)
{
    return x >= 0 && x < map[0].size() && y >= 0 && y < map.size();
}

std::map<std::pair<int, int>, long long> bfs_compute_cost(const std::vector<std::string>& map, const std::pair<int, int>& shelter)
{
    std::map<std::pair<int, int>, long long> cost_map;
    // TO DO
    // Implement the BFS logic to compute the cost from the shelter to each reachable robot
    
    std::queue<std::pair<int, int>> q;
    q.push(shelter);
    cost_map[shelter] = 0;

    while (!q.empty())
    {
        auto [x, y] = q.front();
        q.pop();
        long long current_cost = cost_map[{x, y}];

        for (const auto& [dx, dy] : directions)
        {
            int nx = x + dx;
            int ny = y + dy;
            if (is_valid_map_position(map, nx, ny))
            {
                if (map[ny][nx] != '#' && cost_map.find({nx, ny}) == cost_map.end())
                {
                    cost_map[{nx, ny}] = current_cost + 1;
                    q.push({nx, ny});
                }

            }
        }
    }
    
    return cost_map;
}

std::vector<std::pair<std::pair<int, int>, long long>> get_reachable_robots(const std::vector<std::string>& map, const std::pair<int, int>& shelter)
{
    std::vector<std::pair<std::pair<int, int>, long long>> reachable;
    
    auto cost_map = bfs_compute_cost(map, shelter);
    for (const auto& [pos, cost] : cost_map)
    {
        if (map[pos.second][pos.first] == '@')
        {
            reachable.push_back({pos, cost});
        }
    }

    return reachable;
}

using RobotToShelters = std::map<
    std::pair<int, int>,
    std::vector<std::pair<std::pair<int, int>, long long>>>;
    
const long long LONG_MAX = 1e18;

long long backtrack_pair(const std::vector<std::string>& map, RobotToShelters& robot_to_shelters, std::map<std::pair<int, int>, bool> used_shelters, RobotToShelters::const_iterator index_robots, long long current_cost = 0)
{
    if (index_robots == robot_to_shelters.end())
    {
        return current_cost;
    }
    
    long long result = LONG_MAX;
    
    for (const auto& [shelter_pos, cost] : index_robots->second)
    {
        if (!used_shelters[shelter_pos])
        {
            used_shelters[shelter_pos] = true;
            auto next_index = std::next(index_robots);
            long long branch_result = backtrack_pair(map, robot_to_shelters, used_shelters, next_index, current_cost + cost);
            result = std::min(result, branch_result);
            used_shelters[shelter_pos] = false;
            
        }
    }
    
    return result;
}

long long get_pairing_cost(const std::vector<std::string>& map)
{
    // Implement the logic to calculate the pairing cost between shelters and robots
    RobotToShelters robot_to_shelters;
    
    for (int y = 0; y < map.size(); y++)
    {
        for (int x = 0; x < map[0].size(); x++)
        {
            if (map[y][x] == 'S')
            {
                auto reachable = get_reachable_robots(map, {x, y});
                for (const auto& [robot_pos, cost] : reachable)
                {
                    robot_to_shelters[robot_pos].push_back({{x, y}, cost});
                }
            }
        }
    }
    
    // determine what robots to pair with what shelter to get a one to one mapping
    return backtrack_pair(map, robot_to_shelters, {}, robot_to_shelters.begin(), 0);
}

void parse_maps(std::ifstream& input, std::vector<std::vector<std::string>>& maps)
{
    std::string line;
    
    while (std::getline(input, line))
    {
        std::vector<std::string> map;
        while (!line.empty())
        {
            map.push_back(line);
            if (!std::getline(input, line))
                break;
        }
        maps.push_back(map);
    }

}

void solve(std::ifstream& input)
{
    std::vector<std::vector<std::string>> maps;
    parse_maps(input, maps);
    long long rez = 1;
    for (const auto& map : maps)
    {
        long long cost = get_pairing_cost(map);
        // std::cout << "Cost for current map: " << cost << std::endl;
        rez *= cost;
    }
    std::cout << "Part 1: " << rez << std::endl;
}
