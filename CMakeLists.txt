cmake_minimum_required(VERSION 3.16)
project(GPUQueue LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(gpuqueue
    src/main.cpp
    src/loader.cpp
    src/analyzer.cpp
    src/scheduler.cpp
    src/simulator.cpp
    src/metrics.cpp
    src/exporter.cpp
)

target_include_directories(gpuqueue PRIVATE include)
target_compile_options(gpuqueue PRIVATE -Wall -Wextra)