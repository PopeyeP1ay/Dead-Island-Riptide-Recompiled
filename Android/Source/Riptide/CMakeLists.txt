
set(GAME_ROOT "/mnt/e/DeadIslandRiptideXbox360/Engine/Riptide")
set(GEN "${GAME_ROOT}/generated/default")
if(NOT DEFINED RIPTIDE_ANDROID_OUTPUT_DIRECTORY)
    set(RIPTIDE_ANDROID_OUTPUT_DIRECTORY "/mnt/e/DeadIslandRiptideXbox360/Android/Build/Engine015")
endif()

file(GLOB GAME_SOURCES CONFIGURE_DEPENDS "${GEN}/*.cpp")

add_library(RiptideAndroid SHARED
    ${GAME_SOURCES}
    "${GAME_ROOT}/src/main.cpp"
    "${GAME_ROOT}/src/Riptide_hooks.cpp"
)

target_include_directories(RiptideAndroid PRIVATE
    "${GAME_ROOT}"
    "${GAME_ROOT}/src"
    "${GAME_ROOT}/generated"
    "${GEN}"
)

target_link_libraries(RiptideAndroid PRIVATE rex::sdk)

target_compile_options(RiptideAndroid PRIVATE
    -O2
    -g0
    -fasynchronous-unwind-tables
    -fno-strict-aliasing
    -Wno-error
)

target_precompile_headers(RiptideAndroid PRIVATE
    "${GEN}/Riptide_pch.h"
)

target_link_options(RiptideAndroid PRIVATE
    -Wl,--no-undefined
)

set_target_properties(RiptideAndroid PROPERTIES
    OUTPUT_NAME "Riptide"
    POSITION_INDEPENDENT_CODE ON
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    LIBRARY_OUTPUT_DIRECTORY "${RIPTIDE_ANDROID_OUTPUT_DIRECTORY}"
)
