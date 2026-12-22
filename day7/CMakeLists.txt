add_library(day7 MODULE sol.cpp)
target_compile_features(day7 PRIVATE cxx_std_17)
target_include_directories(day7 PRIVATE "${PROJECT_SOURCE_DIR}")
