#include "sol.hpp"
#include <vector>
#include <string>
#include <iostream>
#include <optional>
#include <queue>
#include <map>
#include <exception>
#include <pthread.h>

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


long long determine_nr_missing_wires(const std::vector<std::string>& board)
{
    long long count = 0;
    for (const auto& row : board)
    {
        for (char tile : row)
        {
            if (tile == '.')
            {
                ++count;
            }
        }
    }
    return count;
}

static bool wire_opens_toward(char tile, int dy, int dx)
{
    if (dy == -1 && dx == 0)
        return tile == '|' || tile == 'L' || tile == 'J';
    if (dy == 1 && dx == 0)
        return tile == '|' || tile == 'F' || tile == '7';
    if (dy == 0 && dx == -1)
        return tile == '-' || tile == 'J' || tile == '7';
    if (dy == 0 && dx == 1)
        return tile == '-' || tile == 'F' || tile == 'L';
    return false;
}

std::optional<std::pair<int, int>> determine_heading_direction(const std::vector<std::string>& board, int previous_x, int previous_y, int nx, int ny)
{
    const auto entry = std::make_pair(previous_y - ny, previous_x - nx);
    const char tile = board[ny][nx];
    if (!wire_opens_toward(tile, entry.first, entry.second))
        return std::nullopt;

    constexpr std::pair<int, int> directions[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (auto direction : directions)
    {
        if (direction != entry && wire_opens_toward(tile, direction.first, direction.second))
            return direction;
    }
    return std::nullopt;
}

bool is_valid_position(const std::vector<std::string>& board, int x, int y)
{
    if (!is_valid_grid_position(board, x, y))
    {
        return false;
    }
    auto directions = std::vector<std::pair<int, int>>{{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    
    for (auto [dy, dx] : directions)
    {
        int ny = y + dy;
        int nx = x + dx;
        
        auto next_val = is_valid_grid_position(board, nx, ny) ? board[ny][nx] : '#';
        
        if (next_val == '.')
            continue;

        if (wire_opens_toward(board[y][x], dy, dx) != wire_opens_toward(next_val, -dy, -dx))
            return false;
    }
    
    return true;
}

const  std::vector<char> possible_wires = {'-', '|', 'F', 'J', 'L', '7'};

// false if a placed wire conflicts with a neighbour, a '.' has no wire that fits, or the board is split into unreachable parts
bool is_board_consistent(std::vector<std::string>& board)
{
    for (int y = 0; y < board.size(); ++y)
    {
        for (int x = 0; x < board[y].size(); ++x)
        {
            if (board[y][x] == '#')
                continue;

            if (board[y][x] != '.')
            {
                if (!is_valid_position(board, x, y))
                    return false;
                continue;
            }

            bool has_candidate = false;
            for (char wire : possible_wires)
            {
                board[y][x] = wire;
                if (is_valid_position(board, x, y))
                {
                    has_candidate = true;
                    break;
                }
            }
            board[y][x] = '.';

            if (!has_candidate)
                return false;
        }
    }

    // every non '#' cell must still be reachable through connections that could exist
    auto can_open = [&](int y, int x, int dy, int dx) {
        if (board[y][x] != '.')
            return wire_opens_toward(board[y][x], dy, dx);
        for (char wire : possible_wires)
        {
            board[y][x] = wire;
            bool ok = wire_opens_toward(wire, dy, dx) && is_valid_position(board, x, y);
            board[y][x] = '.';
            if (ok)
                return true;
        }
        return false;
    };

    std::vector<std::vector<bool>> reached(board.size());
    int nr_wire_cells = 0;
    std::queue<std::pair<int, int>> to_visit;
    for (int y = 0; y < board.size(); ++y)
    {
        reached[y].assign(board[y].size(), false);
        for (int x = 0; x < board[y].size(); ++x)
        {
            if (board[y][x] == '#')
                continue;
            ++nr_wire_cells;
            if (to_visit.empty())
            {
                to_visit.push({y, x});
                reached[y][x] = true;
            }
        }
    }

    int nr_reached = 0;
    while (!to_visit.empty())
    {
        auto [y, x] = to_visit.front();
        to_visit.pop();
        ++nr_reached;
        for (auto [dy, dx] : {std::pair<int, int>{1, 0}, {-1, 0}, {0, 1}, {0, -1}})
        {
            int ny = y + dy, nx = x + dx;
            if (!is_valid_grid_position(board, nx, ny) || board[ny][nx] == '#' || reached[ny][nx])
                continue;
            if (!can_open(y, x, dy, dx) || !can_open(ny, nx, -dy, -dx))
                continue;
            reached[ny][nx] = true;
            to_visit.push({ny, nx});
        }
    }
    return nr_reached == nr_wire_cells;
}

std::vector<std::string> backtrack_fill_board(int ox, int oy, std::vector<std::string>& board, std::map<std::pair<int, int>, bool>& visited_wires, int nr_missing_wires, std::optional<std::pair<int, int>> heading_direction, std::pair<int, int> start_position)
{
    auto board_copy = std::vector<std::string>(board);
    fill_in_deductible_missing_wires(board_copy);
    nr_missing_wires = determine_nr_missing_wires(board_copy);
    if (!is_board_consistent(board_copy))
        return {};
    if (!heading_direction.has_value())
    {
        // pick a valid next unvisited position
        auto directions = std::vector<std::pair<int, int>>{{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        
        for (auto [dy, dx] : directions)
        {
            if (!wire_opens_toward(board_copy[oy][ox], dy, dx))
                continue;

            auto next_position = std::make_pair(oy + dy, ox + dx);
            const auto [ny, nx] = next_position;
            
            if (!is_valid_grid_position(board_copy, nx, ny) || board_copy[ny][nx] == '#')
                continue;
                
            if (visited_wires[next_position] == true)
                continue;
            
            if (board_copy[ny][nx] == '.')
            {
                for (char wire : possible_wires)
                {
                    if (!wire_opens_toward(wire, oy - ny, ox - nx))
                        continue;

                    visited_wires[next_position] = true;
                    board_copy[ny][nx] = wire;
                    if (is_valid_position(board_copy, nx, ny))
                    {
                        auto new_heading_direction = determine_heading_direction(board_copy, ox, oy, nx, ny);
                        if (new_heading_direction)
                        {
                            auto result = backtrack_fill_board(nx, ny, board_copy, visited_wires, nr_missing_wires - 1, new_heading_direction, start_position);
                            if (!result.empty())
                                return result;
                        }
                    }
                    board_copy[ny][nx] = '.';
                    visited_wires[next_position] = false;
                }
            }
            else 
            {
                auto new_heading_direction = determine_heading_direction(board_copy, ox, oy, nx, ny);
                if (!new_heading_direction)
                    continue;

                visited_wires[next_position] = true;
                auto result = backtrack_fill_board(nx, ny, board_copy, visited_wires, nr_missing_wires, new_heading_direction, start_position);
                if (!result.empty())
                    return result;
                visited_wires[next_position] = false;
            }
        }
        
        return {};
    }
    else 
    {
        auto next_position = std::make_pair(oy + heading_direction->first, ox + heading_direction->second);
        const auto [ny, nx] = next_position;
        
        if (!is_valid_grid_position(board_copy, nx, ny) || board_copy[ny][nx] == '#')
            return {};

        if (next_position == start_position)
        {
            if (nr_missing_wires != 0 || !wire_opens_toward(board_copy[ny][nx], oy - ny, ox - nx))
                return {};

            for (int y = 0; y < board_copy.size(); ++y)
            {
                for (int x = 0; x < board_copy[y].size(); ++x)
                {
                    if (board_copy[y][x] != '#' && !visited_wires[{y, x}])
                        return {};
                }
            }
            return board_copy;
        }

        if (visited_wires[next_position] == true)
            return {};

        if (board_copy[ny][nx] == '.')
        {
            for (char wire : possible_wires)
            {
                if (!wire_opens_toward(wire, oy - ny, ox - nx))
                    continue;

                visited_wires[next_position] = true;
                board_copy[ny][nx] = wire;
                if (is_valid_position(board_copy, nx, ny))
                {
                    auto new_heading_direction = determine_heading_direction(board_copy, ox, oy, nx, ny);
                    if (new_heading_direction)
                    {
                        auto result = backtrack_fill_board(nx, ny, board_copy, visited_wires, nr_missing_wires - 1, new_heading_direction, start_position);
                        if (!result.empty())
                            return result;
                    }
                }
                board_copy[ny][nx] = '.';
                visited_wires[next_position] = false;
            }
        }
        else
        {
            auto new_heading_direction = determine_heading_direction(board_copy, ox, oy, nx, ny);
            if (new_heading_direction)
            {
                visited_wires[next_position] = true;
                auto result = backtrack_fill_board(nx, ny, board_copy, visited_wires, nr_missing_wires, new_heading_direction, start_position);
                if (!result.empty())
                    return result;
                visited_wires[next_position] = false;
            }
        }
        return {};
    }
}


std::optional<std::pair<int, int>> find_first_valid_wire(const std::vector<std::string>& board)
{
    for (int y = 0; y < board.size(); ++y)
    {
        for (int x = 0; x < board[y].size(); ++x)
        {
            char tile = board[y][x];
            if (tile != '#' && tile != '.')
            {
                return std::make_pair(x, y);
            }
        }
    }
    return std::nullopt;
}

std::optional<std::pair<int, int>> find_any_potential_wire(const std::vector<std::string>& board)
{
    for (int y = 0; y < board.size(); ++y)
    {
        for (int x = 0; x < board[y].size(); ++x)
        {
            char tile = board[y][x];
            if (tile == '.')
            {
                return std::make_pair(x, y);
            }
        }
    }
    return std::nullopt;
}

void fill_in_missing_wires_to_form_cycle(std::vector<std::string>& board)
{
    auto nr_missing_wires = determine_nr_missing_wires(board);

    std::map<std::pair<int, int>, bool> visited_wires;
    
    auto first_wire = find_first_valid_wire(board);
    
    if (!first_wire)
    {   // if no wire filled in, take a random starting '.'
        first_wire = find_any_potential_wire(board);
        
        if (!first_wire)
        {
            throw std::runtime_error("No potential starting wire found.");
        }
    }
    
    const auto start_position = std::make_pair(first_wire->second, first_wire->first);
    visited_wires[start_position] = true;

    if (board[first_wire->second][first_wire->first] == '.')
    {
        for (char wire : possible_wires)
        {
            board[first_wire->second][first_wire->first] = wire;
            
            if (is_valid_position(board, first_wire->first, first_wire->second))
            {
                auto new_board = backtrack_fill_board(first_wire->first, first_wire->second, board, visited_wires, nr_missing_wires - 1, std::nullopt, start_position);
                if (!new_board.empty())
                {
                    board = new_board;
                    return;
                }
            }
            board[first_wire->second][first_wire->first] = '.';
        }
        throw std::runtime_error("Failed to form a valid cycle with missing wires.");
    }
    else 
    {
        auto new_board = backtrack_fill_board(first_wire->first, first_wire->second, board, visited_wires, nr_missing_wires, std::nullopt, start_position);
        
        if (new_board.empty())
        {
            throw std::runtime_error("Failed to form a valid cycle with missing wires.");
        }
        else
        {
            board = new_board;
        }
    }
}

//  cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release && cmake --build build-release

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
    
    // make sure the board is one big cicle
    // the backtracking recurses once per wire on the loop, too deep for the default 8 MB stack
    std::exception_ptr cycle_error;
    auto fill_cycle = [&]() {
        try
        {
            fill_in_missing_wires_to_form_cycle(board);
        }
        catch (...)
        {
            cycle_error = std::current_exception();
        }
    };
    pthread_attr_t attributes;
    pthread_attr_init(&attributes);
    pthread_attr_setstacksize(&attributes, 1024ul * 1024 * 1024);
    pthread_t worker;
    if (pthread_create(&worker, &attributes, [](void* task) -> void* { (*static_cast<decltype(fill_cycle)*>(task))(); return nullptr; }, &fill_cycle) != 0)
    {
        pthread_attr_destroy(&attributes);
        throw std::runtime_error("Failed to start the cycle search thread.");
    }
    pthread_join(worker, nullptr);
    pthread_attr_destroy(&attributes);
    if (cycle_error)
        std::rethrow_exception(cycle_error);
    total_cost = compute_board_print_cost(board);
    std::cout << "Part 2: " << total_cost << std::endl;
    
    std::ofstream output2("output2.txt");
    for (const auto& row : board)
    {
        output2 << row << "\n";
    }
    output2.close();
    
}
