# The Android app's native library (docs/PORT.md 0.9): the game as wasm2c's C (port/wasm/build.py --until w2c) with its
# host, the viewer and SDL2 from its source release.  Used by app/build.gradle.
cmake_minimum_required(VERSION 3.22)
project(tomba2_android C CXX)
set(CMAKE_BUILD_TYPE Release)
get_filename_component(PORT ${CMAKE_CURRENT_SOURCE_DIR}/.. ABSOLUTE)
set(W2C "${PORT}/../build/wasm/w2c" CACHE PATH "wasm2c's output")
set(SDL2_SOURCE "" CACHE PATH "an SDL2 2.30.x source tree")
file(GLOB W2C_SOURCES ${W2C}/*.c)
if(NOT W2C_SOURCES)
  message(FATAL_ERROR "no C in ${W2C}: python3 port/wasm/build.py --until w2c")
endif()
add_link_options(-Wl,-z,max-page-size=16384)          # Android 15 devices with 16 KB pages
set(SDL_STATIC OFF CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
add_subdirectory(${SDL2_SOURCE} SDL2 EXCLUDE_FROM_ALL)
add_library(main SHARED app_main.c ${PORT}/tools/view/tomba2_view.c ${PORT}/wasm/host.c ${W2C_SOURCES})
target_include_directories(main PRIVATE ${W2C})
target_compile_options(main PRIVATE -O2 -g0 -w -fno-strict-aliasing -fwrapv -ffp-contract=off)
target_compile_definitions(main PRIVATE WASM_RT_NONCONFORMING_UNCHECKED_STACK_EXHAUSTION=1 WASM_RT_SKIP_SIGNAL_RECOVERY=1
  WASM_RT_TRAP_HANDLER=port_w2c_trap)
target_link_libraries(main PRIVATE SDL2::SDL2 log dl m)

# the launcher's reader of .7z and .chd discs, in a library of its own: the launcher's process does not load the game
set(CHDR ${PORT}/third_party/libchdr)
add_library(disc SHARED ${PORT}/tools/unpack/unpack.c ${PORT}/third_party/lzma-7z/lzma7z.c ${CHDR}/unity.c ${CHDR}/src/libchdr_codec_avhuff.c)
target_include_directories(disc PRIVATE ${CHDR}/include)
target_compile_definitions(disc PRIVATE ZSTD_DISABLE_ASM)          # no _FILE_OFFSET_BITS=64: Android 6 has no 64-bit fseeko for 32-bit code
target_compile_options(disc PRIVATE -O2 -g0 -w -fvisibility=hidden)

# the launcher's shader previews: the viewer's engine without a window
add_library(shader SHARED shader_preview.c)
target_compile_options(shader PRIVATE -O2 -g0 -w -fvisibility=hidden)
target_link_libraries(shader PRIVATE EGL log dl m)
