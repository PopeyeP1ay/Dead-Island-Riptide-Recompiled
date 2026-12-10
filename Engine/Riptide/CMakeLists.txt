# Riptide - ReXGlue Recompiled Project
#
# The SDK package provides rexglue_project and the rexglue_setup_* functions.

cmake_minimum_required(VERSION 3.25)
project(Riptide LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (REXSDK_DIR)
  add_subdirectory("${REXSDK_DIR}" rexglue-sdk)
else ()
  find_package(rexglue 0.14.0 REQUIRED CONFIG)
endif ()
rexglue_project(Riptide OUTPUT_DIR generated/default)

# Host sources. src/main.cpp stays on the executable.
set(RIPTIDE_HOST_SOURCES src/Riptide_hooks.cpp)

# OBJECT and never STATIC, an archive drops the REX_EXPORT symbols.
add_library(Riptide_common OBJECT ${RIPTIDE_HOST_SOURCES})
rexglue_setup_host_library(Riptide_common)

if (WIN32)
  add_executable(Riptide WIN32 src/main.cpp)
else ()
  add_executable(Riptide src/main.cpp)
endif ()

rexglue_setup_target(Riptide)
target_link_libraries(Riptide PRIVATE Riptide_common)
