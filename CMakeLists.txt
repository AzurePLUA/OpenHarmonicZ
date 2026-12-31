# Cross platform build skeleton for the port branches.
# main stays on build.cmd for Windows. This file grows phase by phase and
# PORTING.md on this branch holds the plan and the parity rules.

cmake_minimum_required(VERSION 3.24)
project(OpenHarmonic LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Phase 1: the sample baker. Plain C++ apart from one safe file open call,
# which the port swaps for a shim or standard C++.
add_executable(makebank tools/makebank.cpp)
target_include_directories(makebank PRIVATE src)

# Phase 1: the synth core. Portable already. bank.h only describes layout,
# the baked bytes arrive with the module in a later phase.
add_library(oh-core STATIC src/audio/synth.cpp)
target_include_directories(oh-core PRIVATE src vendor)

# Baking the samples is a build step, not a guess. Wire the checksum gate
# from PORTING.md before trusting any baked bytes on this platform.
add_custom_target(bank
    COMMAND makebank
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    DEPENDS makebank)