# SPDX-License-Identifier: MIT
# FreeType rasterizes glyphs and arbitrary paths; HarfBuzz shapes text (docs/decisions/0006).
include_guard(GLOBAL)

if(EMSCRIPTEN)
    # Emscripten's port, which brings its own zlib; it is built into Emscripten's cache when first used.
    if(NOT TARGET Freetype::Freetype)
        add_library(Freetype::Freetype INTERFACE IMPORTED)
        set_target_properties(Freetype::Freetype PROPERTIES
            INTERFACE_COMPILE_OPTIONS "-sUSE_FREETYPE=1" INTERFACE_LINK_OPTIONS "-sUSE_FREETYPE=1")
    endif()
else()
    find_package(Freetype REQUIRED)
endif()

set(CNAUI_HARFBUZZ_ROOT "$ENV{HOME}/deps/harfbuzz-10.2.0" CACHE PATH
    "HarfBuzz source checkout, used when no installed HarfBuzz development package is found")

if(NOT TARGET cnaui_harfbuzz)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(CNAUI_HB QUIET IMPORTED_TARGET harfbuzz)
    endif()
    if(CNAUI_HB_FOUND)
        add_library(cnaui_harfbuzz INTERFACE)
        target_link_libraries(cnaui_harfbuzz INTERFACE PkgConfig::CNAUI_HB)
        message(STATUS "CNAUI: HarfBuzz ${CNAUI_HB_VERSION} (installed)")
    elseif(EXISTS "${CNAUI_HARFBUZZ_ROOT}/src/harfbuzz.cc")
        # HarfBuzz ships an amalgamated translation unit; no nested build system is needed.
        add_library(cnaui_harfbuzz STATIC "${CNAUI_HARFBUZZ_ROOT}/src/harfbuzz.cc")
        target_include_directories(cnaui_harfbuzz SYSTEM PUBLIC "${CNAUI_HARFBUZZ_ROOT}/src")
        target_compile_definitions(cnaui_harfbuzz PRIVATE HAVE_FREETYPE=1 HB_NO_MT=1)
        target_link_libraries(cnaui_harfbuzz PUBLIC Freetype::Freetype)
        set_target_properties(cnaui_harfbuzz PROPERTIES POSITION_INDEPENDENT_CODE ON)
        message(STATUS "CNAUI: HarfBuzz from source (${CNAUI_HARFBUZZ_ROOT})")
    else()
        message(FATAL_ERROR
            "CNAUI: HarfBuzz was not found. Install its development package (libharfbuzz-dev) or "
            "point -DCNAUI_HARFBUZZ_ROOT at a source checkout:\n"
            "  git clone --depth 1 --branch 10.2.0 https://github.com/harfbuzz/harfbuzz ~/deps/harfbuzz-10.2.0")
    endif()
endif()
