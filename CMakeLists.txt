cmake_minimum_required(VERSION 3.16)
project(hello_cmake LANGUAGES CXX)

add_executable(hello_cmake main.cpp)
target_compile_features(hello_cmake PRIVATE cxx_std_17)
target_link_libraries(hello_cmake PRIVATE ${CMAKE_DL_LIBS})

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
add_subdirectory(day1)
add_subdirectory(day2)
add_subdirectory(day3)
add_subdirectory(day4)
add_subdirectory(day5)
add_dependencies(hello_cmake day1 day2 day3 day4 day5)
