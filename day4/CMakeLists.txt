add_library(day4 MODULE sol.cpp)
target_compile_features(day4 PRIVATE cxx_std_17)
target_include_directories(day4 PRIVATE "${PROJECT_SOURCE_DIR}")
