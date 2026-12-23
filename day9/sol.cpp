#include "sol.hpp"
#include <vector>
#include <string>
#include <iostream>
#include <optional>
#include <queue>

// grid
// # block
// . missing wire, can be ox/oy/direction switch
// | - valid ox/oy wires
// ox&oy direction switches/connectors
// F connector tile below + tile right
// 7 connects tile below + tile left
// L connects tile above + tile right
// J connects tile above + tile left

// cost
// | takes 2 microseconds to print.
// - takes 3 microseconds to print.
// F takes 5 microseconds to print.
// 7 takes 7 microseconds to print.
// L takes 11 microseconds to print.
// J takes 13 microseconds to print.

// actual cost
// cost(tile) * (1 + oy + 1000 * ox)

int get_tile_base_cost(char tile)
{
    switch (tile)
    {
        case '|': return 2;
        case '-': return 3;
        case 'F': return 5;
        case '7': return 7;
        case 'L': return 11;
        case 'J': return 13;
        default: return 0;
    }
}

long long compute_tile_print_cost(char tile, int ox, int oy)
{
    long long base_cost = get_tile_base_cost(tile);
    return base_cost * (1 + oy + 1000 * ox);
}

std::vector<std::string> read_board(std::ifstream& input)
{
    std::vector<std::string> board;
    std::string line;
    while (std::getline(input, line))
    {
        board.push_back(line);
    }
    return board;
}

// can consider position as #
bool is_valid_grid_position(const std::vector<std::string>& board, int x, int y)
{
    return y >= 0 && y < board.size() && x >= 0 && x < board[y].size();
}

std::optional<std::pair<int, int>> try_to_compute_missing_wire_for_adjacent_connected_nodes(std::vector<std::string>& board, int x1, int y1, int x2, int y2, int targetx, int targety)
{
     // case 1 same ox
    if (x1 == x2)
    {
        if (std::abs(y2 - y1) != 2)
        {
            return std::nullopt;
        }
        
        if (board[std::min(y1, y2)][x1] == 'L' || board[std::min(y1, y2)][x1] == 'J' || board[std::min(y1, y2)][x1] == '-'
            || board[std::max(y1, y2)][x1] == 'F' || board[std::max(y1, y2)][x1] == '7' || board[std::max(y1, y2)][x1] == '-')
            {
                return std::nullopt;
            }
        
        board[(y1 + y2) / 2][x1] = '|';
        return std::make_pair((y1 + y2) / 2, x1);
        
    } 
    // case 2 same oy
    else if (y1 == y2)
    {
        if (std::abs(x2 - x1) != 2)
        {
            return std::nullopt;
        }

        if (board[y1][std::min(x1, x2)] == '7' || board[y1][std::min(x1, x2)] == 'J' || board[y1][std::min(x1, x2)] == '|'
            || board[y1][std::max(x1, x2)] == 'F' || board[y1][std::max(x1, x2)] == 'L' || board[y1][std::max(x1, x2)] == '|')
        {
            return std::nullopt;
        }

        board[y1][(x1 + x2) / 2] = '-';
        return std::make_pair(y1, (x1 + x2) / 2);
    }
    // case 3 bottom right
    else if (x2 > x1 && y2 < y1)
    {
        if (x2 - x1 != 1 || y1 - y2 != 1)
        {
            return std::nullopt;
        }
        
        if (!(targety == y1 && targetx == x2))
        {
            return std::nullopt;
        }
        
        // top must connect down
        if (!(board[y2][x2] == '|' || board[y2][x2] == '7' || board[y2][x2] == 'F'))
        {
            return std::nullopt;
        }
        
        // left must connect right
        if (!(board[y1][x1] == '-' || board[y1][x1] == 'F' || board[y1][x1] == 'L'))
        {
            return std::nullopt;
        }
        
        board[y1][x2] = 'J';
        return std::make_pair(y1, x2);
    }
    // case 4 top right
    else if (x1 < x2 && y2 > y1)
    {
        if (x2 - x1 != 1 || y2 - y1 != 1)
        {
            return std::nullopt;
        }
        
        // bottom must connect up
        if (!(board[y2][x2] == '|' || board[y2][x2] == 'L' || board[y2][x2] == 'J'))
        {
            return std::nullopt;
        }

        // left must connect right
        if (!(board[y1][x1] == '-' || board[y1][x1] == 'F' || board[y1][x1] == 'L'))
        {
            return std::nullopt;
        }

        if (!(targety == y1 && targetx == x2))
        {
            return std::nullopt;
        }
        
        board[y1][x2] = '7';
        return std::make_pair(y1, x2);
    }
    // case 5 top left
    else if (x2 < x1 && y2 > y1)
    {
        if (x1 - x2 != 1 || y2 - y1 != 1)
        {
            return std::nullopt;
        }
        
        // bottom must connect up
        if (!(board[y2][x2] == '|' || board[y2][x2] == 'L' || board[y2][x2] == 'J'))
        {
            return std::nullopt;
        }

        // right must connect left
        if (!(board[y1][x1] == '-' || board[y1][x1] == '7' || board[y1][x1] == 'J'))
        {
            return std::nullopt;
        }

        if (!(targety == y1 && targetx == x2))
        {
            return std::nullopt;
        }

        board[y1][x2] = 'F';
        return std::make_pair(y1, x2);
    }
    // case 6 bottom left
    else if (x2 < x1 && y2 < y1)
    {
        if (x1 - x2 != 1 || y1 - y2 != 1)
        {
            return std::nullopt;
        }

        // top must connect down
        if (!(board[y2][x2] == '|' || board[y2][x2] == '7' || board[y2][x2] == 'F'))
        {
            return std::nullopt;
        }

        // right must connect left
        if (!(board[y1][x1] == '-' || board[y1][x1] == '7' || board[y1][x1] == 'J'))
        {
            return std::nullopt;
        }

        if (!(targety == y1 && targetx == x2))
        {
            return std::nullopt;
        }

        board[y1][x2] = 'L';
        return std::make_pair(y1, x2);
    }
    
    return std::nullopt;
}

