add_library(day6 MODULE sol.cpp)
target_compile_features(day6 PRIVATE cxx_std_17)
target_include_directories(day6 PRIVATE "${PROJECT_SOURCE_DIR}")
