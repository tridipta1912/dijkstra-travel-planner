cmake_minimum_required(VERSION 3.16)
project(dijkstra_planner VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(planner_core STATIC
    src/Graph.cpp
    src/Dijkstra.cpp
    src/CSVReader.cpp
    src/TravelPlanner.cpp
)

add_executable(planner_cli app/main.cpp)
target_link_libraries(planner_cli PRIVATE planner_core)

enable_testing()

foreach(test_name
    test_graph_upsert
    test_dijkstra_oracle
    test_cache_invalidation
    test_reproducibility
)
    add_executable(${test_name} tests/${test_name}.cpp)
    target_link_libraries(${test_name} PRIVATE planner_core)
    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()
