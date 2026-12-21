#include "sol.hpp"
#include <set>
#include <map>
#include <string>
#include <iostream>
#include <climits>
#include <vector>
#include <cmath>
#include <functional>
#include <queue>


void move_right(std::pair<long long, long long>& position)
{
    position.first += 1;
}

void move_left(std::pair<long long, long long>& position)
{
    position.first -= 1;
}

void move_up(std::pair<long long, long long>& position)
{
    position.second -= 1;
}

void move_down(std::pair<long long, long long>& position)
{
    position.second += 1;
}


void add_known_points( std::map<long long, std::pair<long long, long long>>& mapping)
{
    mapping[1] = {47, 30};
    mapping[2] = {29, 59};
    mapping[3] = {56, 35};
}

std::map<long long, std::set<long long>> read_connections(std::ifstream& input)
{
    std::map<long long, std::set<long long>> result;
    std::string line;

    while (std::getline(input, line)) {
        int split = line.find("-");
        long long a = std::stoll(line.substr(0, split));
        line = line.substr(split + 1);
        
        while(line.find(",") != std::string::npos) {
            int comma = line.find(",");
            long long c = std::stoll(line.substr(0, comma));
            result[a].insert(c);
            result[c].insert(a);
            line = line.substr(comma + 1);
        }
        
        long long b = std::stoll(line);
        result[a].insert(b);
        result[b].insert(a);
    }
    return result;
}

std::set<long long> find_all_edges(std::map<long long, std::set<long long>>& connections)
{   
    if (connections.size() == 1)
        return {connections.begin()->first};

    std::set<long long> edges;
    for (const auto& [key, neighbors] : connections) {
        if (neighbors.size() == 2) {
            edges.insert(key);
        }
    }
    if (edges.empty())
        throw std::runtime_error("No edge found");
    return edges;
}

long long edge_walk_find_center(std::map<long long, std::set<long long>>& connections)
{   
    std::set<long long> visited;

    std::set<long long> edges = find_all_edges(connections);
    while(visited.size() < connections.size() - 1) 
    {
        std::set<long long> new_edges;
        
        while(!edges.empty()) {
            long long current = *edges.begin();
            edges.erase(edges.begin());
            visited.insert(current);
            for (const auto& neighbor : connections[current]) {
                if (visited.find(neighbor) == visited.end()) {
                    new_edges.insert(neighbor);
                }
            }
        }
        
        edges = std::move(new_edges);
    }
    
    if (edges.size() != 1)
        throw std::runtime_error("No center found");

    long long current = *edges.begin();

    
    return current;
}

void determine_all_permutations(int size, std::map<short, bool> used, std::vector<std::vector<short>>& permutations, std::vector<short> current)
{
    if (current.size() == size) {
        permutations.push_back(current);
        return;
    }

    for (short i = 0; i < size; ++i) {
        if (!used[i]) {
            used[i] = true;
            current.push_back(i);
            determine_all_permutations(size, used, permutations, current);
            current.pop_back();
            used[i] = false;
        }
    }
}

bool has_neighbor_at_least_two_known_neighbors(long long node, std::map<long long, std::set<long long>>& connections, std::map<long long, std::vector<std::function<void(std::pair<long long, long long>&)>>>& reach_mappings)
{
    int count = 0;
    for (const auto& neighbor : connections[node]) {
        if (reach_mappings.find(neighbor) != reach_mappings.end()) {
            count++;
        }
    }
    return count >= 2;
}

void compute_position_for_node(long long node, std::map<long long, std::vector<std::function<void(std::pair<long long, long long>&)>>>& reach_mappings, std::map<long long, std::pair<long long, long long>>& mapping, long long center, bool& ok,
    const std::map<long long, std::pair<long long, long long>>& known_points, std::pair<long long, long long>& offset)
{
    auto poz = mapping[center];
    
    
    for (const auto& move : reach_mappings[node]) {
        move(poz);
    }
    
    if (const auto known = known_points.find(node); known != known_points.end())
    {
        const auto& [x, y] = known->second;
        const std::pair required_offset{x - poz.first, y - poz.second};
        if (offset.first == 0 && offset.second == 0)
        {
            offset = required_offset;
        }
        else if (offset != required_offset)
        {
            std::cerr << "Conflict at node " << node << ": expected (" << x << ", " << y
                      << "), got (" << poz.first + offset.first << ", " << poz.second + offset.second << ")" << std::endl;
            ok = false;
            return;
        }
    }
    mapping[node] = poz;
}

