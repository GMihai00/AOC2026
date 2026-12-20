#include "sol.hpp"
#include <iostream>

long long compute_required_printing_pattern_cost(const std::string& barcode)
{
    int rez = barcode.size();
    
    for(int i = 0; i < barcode.size() - 1; i++)
    {
        bool ok = true;
        std::string sub_string = barcode.substr(0, i + 1);
        for (int j = sub_string.size(); j < barcode.size(); j+=sub_string.size())
        {
            for (int k = 0; k < sub_string.size(); k++)
            {
                if (j + k >= barcode.size())
                    break;
            
                if (sub_string[k] != barcode[j + k] && barcode[j + k] != '?')
                {
                    if (sub_string[k] == '?')
                    {
                        sub_string[k] = barcode[j + k];
                        continue;
                    }
                    else
                    {
                        ok = false;
                        k = sub_string.size(); // break out of the inner loop if characters don't match
                        j = barcode.size(); // break out of the middle loop as well
                        break;
                    }
                }
            }
        }
        
        if (ok)
        {
            rez = sub_string.size();
            break;
        }
    }
    
    return rez;
}


void solve(std::ifstream& input)
{
    std::string barcode;
    
    long long barcodes_sum = 0;
    
    std::string huge_barcode = "";
    
    while (std::getline(input, barcode))
    {
        long long rez = compute_required_printing_pattern_cost(barcode);
        barcodes_sum += rez;
        
        huge_barcode += barcode;
    }
    
    std::cout << "Part 1: " << barcodes_sum << std::endl;
    std::cout << "Part 2: " << compute_required_printing_pattern_cost(huge_barcode) << std::endl;
}