std::optional<std::pair<int, int>> try_to_compute_missing_wire_for_adjacent_nodes(std::vector<std::string>& board, int x1, int y1, int x2, int y2, int targetx, int targety)
{
    // First condition is faulty
    auto value1 = is_valid_grid_position(board, x1, y1) == true ? board[y1][x1] : '#';
    auto value2 = is_valid_grid_position(board, x2, y2) == true ? board[y2][x2] : '#';
    
    if (value1 == '.' || value2 == '.')
    {
        return std::nullopt;
    }
    
    std::optional<std::pair<int, int>> rez = std::nullopt;
    
    if (value1 != '#' && value2 != '#')
    {
        rez = try_to_compute_missing_wire_for_adjacent_connected_nodes(board, x1, y1, x2, y2, targetx, targety);
    }
    
    if (rez.has_value())
    {
        return rez;
    }
    
    // opposite logic, if 2 adjected nodes are blocking the path I must head the other way
    // this can result only in connectors
    // top left; top right; bottom left; bottom right;
    
    // case 1 top left
    if (x2 < x1 && y2 > y1)
    {
        if (x1 - x2 != 1 || y2 - y1 != 1)
        {
            return std::nullopt;
        }
        
        if (!(targety == y1 && targetx == x2))
        {
            return std::nullopt;
        }
        
        // bottom doesn't connect up
        if (!(value2 == '-' || value2 == 'F' || value2 == '#' || value2 == '7'))
        {
            return std::nullopt;
        }

        // right doesn't connect left
        if (!(value1 == '|' || value1 == 'F' || value1 == '#' || value1 == 'L'))
        {
            return std::nullopt;
        }
        
        board[y1][x2] = 'J';
        return std::make_pair(y1, x2);
    }
    // case 2 top right
    if (x2 > x1 && y2 > y1)
    {
        if (x2 - x1 != 1 || y2 - y1 != 1)
        {
            return std::nullopt;
        }
        
        if (!(targety == y1 && targetx == x2))
        {
            return std::nullopt;
        }
        
        // bottom doesn't connect up
        if (!(value2 == '-' || value2 == 'F' || value2 == '#' || value2 == '7'))
        {
            return std::nullopt;
        }

        // left doesn't connect right
        if (!(value1 == '|' || value1 == '7' || value1 == '#' || value1 == 'J'))
        {
            return std::nullopt;
        }

        board[y1][x2] = 'L';
        return std::make_pair(y1, x2);
    }
    // case 3 bottom right
    else if (x2 > x1 && y2 < y1) 
    {
        if (x2 - x1 != 1 || y1 - y2 != 1)
        {
            return std::nullopt;
        }
        
        if (!(targety == y1 && targetx == x2))
        {
            return std::nullopt;
        }
        
        // top doesn't connect down
        if (!(value2 == '-' || value2 == 'L' || value2 == '#' || value2 == 'J'))
        {
            return std::nullopt;
        }

        // left doesn't connect right
        if (!(value1 == '|' || value1 == '7' || value1 == '#' || value1 == 'J'))
        {
            return std::nullopt;
        }
        
        board[y1][x2] = 'F';
        return std::make_pair(y1, x2);
    }
    // case 4 bottom left
    else if (y2 < y1 && x2 < x1)
    {
        if (y1 - y2 != 1 || x1 - x2 != 1)
        {
            return std::nullopt;
        }
        
        if (!(targety == y1 && targetx == x2))
        {
            return std::nullopt;
        }
        
        // top doesn't connect down
        if (!(value2 == '-' || value2 == 'L' || value2 == '#' || value2 == 'J'))
        {
            return std::nullopt;
        }

        // right doesn't connect left
        if (!(value1 == '|' || value1 == 'F' || value1 == '#' || value1 == 'L'))
        {
            return std::nullopt;
        }
        
        board[y1][x2] = '7';
        return std::make_pair(y1, x2);
    }
    // case 5 top & bottom blocked
    else if (x1 == x2 && std::abs(y2 - y1) == 2)
    {
        auto top = y1 < y2 ? value1 : value2;
        auto bottom = y1 < y2 ? value2 : value1;
        
        if (!(top == '-' || top == 'L' || top == '#' || top == 'J'))
        {
            return std::nullopt;
        }
        
        if (!(bottom == '-' || bottom == 'F' || bottom == '#' || bottom == '7'))
        {
            return std::nullopt;
        }
        
        board[(y1 + y2) / 2][x1] = '-';
        return std::make_pair((y1 + y2) / 2, x1);
    }
    // case 6 left & right blocked
    else if (y1 == y2 && std::abs(x2 - x1) == 2)
    {
        auto left = x1 < x2 ? value1 : value2;
        auto right = x1 < x2 ? value2 : value1;
        
        if (!(left == '|' || left == '7' || left == '#' || left == 'J'))
        {
            return std::nullopt;
        }
        
        if (!(right == '|' || right == 'F' || right == '#' || right == 'L'))
        {
            return std::nullopt;
        }
        
        board[y1][(x1 + x2) / 2] = '|';
        return std::make_pair(y1, (x1 + x2) / 2);
    }
    

    return std::nullopt;
}


