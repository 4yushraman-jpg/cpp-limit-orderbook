cmake_minimum_required(VERSION 3.10)
project(OrderBook VERSION 1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

add_executable(engine main.cpp)

# Enable standard warnings (Catch bugs early)
target_compile_options(engine PRIVATE -Wall -Wextra -O3)

add_executable(benchmark benchmark.cpp)
target_compile_options(benchmark PRIVATE -Wall -Wextra -O3)

add_executable(benchmark_fast benchmark_fast.cpp)
target_compile_options(benchmark_fast PRIVATE -Wall -Wextra -O3)

add_executable(benchmark_pool benchmark_pool.cpp)
target_compile_options(benchmark_pool PRIVATE -Wall -Wextra -O3)

add_executable(benchmark_templates benchmark_templates.cpp)
target_compile_options(benchmark_templates PRIVATE -Wall -Wextra -O3)

add_executable(benchmark_optimized benchmark_optimized.cpp)
target_compile_options(benchmark_optimized PRIVATE -Wall -Wextra -O3)

add_executable(benchmark_jitter benchmark_jitter.cpp)
target_compile_options(benchmark_jitter PRIVATE -Wall -Wextra -O3 -pthread)