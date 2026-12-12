cmake_minimum_required(VERSION 3.25)

# This directory is added after Engine/Riptide has created its ReXGlue targets.
# It deliberately stays opt-in so the existing Xenos renderer/build is unchanged.
if(NOT TARGET rex::sdk OR NOT TARGET rexgpu-xenos-base)
  message(FATAL_ERROR
    "MobileRenderer must be added after ReXGlue 0.14.0 has created rex::sdk and rexgpu-xenos-base")
endif()

set(MOBILE_RENDERER_NATIVE_X_SOURCE
    "${CMAKE_CURRENT_LIST_DIR}/../Tools/NativeXRenderer-Experimental"
    CACHE PATH "Pinned NativeXRenderer source reused by MobileRenderer")

if(NOT EXISTS "${MOBILE_RENDERER_NATIVE_X_SOURCE}/CMakeLists.txt")
  message(FATAL_ERROR "NativeXRenderer source missing: ${MOBILE_RENDERER_NATIVE_X_SOURCE}")
endif()

# SDL2 is built by the standalone Android foundation app. The ReXGlue game keeps
# its existing SDL3 runtime; the two Java/JNI stacks are never loaded into one
# process until their lifecycle ownership is intentionally unified.
add_subdirectory("${MOBILE_RENDERER_NATIVE_X_SOURCE}" native-x-renderer)

add_library(riptide_mobile_renderer_platform STATIC
  src/android_window_lease.cpp)
target_include_directories(riptide_mobile_renderer_platform PUBLIC include)
target_compile_features(riptide_mobile_renderer_platform PUBLIC cxx_std_20)
target_link_libraries(riptide_mobile_renderer_platform PUBLIC android)

if(ANDROID)
  add_subdirectory(Android)
endif()

