cmake_minimum_required(VERSION 3.20)

project(backtesting_engine VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(backtest_core
    src/bar_stream.cpp
    src/csv_loader.cpp
    src/engine.cpp
    src/event_queue.cpp
    src/execution.cpp
    src/portfolio.cpp
    src/strategies.cpp
)

target_include_directories(backtest_core
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(backtest_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(backtest_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(backtest_cli
    src/main.cpp
)

target_link_libraries(backtest_cli PRIVATE backtest_core)

enable_testing()

add_executable(backtest_tests
    tests/backtest_tests.cpp
)

target_link_libraries(backtest_tests PRIVATE backtest_core)

add_test(NAME backtest_tests COMMAND backtest_tests)
