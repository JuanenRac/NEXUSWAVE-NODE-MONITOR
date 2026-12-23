# NEXUSWAVE-NODE-MONITOR ESP-IDF project: the common base only. Not yet run on a board.
# Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
cmake_minimum_required(VERSION 3.16)
# The firmware version is the project's: it is read from nexuswave.project.json.
file(READ "${CMAKE_CURRENT_LIST_DIR}/../nexuswave.project.json" NEXUSWAVE_MANIFEST)
string(REGEX MATCH "\"version\"[ \t]*:[ \t]*\"([0-9]+\\.[0-9]+\\.[0-9]+)\"" NEXUSWAVE_VERSION_MATCH "${NEXUSWAVE_MANIFEST}")
set(PROJECT_VER "${CMAKE_MATCH_1}")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(nexuswave_node_monitor)
