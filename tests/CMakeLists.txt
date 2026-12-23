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

add_executable(test_broadcast test_broadcast.cpp)
target_compile_definitions(test_broadcast PRIVATE NEXUSWAVE_CONFIG_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../config")
add_test(NAME broadcast COMMAND test_broadcast)

# The simulated node: prints telemetry messages of a scenario.
find_package(Threads REQUIRED)
add_executable(monitor_sim ../tools/monitor_sim.cpp)
target_link_libraries(monitor_sim PRIVATE Threads::Threads)
add_test(NAME monitor_sim COMMAND monitor_sim deviation 6 1000)

add_executable(test_limits test_limits.cpp)
add_test(NAME limits COMMAND test_limits)

# The common base (copied from NEXUSWAVE-FIRMWARE, see firmware_base.lock) on a simulated node.
add_executable(test_basics test_basics.cpp)
target_include_directories(test_basics PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../core/base")
add_test(NAME basics COMMAND test_basics)
