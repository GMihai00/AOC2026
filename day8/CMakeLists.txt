add_library(day8 MODULE sol.cpp)
target_compile_features(day8 PRIVATE cxx_std_17)
target_include_directories(day8 PRIVATE "${PROJECT_SOURCE_DIR}")
