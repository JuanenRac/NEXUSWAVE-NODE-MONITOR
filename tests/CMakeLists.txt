# NEXUSWAVE-NODE-MONITOR host tests: the hardware-independent core, built with any C++17 compiler.
# Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
cmake_minimum_required(VERSION 3.16)
project(nexuswave_node_monitor_host_tests CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra -Wpedantic -Werror)

add_executable(test_core test_core.cpp)

enable_testing()
add_test(NAME core COMMAND test_core)

add_executable(test_thresholds test_thresholds.cpp)
target_compile_definitions(test_thresholds PRIVATE NEXUSWAVE_CONFIG_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../config")
add_test(NAME thresholds COMMAND test_thresholds)

add_executable(test_limits test_limits.cpp)
add_test(NAME limits COMMAND test_limits)
