#include "sol.hpp"
#include <vector>
#include <iostream>
#include <map>
#include <queue>
#include <tuple>
#include <functional>
#include <algorithm>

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

std::map<std::pair<int, int>, long long> bfs_compute_cost_shelter_walk(const std::vector<std::string>& map, const std::pair<int, int>& start)
{
    std::map<std::pair<int, int>, long long> cost_map;
    
    std::map<std::pair<int, int>, long long> shelter_cost_map;
    
    std::queue<std::pair<int, int>> q;
    q.push(start);
    cost_map[start] = 0;
    shelter_cost_map[start] = 0;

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
                    
                    if (map[ny][nx] == 'S')
                        shelter_cost_map[{nx, ny}] = current_cost + 1;
                    q.push({nx, ny});
                }
                

            }
        }
    }
    
    return shelter_cost_map;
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


RobotToShelters get_robot_to_shelters_pairing_normal_costs(const std::vector<std::string>& map)
{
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
    
    return robot_to_shelters;
}

long long get_pairing_cost(const std::vector<std::string>& map)
{
    // Implement the logic to calculate the pairing cost between shelters and robots
    RobotToShelters robot_to_shelters = get_robot_to_shelters_pairing_normal_costs(map);
    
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

std::map<std::pair<int, int>, std::map<std::pair<int, int>, long long>> precompute_costs(const std::vector<std::string>& map)
{
    std::map<std::pair<int, int>, std::map<std::pair<int, int>, long long>> precomputed;
    for (int y = 0; y < map.size(); y++)
    {
        for (int x = 0; x < map[0].size(); x++)
        {
            if (map[y][x] != '#')
            {
                auto shelter_pos = std::make_pair(x, y);
                precomputed[shelter_pos] = bfs_compute_cost_shelter_walk(map, shelter_pos);
            }
        }
    }
    return precomputed;
}

long long dp_cost_compute(const std::vector<std::string>& map, const std::vector<std::pair<int, int>>& robots_positions, 
    const std::vector<std::pair<int, int>>& shelter_positions, 
    const std::map<std::pair<int, int>, std::map<std::pair<int, int>, long long>>& normal_walk_costs)
{
    // need a priority queue instead and to precompute the normal non-broadcast paths
    
    std::map<std::vector<std::pair<int, int>>, long long> cost;
    
    using State = std::vector<std::pair<int, int>>;

    // precompute the cost to each shelter, take the maximum distance need left

    // Admissible heuristic: one broadcast moves each robot at most one step,
    // so we need at least as many moves as the farthest robot's distance.
    const auto heuristic = [&](const State& positions) {
        long long best = 0;
    
        for (std::size_t i = 0; i < shelter_positions.size(); ++i)
        {
            const auto from = normal_walk_costs.find(positions[i]);
            if (from == normal_walk_costs.end())
                return LONG_MAX;
    
            const auto to = from->second.find(shelter_positions[i]);
            if (to == from->second.end())
                return LONG_MAX;
    
            best = std::max(best, to->second);
        }
    
        return best;
    };
    
    // cost of reaching the current state + heuristic on reaching the end state
    // (f = g + h, g, state), min-heap on f
    using Entry = std::tuple<long long, long long, State>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> q;

    q.push({heuristic(robots_positions), 0, robots_positions});
    cost[robots_positions] = 0;
    
    while (!q.empty())
    {
        auto [f, g, current] = q.top();
        q.pop();
        
        if (g > cost[current])
            continue;
        
        if (current == shelter_positions)
            return g;
        
        for (const auto& [dx, dy] : directions)
        {
            std::vector<std::pair<int, int>> next = current;
            
            for (int i = 0; i < current.size(); i++)
            {
                auto target = current[i];
                target.first += dx;
                target.second += dy;
                if (is_valid_map_position(map, target.first, target.second))
                {
                    if (map[target.second][target.first] != '#')
                    {
                        next[i] = target;
                    }
                    else 
                    {
                        // no action needed, the robot stays in its current position
                    }
                }
            }
            
            if (next == current)
                continue;
            
            long long h = heuristic(next);
            if (h == LONG_MAX)
                continue;
            
            auto it = cost.find(next);
            if (it == cost.end() || it->second > g + 1)
            {
                cost[next] = g + 1;
                q.push({g + 1 + h, g + 1, next});
            }
        }
    }
    
    return LONG_MAX;
}

long long backtrack_pair_cycle(const std::vector<std::string>& map, RobotToShelters& robot_to_shelters, 
    std::map<std::pair<int, int>, bool> used_shelters, RobotToShelters::const_iterator index_robots, 
    std::vector<std::pair<int, int>> target_shelters, 
    std::map<std::pair<int, int>, std::map<std::pair<int, int>, long long>>& normal_walk_costs)
{
    if (index_robots == robot_to_shelters.end())
    {
        auto robots = std::vector<std::pair<int, int>>();
        for (const auto& [robot_pos, _] : robot_to_shelters)
        {
            robots.push_back(robot_pos);
        }
        return dp_cost_compute(map, robots, target_shelters, normal_walk_costs);
    }
    
    long long result = LONG_MAX;
    
    for (const auto& [shelter_pos, _] : index_robots->second)
    {
        if (!used_shelters[shelter_pos])
        {
            used_shelters[shelter_pos] = true;
            auto next_index = std::next(index_robots);
            target_shelters.push_back(shelter_pos);
            long long branch_result = backtrack_pair_cycle(map, robot_to_shelters, used_shelters, next_index, target_shelters, normal_walk_costs);
            target_shelters.pop_back();
            result = std::min(result, branch_result);
            used_shelters[shelter_pos] = false;
            
        }
    }
    
    return result;
}



long long get_pairing_cost_broadcast(const std::vector<std::string>& map)
{
    RobotToShelters robot_to_shelters = get_robot_to_shelters_pairing_normal_costs(map);
    
    auto normal_walk_costs = precompute_costs(map);
    
    return backtrack_pair_cycle(map, robot_to_shelters, {}, robot_to_shelters.begin(), {}, normal_walk_costs);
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
    
    rez = 1;
    for (const auto& map : maps)
    {
        long long cost = get_pairing_cost_broadcast(map);
        std::cout << "Cost for current map: " << cost << std::endl;
        rez *= cost;
    }
    std::cout << "Part 2: " << rez << std::endl;
}
