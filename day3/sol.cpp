#include "sol.hpp"

#include <vector>
#include <iostream>


bool is_valid_square_position(int x, int y, int l, const std::vector<std::string>& lines)
{
    if (y + l >= lines.size()) return false;
    if (x + l >= lines[y].size()) return false;
    
    if (lines[y + l][x] != '#') return false;
    if (lines[y][x + l] != '#') return false;
    if (lines[y + l][x + l] != '#') return false;
    
    return true;
}

bool is_valid_rotate_square_position(int x, int y, int ox, int oy, const std::vector<std::string>& lines)
{
    if (y - oy < 0) return false;
    if (x + ox >= lines[y].size()) return false;
    if (y + ox >= lines.size()) return false;
    if (y + ox - oy >= lines.size()) return false;
    if (y + ox - oy < 0) return false;
    if (x + oy + ox >= lines[y].size()) return false;
    
    
    if (lines[y - oy][x + ox] != '#') return false; // TOP
    if (lines[y + ox ][x + oy] != '#') return false; // BOTTOM
    if (lines[y + ox - oy][x + oy + ox] != '#') return false; // RIGHT
    
    return true;
}

void solve(std::ifstream& input)
{
    std::vector<std::string> lines;
    
    for (std::string line; std::getline(input, line);)
    {
        lines.push_back(line);
    }
    
    long long nr_squares = 0;
    long long nr_rotate_squares = 0;
    for (int y = 0; y < lines.size(); y++)
    {
        for (int x = 0; x < lines[y].size(); x++)
        {
            if (lines[y][x] == '#')
            {
                // For Part1 it's optimal to go to std::min instead
                for (int l = 1; l < std::max(lines.size() - y, lines[y].size() - x); l++)
                {
                    if (is_valid_square_position(x, y, l, lines))
                        nr_squares++;
                        
                    for (int j = 1; j < l; j++)
                    {
                        if (is_valid_rotate_square_position(x, y, l - j, j, lines))
                            nr_rotate_squares++;
                    }
                    
                }
            }
        }
    }
    
    std::cout << "Part 1: " << nr_squares << std::endl;
    std::cout << "Part 2: " << nr_rotate_squares + nr_squares << std::endl;
    
}