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

void compute_position_for_node(long long node, std::map<long long, std::vector<std::function<void(std::pair<long long, long long>&)>>>& reach_mappings, std::map<long long, std::pair<long long, long long>>& mapping, long long center, bool& ok)
{
    auto poz = mapping[center];
    
    
    for (const auto& move : reach_mappings[node]) {
        move(poz);
    }
    
    if (mapping.find(node) != mapping.end() && mapping[node] != poz)
    {
        std::cerr << "Conflict at node " << node << " current mapping: (" << mapping[node].first << ", " << mapping[node].second << ") expected: (" << poz.first << ", " << poz.second << ")" << std::endl;
        ok = false;
    }
    else 
    {
        mapping[node] = poz;
    }
}

void determine_map_backtrack(std::map<long long, std::pair<long long, long long>>& mapping, long long center, std::map<long long, std::set<long long>>& connections)
{
    std::vector<std::function<void(std::pair<long long, long long>&)>> moves = {
        move_right,
        move_left,
        move_up,
        move_down
    };
    
    auto map_backup = mapping;
    
    auto permutations = std::vector<std::vector<short>>{};
    determine_all_permutations(4, {}, permutations, {});
    
    std::queue<long long> queue_position;
    
    bool ok;
    for (const auto& permutation : permutations) 
    {
        int it = 0;
        ok = true;
        std::map<long long, std::vector<std::function<void(std::pair<long long, long long>&)>>> reach_mappings;
        
        std::cout << "Adding center node " << center << std::endl;
        reach_mappings.insert({center, {}});
        // compute center neighbors positions based on the permutation of moves
        for (const auto& neighbor : connections[center]) {

            reach_mappings.insert({neighbor, {moves[permutation[it]]}});
            queue_position.push(neighbor);
            it++;
            
            compute_position_for_node(neighbor, reach_mappings, mapping, center, ok);
            
            if (ok == false)
                break;
        }
        
        std::cout << "Starting fan out computation for permutation: ";
        for (const auto& p : permutation) std::cout << p << " ";
        std::cout << std::endl;
        // fan out the computation of positions
        // TO DO: Fix this walk, right now it walks in the wrong manner
        
        std::queue<long long> unpaired_neighbors;
        
        while (ok == true && !queue_position.empty()) 
        {
            // based on the neighbors of the current postion, determine their location. 
            // if I have 2 neighboring edges I know the mapping of, I can compute the neighbor pos
            
            auto next = queue_position.front();
            queue_position.pop();
            
            for (const auto& neighbor : connections[next]) 
            {
                if (reach_mappings.find(neighbor) == reach_mappings.end() && has_neighbor_at_least_two_known_neighbors(neighbor, connections, reach_mappings))
                {
                    std::vector<std::function<void(std::pair<long long, long long>&)>> moves_to_apply;
                    
                    auto visited_neighbors_count = 0;
                    for (const auto& neighbor_of_neighbor : connections[neighbor]) {
                        if (reach_mappings.find(neighbor_of_neighbor) != reach_mappings.end()) {
                            visited_neighbors_count++;
                            for (const auto& move : reach_mappings[neighbor_of_neighbor]) {
                                moves_to_apply.push_back(move);
                            }
                        }
                        if (visited_neighbors_count == 2)
                            break;
                    }
                
                    reach_mappings.insert({neighbor, moves_to_apply});
                    compute_position_for_node(neighbor, reach_mappings, mapping, center, ok);
                    
                    if (ok == false)
                    {
                        break;
                    }
                    queue_position.push(neighbor);
                }
                else if (reach_mappings.find(neighbor) != reach_mappings.end())
                {
                    // if connection doesn't have 2 known neighbors it means we need to head the same direction
                    // make sure the current node has a list of one single unique move first
                    unpaired_neighbors.push(neighbor);
                }
            }
        }
        
        if (reach_mappings.size() != connections.size())
        {
            std::cerr << "Incomplete mapping, reach_mappings size: " << reach_mappings.size() << " connections size: " << connections.size() << std::endl;
            ok = false;
        }
        
        if (ok == false) 
        {
            mapping = map_backup;
            while (!queue_position.empty()) queue_position.pop();
            reach_mappings.clear();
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
    
    auto center = edge_walk_find_center(connections);
    
    std::cout << "Part 1: " << center << std::endl;
    
    auto mapping = determine_map(connections, center);
    
    std::cout << "Part 2: " << mapping[2026].first << "," << mapping[2026].second << std::endl;
}
