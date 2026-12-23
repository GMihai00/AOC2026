add_library(day9 MODULE sol.cpp)
target_compile_features(day9 PRIVATE cxx_std_17)
target_include_directories(day9 PRIVATE "${PROJECT_SOURCE_DIR}")
