add_library(day@DAY@ MODULE sol.cpp)
target_compile_features(day@DAY@ PRIVATE cxx_std_17)
target_include_directories(day@DAY@ PRIVATE "${PROJECT_SOURCE_DIR}")
