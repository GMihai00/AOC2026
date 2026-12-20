add_library(day3 MODULE sol.cpp)
target_compile_features(day3 PRIVATE cxx_std_17)
target_include_directories(day3 PRIVATE "${PROJECT_SOURCE_DIR}")