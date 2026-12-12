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

# The mobile NativeXRenderer experiment is opt-in and lives in a separate build
# directory. The released Xenos configuration remains the default.
option(RIPTIDE_BUILD_NATIVE_X_EXPERIMENT "Build the isolated MobileRenderer NativeXRenderer backend" OFF)
option(RIPTIDE_NATIVE_X_TRACE "Enable a short XDK call trace in the experimental NativeX APK" OFF)
if (RIPTIDE_BUILD_NATIVE_X_EXPERIMENT)
  add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../MobileRenderer" mobile-renderer)
  target_link_libraries(Riptide_common PRIVATE native_x_renderer)
  target_compile_definitions(Riptide_common PRIVATE RIPTIDE_MOBILE_RENDERER_EXPERIMENT=1)
  target_link_libraries(Riptide PRIVATE native_x_renderer riptide_mobile_renderer_platform)
  target_compile_definitions(Riptide PRIVATE RIPTIDE_MOBILE_RENDERER_EXPERIMENT=1)

  # The SDK may also have created the Android game target while it was added
  # above. Link the same isolated renderer into that target, without changing
  # the normal Android/Xenos build when the experiment is off.
  if (TARGET RiptideAndroid)
    target_link_libraries(RiptideAndroid PRIVATE native_x_renderer riptide_mobile_renderer_platform)
    target_compile_definitions(RiptideAndroid PRIVATE RIPTIDE_MOBILE_RENDERER_EXPERIMENT=1)
    if (RIPTIDE_NATIVE_X_TRACE)
      target_compile_definitions(RiptideAndroid PRIVATE RIPTIDE_NATIVE_X_TRACE=1)
    endif ()
  endif ()
endif ()
