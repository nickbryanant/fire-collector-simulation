cmake_minimum_required(VERSION 3.14)
project(AlgoProject LANGUAGES C)

set(CMAKE_C_STANDARD 99)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)   # the exhaustive test wants optimisation
endif()
add_compile_options(-Wall -Wextra -UNDEBUG)   # keep assert() on in every build type

# The path-finding library (also compiled to WebAssembly for the web simulator)
add_library(algo STATIC algo.c utils.c)

# Same library with the buffer high-water mark recorded, for the exhaustive tests
add_library(algo_stats STATIC algo.c utils.c)
target_compile_definitions(algo_stats PRIVATE ALGO_STATS)

# Same, built for 3 flames per lookout (the alternative strategy)
add_library(algo_stats3 STATIC algo.c utils.c)
target_compile_definitions(algo_stats3 PUBLIC FLAMES_PER_LOOKOUT=3 PRIVATE ALGO_STATS)

enable_testing()
foreach(t test_bfs test_queue test_stack test_pathfind)
  add_executable(${t} ${t}.c)
  target_link_libraries(${t} PRIVATE algo)
  add_test(NAME ${t} COMMAND ${t})
endforeach()

add_executable(test_exhaustive test_exhaustive.c)
target_link_libraries(test_exhaustive PRIVATE algo_stats)
add_test(NAME test_exhaustive COMMAND test_exhaustive)

add_executable(test_exhaustive_3 test_exhaustive.c)
target_link_libraries(test_exhaustive_3 PRIVATE algo_stats3)
add_test(NAME test_exhaustive_3 COMMAND test_exhaustive_3)
