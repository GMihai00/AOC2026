#include "solver.h"

#include <charconv>
#include <dlfcn.h>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <system_error>

int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        std::cerr << "Usage: " << argv[0] << " <day>\n";
        return 1;
    }

    const std::string_view day_argument(argv[1]);
    const char* const end = day_argument.data() + day_argument.size();
    int day = 0;
    const auto parsed = std::from_chars(day_argument.data(), end, day);
    if (parsed.ec != std::errc{} || parsed.ptr != end || day <= 0)
    {
        std::cerr << "Day must be a positive integer: " << day_argument << '\n';
        return 1;
    }

    std::error_code path_error;
    const auto executable = std::filesystem::read_symlink("/proc/self/exe", path_error);
    if (path_error)
    {
        std::cerr << "Could not locate the executable: " << path_error.message() << '\n';
        return 1;
    }

    const auto module_path = executable.parent_path() / ("libday" + std::to_string(day) + ".so");
    const auto close_module = [](void* handle) {
        if (dlclose(handle) != 0)
        {
            std::cerr << "Could not unload the day module: " << dlerror() << '\n';
        }
    };
    const std::unique_ptr<void, decltype(close_module)> module(
        dlopen(module_path.c_str(), RTLD_NOW | RTLD_LOCAL), close_module);
    if (!module)
    {
        std::cerr << "Could not load Day " << day << ": " << dlerror() << '\n';
        return 1;
    }

    dlerror();
    const auto solver = reinterpret_cast<decltype(&solve)>(dlsym(module.get(), "solve"));
    const char* const symbol_error = dlerror();
    if (symbol_error || !solver)
    {
        std::cerr << "Could not resolve solve in " << module_path << ": "
                  << (symbol_error ? symbol_error : "null symbol address") << '\n';
        return 1;
    }

    std::ifstream input("input.txt");
    if (!input)
    {
        std::cerr << "Could not open input.txt in the current directory.\n";
        return 1;
    }

    std::cout << "Day: " << day << '\n';
    solver(input);
}