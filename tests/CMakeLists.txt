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

# The simulated readings and alarms the node gives to the server and to its panel.
add_executable(test_link_app test_link_app.cpp)
target_compile_definitions(test_link_app PRIVATE NEXUSWAVE_CONFIG_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../config")
add_test(NAME link_app COMMAND test_link_app)

# The MPX analyser and RDS decoder, fed with the composite generator of the DSP library (core/dsp, see audio_dsp.lock).
add_executable(test_mpx_analyzer test_mpx_analyzer.cpp)
add_test(NAME mpx_analyzer COMMAND test_mpx_analyzer)

# The analyser on a PC, on a file or on a simulated signal.
add_executable(mpx_monitor ../tools/mpx_monitor.cpp)
add_test(NAME mpx_monitor COMMAND mpx_monitor --simulate silence --seconds 6 --config "${CMAKE_CURRENT_SOURCE_DIR}/../config")
# Both process whole seconds of samples, so they are optimised; GCC then warns wrongly about the empty std::optional of
# the silence detector.
target_compile_options(test_mpx_analyzer PRIVATE -O2)
target_compile_options(mpx_monitor PRIVATE -O2 -Wno-maybe-uninitialized)
