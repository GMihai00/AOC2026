add_library(day10 MODULE sol.cpp)
target_compile_features(day10 PRIVATE cxx_std_17)
target_include_directories(day10 PRIVATE "${PROJECT_SOURCE_DIR}")
