cmake_minimum_required(VERSION 3.14)
project(DynamicShortestPath LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler warnings
if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -O2)
endif()

include_directories(include)

set(SOURCES
    src/Graph.cpp
    src/DijkstraEngine.cpp
    src/main.cpp
)

add_executable(dsp ${SOURCES})

# Optional: install target
install(TARGETS dsp DESTINATION bin)
