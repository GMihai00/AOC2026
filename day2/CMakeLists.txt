add_library(day2 MODULE sol.cpp)
target_compile_features(day2 PRIVATE cxx_std_17)
target_include_directories(day2 PRIVATE "${PROJECT_SOURCE_DIR}")