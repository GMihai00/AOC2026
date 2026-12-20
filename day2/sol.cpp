#include "sol.hpp"
#include <iostream>
#include <map>
#include <vector>


long long calculate_distance_traveled(const std::string& robot_instructions,  const std::string& map_pattern)
{
    std::map<char, short> color_poz;
    for (short i = 0; i < map_pattern.size(); ++i)
    {
        color_poz[map_pattern[i]] = i;
    }
    
    long long distance_traveled = 0;
    short current_position = 0;
    
    for (char instruction : robot_instructions)
    {
        short next_position = color_poz[instruction];
        short travel_distance;
        if (next_position <= current_position)
        {
            travel_distance = map_pattern.size() - current_position + next_position;
        }
        else
        {
            travel_distance = next_position - current_position;
        }
        distance_traveled += travel_distance;
        current_position = next_position;
    }
    
    return distance_traveled;
}

long long backtrack_rez(std::string& robot_instructions, const std::vector<char>& instruction_list, std::vector<bool>& visited, const std::string& map_pattern, long long max)
{
    if (robot_instructions.size() == instruction_list.size())
    {
        return calculate_distance_traveled(robot_instructions, map_pattern);
    }

    for (size_t i = 0; i < instruction_list.size(); ++i)
    {
        if (!visited[i])
        {
            visited[i] = true;
            robot_instructions.push_back(instruction_list[i]);
            max = std::max(max,backtrack_rez(robot_instructions, instruction_list, visited, map_pattern, max));
            robot_instructions.pop_back();
            visited[i] = false;
        }
    }

    return max;
}

void solve(std::ifstream& input)
{
    std::string map_pattern = "roygbv";
    
    std::map<char, short> color_poz;
    for (short i = 0; i < map_pattern.size(); ++i)
    {
        color_poz[map_pattern[i]] = i;
    }
    
    std::string robot_instructions;
    
    std::getline(input, robot_instructions);

    std::cout << "Part 1: " << calculate_distance_traveled(robot_instructions, map_pattern) << "\n";
    
    std::map<char, short> instruction_count;
    for (char instruction : robot_instructions)
    {
        instruction_count[instruction]++;
    }
    
    
    long long pretravel_distance = 0;
    
    std::vector<char> instruction_list;
    
    for (const auto& [instruction, count] : instruction_count)
    {
        if (count > 1)
        {
            pretravel_distance +=  map_pattern.size() * (count - 1);
        }
        
        if (count >= 1)
        {
            instruction_list.push_back(instruction);
        } 
    }
    
    std::vector<bool> visited(instruction_list.size(), false);
    std::string robot_instructions_shortened;
    std::cout << "Part 2: " << backtrack_rez(robot_instructions_shortened, instruction_list, visited, map_pattern, 0) + pretravel_distance << "\n";
}