void fill_in_deductible_missing_wires(std::vector<std::string>& board)
{
    
    std::queue<std::pair<int, int>> queue_added_positions;
    
    // do a first pass through the entire grid, including 'walls' and add any known positions, including '#' to the queue
    for (int y = -1; y <= (int)board.size(); ++y)
    {
        for (int x = -1; x <= (int)board[0].size(); ++x)
        {
            if (!is_valid_grid_position(board, x, y) || board[y][x] != '.')
            {
                queue_added_positions.push({y, x});
            }
        }
    }
    
    while (!queue_added_positions.empty())
    {
        auto current = queue_added_positions.front();
        queue_added_positions.pop();
        
        auto directions = {std::pair<int, int>{-1, 0}, std::pair<int, int>{1, 0}, std::pair<int, int>{0, -1}, std::pair<int, int>{0, 1}};
        
        for (auto [dy, dx] : directions)
        {
            int nx = current.second + dx;
            int ny = current.first + dy;
            if (is_valid_grid_position(board, nx, ny) && board[ny][nx] == '.')
            {
                auto directions_computation = {
                    std::pair<std::pair<int, int>, std::pair<int, int>>{{-1, 0}, {1, 0}}, // up down
                    std::pair<std::pair<int, int>, std::pair<int, int>>{{0, -1}, {0, 1}}, // left right
                    std::pair<std::pair<int, int>, std::pair<int, int>>{{0, -1}, {-1, 0}}, // left top
                    std::pair<std::pair<int, int>, std::pair<int, int>>{{0, 1}, {-1, 0}}, // right top
                    std::pair<std::pair<int, int>, std::pair<int, int>>{{0, 1}, {1, 0}}, // right bottom
                    std::pair<std::pair<int, int>, std::pair<int, int>>{{0, -1}, {1, 0}} // left bottom
                };
            
                for (auto [dir1, dir2] : directions_computation)
                {
                    int y1 = ny + dir1.first;
                    int x1 = nx + dir1.second;
                    int y2 = ny + dir2.first;
                    int x2 = nx + dir2.second;
                    
                    auto rez = try_to_compute_missing_wire_for_adjacent_nodes(board, x1, y1, x2, y2, nx, ny);
                    if (rez.has_value())
                    {
                        queue_added_positions.push(rez.value());
                        break;
                    }
                }
            
            }
        }
        
    }
    
}

long long compute_board_print_cost(const std::vector<std::string>& board)
{
    long long total_cost = 0;
    for (int y = 0; y < board.size(); ++y)
    {
        for (int x = 0; x < board[y].size(); ++x)
        {
            char tile = board[y][x];
            if (tile != '#' && tile != '.')
            {
                total_cost += compute_tile_print_cost(tile, x, y);
            }
        }
    }
    return total_cost;
}

void solve(std::ifstream& input)
{
    auto board = read_board(input);
    fill_in_deductible_missing_wires(board);
    long long total_cost = compute_board_print_cost(board);
    std::cout << "Part 1: " << total_cost << std::endl;
    
    std::ofstream output("output.txt");
    for (const auto& row : board)
    {
        output << row << "\n";
    }
    output.close();
}