void determine_map_backtrack(std::map<long long, std::pair<long long, long long>>& mapping, long long center, std::map<long long, std::set<long long>>& connections)
{
    std::vector<std::function<void(std::pair<long long, long long>&)>> moves = {
        move_right,
        move_left,
        move_up,
        move_down
    };
    std::map<long long, std::pair<long long, long long>> known_points;
    add_known_points(known_points);
    auto map_backup = mapping;
    
    auto permutations = std::vector<std::vector<short>>{};
    determine_all_permutations(4, {}, permutations, {});

    
    std::queue<long long> queue_position;
    
    bool ok;
    for (const auto& permutation : permutations) 
    {
        int it = 0;
        ok = true;
        std::pair<long long, long long> offset{0, 0};
        std::map<long long, std::vector<std::function<void(std::pair<long long, long long>&)>>> reach_mappings;
        
        std::cout << "Adding center node " << center << std::endl;
        reach_mappings.insert({center, {}});
        compute_position_for_node(center, reach_mappings, mapping, center, ok, known_points, offset);
        
        std::vector<long long> last_ox_oy_perpendicular_points = {};
        
        // compute center neighbors positions based on the permutation of moves
        for (const auto& neighbor : connections[center]) {

            reach_mappings.insert({neighbor, {moves[permutation[it]]}});
            queue_position.push(neighbor);
            last_ox_oy_perpendicular_points.push_back(neighbor);
            it++;
            
            compute_position_for_node(neighbor, reach_mappings, mapping, center, ok, known_points, offset);
            
            if (ok == false)
                break;
        }
        
        std::cout << "Starting fan out computation for permutation: ";
        for (const auto& p : permutation) std::cout << p << " ";
        std::cout << std::endl;
        // fan out the computation of positions
        // TO DO: Fix this walk, right now it walks in the wrong manner
        
        while (ok == true && reach_mappings.size() != connections.size()) 
        {
            // based on the neighbors of the current postion, determine their location. 
            // if I have 2 neighboring edges I know the mapping of, I can compute the neighbor pos
            
            // in this situation we had a mini square already fitted, we can also assert by static reach_mappings is a perfect sqrt
            if (queue_position.empty())
            {
                std::cout << "Reached sub-square " << std::sqrt(reach_mappings.size()) << std::endl;
                std::cout << "Expanding sub-square" << std::endl;
                
                if (std::sqrt(reach_mappings.size()) != static_cast<long long>(std::sqrt(reach_mappings.size())))
                {
                    throw std::runtime_error("Reach mappings size is not a perfect square. Hypotesis failed.");
                }
                
                std::vector<long long> new_ox_oy_perpendicular_points = {};
                
                for (const auto& point : last_ox_oy_perpendicular_points)
                {
                    for (const auto& neighbor_of_point : connections[point])
                    {
                        if (reach_mappings.find(neighbor_of_point) == reach_mappings.end())
                        {
                            // reach lists are relative to the center, so extend the axis path by one step
                            auto reach_list = reach_mappings[point];
                            reach_list.push_back(reach_list.front());
                            reach_mappings.insert({neighbor_of_point, reach_list});
                            compute_position_for_node(neighbor_of_point, reach_mappings, mapping, center, ok, known_points, offset);
                            if (ok == false)
                                break;
                            new_ox_oy_perpendicular_points.push_back(neighbor_of_point);
                            queue_position.push(neighbor_of_point);
                        }
                    }
                    if (ok == false)
                        break;
                }
                
                last_ox_oy_perpendicular_points = new_ox_oy_perpendicular_points;

                if (ok == false || queue_position.empty())
                {
                    ok = false;
                    break;
                }
            }
            
            std::cout << "Queued positons: " << queue_position.size() << std::endl;
            auto next = queue_position.front();
            queue_position.pop();
            
            for (const auto& neighbor : connections[next]) 
            {
                if (reach_mappings.find(neighbor) == reach_mappings.end() && has_neighbor_at_least_two_known_neighbors(neighbor, connections, reach_mappings))
                {
                    std::vector<std::function<void(std::pair<long long, long long>&)>> moves_to_apply;
                    
                    std::vector<long long> known_neighbors;
                    for (const auto other : connections.at(neighbor)) {
                        if (reach_mappings.count(other))
                            known_neighbors.push_back(other);
                    }

                    const auto distance = [](const auto& a, const auto& b) {
                        return std::abs(a.first - b.first) + std::abs(a.second - b.second);
                    };
                    std::pair<long long, long long> target;
                    bool found_corner = false;
                    for (std::size_t i = 0; i < known_neighbors.size() && !found_corner; ++i) {
                        const auto a_id = known_neighbors[i];
                        const auto& a = mapping.at(a_id);
                        for (std::size_t j = i + 1; j < known_neighbors.size() && !found_corner; ++j) {
                            const auto b_id = known_neighbors[j];
                            const auto& b = mapping.at(b_id);
                            for (const auto common : connections.at(a_id)) {
                                if (!reach_mappings.count(common) || !connections.at(b_id).count(common))
                                    continue;

                                const auto& k = mapping.at(common);
                                // The two edges out of K must be perpendicular.
                                if (distance(a, k) != 1 || distance(b, k) != 1
                                    || a.first == b.first || a.second == b.second) {
                                    std::cerr << "Invalid square for node " << neighbor << std::endl;
                                    ok = false;
                                    break;
                                }
                                target = {a.first + b.first - k.first, a.second + b.second - k.second};
                                found_corner = true;
                                break;
                            }
                            if (!ok)
                                break;
                        }
                        if (!ok)
                            break;
                    }
                    if (!ok)
                        break;
                    if (!found_corner)
                        continue;
                    for (const auto other : known_neighbors) {
                        if (distance(target, mapping.at(other)) != 1) {
                            std::cerr << "Node " << neighbor << " is not adjacent to " << other << std::endl;
                            ok = false;
                            break;
                        }
                    }
                    if (!ok)
                        break;

                    const auto origin = mapping[center];
                    for (long long dx = target.first - origin.first; dx > 0; --dx) moves_to_apply.push_back(move_right);
                    for (long long dx = target.first - origin.first; dx < 0; ++dx) moves_to_apply.push_back(move_left);
                    for (long long dy = target.second - origin.second; dy > 0; --dy) moves_to_apply.push_back(move_down);
                    for (long long dy = target.second - origin.second; dy < 0; ++dy) moves_to_apply.push_back(move_up);
                    // std::cout << "Moves to apply: " << moves_to_apply.size() << std::endl;
                    reach_mappings.insert({neighbor, moves_to_apply});
                    compute_position_for_node(neighbor, reach_mappings, mapping, center, ok, known_points, offset);
                    
                    if (ok == false) 
                    {
                        break;
                    }
                    queue_position.push(neighbor);
                }

            }
        }
        
        
        if (ok)
        {
            // An anchor may have matched before a nonzero offset was found.
            for (const auto& [node, known] : known_points)
            {
                const auto position = mapping.find(node);
                if (position == mapping.end()
                    || position->second.first + offset.first != known.first
                    || position->second.second + offset.second != known.second)
                {
                    std::cerr << "Final offset does not match reference light " << node << std::endl;
                    ok = false;
                    break;
                }
            }
        }
        if (ok == false)
        {
            mapping = map_backup;
            while (!queue_position.empty()) queue_position.pop();
            reach_mappings.clear();
            last_ox_oy_perpendicular_points.clear();
        }
        else
        {
            for (auto& entry : mapping)
            {
                entry.second.first += offset.first;
                entry.second.second += offset.second;
            }
            break;
        }
    }
    if (ok == false)
    {
        throw std::runtime_error("Failed to determine map");
    }
}


std::map<long long, std::pair<long long, long long>> determine_map(std::map<long long, std::set<long long>>& connections, long long center)
{
    std::map<long long, std::pair<long long, long long>> mapping;
    
    auto grid_size = static_cast<long long>(std::sqrt(connections.size()));
    
    mapping[center] = {(grid_size + 1) / 2, grid_size / 2};
    
    
    auto permutations = std::vector<std::vector<short>>{};
    
    determine_map_backtrack(mapping, center, connections);
    return mapping;
}

void solve(std::ifstream& input)
{
    auto connections = read_connections(input);
    
    std::cout << "Map square: " << std::sqrt(connections.size()) << std::endl;
    
    auto center = edge_walk_find_center(connections);
    
    std::cout << "Part 1: " << center << std::endl;
    
    auto mapping = determine_map(connections, center);
    
    std::cout << "Part 2: " << mapping[2026].first << "," << mapping[2026].second << std::endl;
}
