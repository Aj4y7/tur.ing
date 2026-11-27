cmake_minimum_required(VERSION 3.16)
project(turing LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_FLAGS "-O3 -ffast-math -march=native")

find_package(SFML 3 REQUIRED COMPONENTS Graphics Window System)
find_package(OpenMP REQUIRED)

add_executable(turing src/main.cpp src/Turing.cpp)
target_include_directories(turing PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(turing PRIVATE
    SFML::Graphics
    SFML::Window
    SFML::System
    OpenMP::OpenMP_CXX
)

add_executable(bench src/bench.cpp src/Turing.cpp)
target_include_directories(bench PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(bench PRIVATE
    OpenMP::OpenMP_CXX
)
