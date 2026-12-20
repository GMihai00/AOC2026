add_library(day5 MODULE sol.cpp)
target_compile_features(day5 PRIVATE cxx_std_17)
target_include_directories(day5 PRIVATE "${PROJECT_SOURCE_DIR}")
