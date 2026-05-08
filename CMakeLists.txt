cmake_minimum_required(VERSION 3.14)
project(query-optimizer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(${PROJECT_SOURCE_DIR}/include)

set(SOURCES
    main.cpp
    src/parser.cpp
    src/buffer_pool.cpp
    src/cost_estimator.cpp
    src/join_algorithms.cpp
    src/greedy_optimizer.cpp
    src/selinger_optimizer.cpp
    src/reporter.cpp
    src/selectivity_estimator.cpp
)

add_executable(query-optimizer ${SOURCES})
