cmake_minimum_required(VERSION 3.20)

project(librecomp)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_CXX_EXTENSIONS OFF)

# Define the library
add_library(librecomp STATIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ai.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/audio_uaf_protect.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/cont.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/cosim_state.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/dp.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/eep.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/euc-jp.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/files.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/flash.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/gbcart.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/gbpak.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/heap.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/math_routines.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/mips_interp.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/mods.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/mod_events.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/mod_hooks.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/mod_manifest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/mod_config_api.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/overlays.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pak.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pi.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/print.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/recomp.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/rsp.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/si_joybus.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/sp.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ultra_stubs.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ultra_translation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/vi.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../thirdparty/o1heap/o1heap/o1heap.c"
)

target_include_directories(librecomp PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/../ultramodern/include"
    "${PROJECT_SOURCE_DIR}/../thirdparty"
    "${PROJECT_SOURCE_DIR}/../thirdparty/concurrentqueue"
    "${PROJECT_SOURCE_DIR}/../thirdparty/o1heap"
)
target_include_directories(librecomp PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include/librecomp"
)

target_compile_options(librecomp PRIVATE
#    -Wall
#    -Wextra
    -Wno-unused-parameter
)

# Dev-only tcc validation/demo harness (PSR_TCC_AB shadow-diff vs the static
# clang build + PSR_TCC_RUN force-execute). NOT a production path: it replaces
# static functions with tcc twins / double-runs them to compare. Compiled out by
# default; configure with -DPSR_TCC_DEV_TOOLS=ON to validate the tcc backend.
option(PSR_TCC_DEV_TOOLS "Build the tcc-vs-static A/B + force-run validation harness (dev only)" OFF)
if (PSR_TCC_DEV_TOOLS)
    target_compile_definitions(librecomp PRIVATE PSR_TCC_DEV_TOOLS=1)
    message(STATUS "librecomp: PSR_TCC_DEV_TOOLS=ON — tcc A/B + force-run harness compiled in (dev only)")
endif()

# Dev-only divergence tooling (force-interpret a fragment, static-vs-interp
# localizer). Like WITH_ARES_BRIDGE, this is a debugging aid that must NOT ship
# in production: default OFF => PSR_DIVERGENCE_TOOLS undefined => the hooks
# compile out to nothing. Devs enable with -DWITH_DEV_DIVERGENCE=ON. PUBLIC so
# the app's debug server can gate matching commands on the same macro.
option(WITH_DEV_DIVERGENCE "Build dev-only static-vs-interp divergence tooling" OFF)
if (WITH_DEV_DIVERGENCE)
    target_compile_definitions(librecomp PUBLIC PSR_DIVERGENCE_TOOLS)
endif()

# Dev-only tcc validation/demo harness (PSR_TCC_AB shadow-diff vs the static
# clang build + PSR_TCC_RUN force-execute). NOT a production path: it replaces
# static functions with tcc twins / double-runs them to compare. Compiled out by
# default; configure with -DPSR_TCC_DEV_TOOLS=ON to validate the tcc backend.
option(PSR_TCC_DEV_TOOLS "Build the tcc-vs-static A/B + force-run validation harness (dev only)" OFF)
if (PSR_TCC_DEV_TOOLS)
    target_compile_definitions(librecomp PRIVATE PSR_TCC_DEV_TOOLS=1)
    message(STATUS "librecomp: PSR_TCC_DEV_TOOLS=ON — tcc A/B + force-run harness compiled in (dev only)")
endif()

# For programs that may only write the files they were told to write.
option(RECOMP_NO_DIAGNOSTIC_FILES "Never create log, dump or manifest files" OFF)
if (RECOMP_NO_DIAGNOSTIC_FILES)
    target_compile_definitions(librecomp PUBLIC RECOMP_NO_DIAGNOSTIC_FILES)
    target_compile_definitions(ultramodern PUBLIC RECOMP_NO_DIAGNOSTIC_FILES)
endif()

# Without TinyCC, functions the static build missed run in the interpreter, and
# libtcc is never loaded, even when one lies beside the program.
option(RECOMP_NO_TCC "Never load libtcc for functions missing from the static build" OFF)
if (RECOMP_NO_TCC)
    target_compile_definitions(librecomp PRIVATE RECOMP_NO_TCC)
endif()

if (WIN32)
    add_compile_definitions(NOMINMAX)
endif()

add_subdirectory(${PROJECT_SOURCE_DIR}/../thirdparty/miniz ${CMAKE_CURRENT_BINARY_DIR}/miniz)
add_subdirectory(${PROJECT_SOURCE_DIR}/../N64Recomp ${CMAKE_CURRENT_BINARY_DIR}/N64Recomp EXCLUDE_FROM_ALL)

target_link_libraries(librecomp PRIVATE ultramodern N64Recomp LiveRecomp)
target_link_libraries(librecomp PUBLIC miniz)
