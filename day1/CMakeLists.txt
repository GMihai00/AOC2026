add_library(day1 MODULE sol.cpp)
target_compile_features(day1 PRIVATE cxx_std_17)
target_include_directories(day1 PRIVATE "${PROJECT_SOURCE_DIR}")