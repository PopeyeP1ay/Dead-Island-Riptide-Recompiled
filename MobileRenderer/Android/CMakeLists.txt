if(NOT ANDROID OR NOT TARGET Diligent-GraphicsEngineVk-static)
  message(FATAL_ERROR "The SDL2/Diligent foundation APK must be configured for Android after DiligentCore Vulkan")
endif()

set(SDL2_ROOT "${CMAKE_CURRENT_LIST_DIR}/../thirdparty/SDL2-2.32.10")
set(SDL2_ARM64_LIBRARY "${CMAKE_CURRENT_LIST_DIR}/../Build/SDL2-arm64/libSDL2.so"
    CACHE FILEPATH "SDL2 2.32.10 arm64-v8a shared library")
if(NOT EXISTS "${SDL2_ARM64_LIBRARY}")
  message(FATAL_ERROR "Build SDL2 2.32.10 first: ${SDL2_ARM64_LIBRARY}")
endif()

add_library(mobile_renderer_sdl2 SHARED IMPORTED GLOBAL)
set_target_properties(mobile_renderer_sdl2 PROPERTIES IMPORTED_LOCATION "${SDL2_ARM64_LIBRARY}")

find_program(MOBILE_RENDERER_GLSLANG_VALIDATOR glslangValidator REQUIRED)
set(SHADER_OUT "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(MAKE_DIRECTORY "${SHADER_OUT}")
set(SHADER_FILES)
foreach(stage vert frag)
  add_custom_command(
    OUTPUT "${SHADER_OUT}/textured.${stage}.spv"
    COMMAND "${MOBILE_RENDERER_GLSLANG_VALIDATOR}" -V --target-env vulkan1.1
            "${CMAKE_CURRENT_LIST_DIR}/shaders/textured.${stage}" -o "${SHADER_OUT}/textured.${stage}.spv"
    DEPENDS "${CMAKE_CURRENT_LIST_DIR}/shaders/textured.${stage}"
    VERBATIM)
  list(APPEND SHADER_FILES "${SHADER_OUT}/textured.${stage}.spv")
endforeach()
add_custom_command(
  OUTPUT "${SHADER_OUT}/embedded_shaders.h"
  COMMAND "${CMAKE_COMMAND}"
          "-DVERT=${SHADER_OUT}/textured.vert.spv"
          "-DFRAG=${SHADER_OUT}/textured.frag.spv"
          "-DOUT=${SHADER_OUT}/embedded_shaders.h"
          -P "${CMAKE_CURRENT_LIST_DIR}/EmbedSpirv.cmake"
  DEPENDS ${SHADER_FILES} "${CMAKE_CURRENT_LIST_DIR}/EmbedSpirv.cmake"
  VERBATIM)

add_library(main SHARED src/foundation_main.cpp "${SHADER_OUT}/embedded_shaders.h")
target_include_directories(main PRIVATE
  "${SDL2_ROOT}/include"
  "${SHADER_OUT}"
  "${CMAKE_CURRENT_LIST_DIR}/../include")
target_compile_features(main PRIVATE cxx_std_20)
target_compile_definitions(main PRIVATE SDL_MAIN_HANDLED)
target_link_libraries(main PRIVATE
  mobile_renderer_sdl2
  riptide_mobile_renderer_platform
  Diligent-GraphicsEngineVk-static
  Diligent-GraphicsEngineVkInterface
  Diligent-GraphicsEngineInterface
  Diligent-GraphicsAccessories
  Diligent-PlatformInterface
  Diligent-Common
  android log dl vulkan)
set_target_properties(main PROPERTIES OUTPUT_NAME main)

