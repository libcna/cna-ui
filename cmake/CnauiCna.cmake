# SPDX-License-Identifier: MIT
# Makes CNA's umbrella target available. A game that already added CNA keeps its own configuration;
# a standalone CNAUI build adds the sibling checkout with a small UI-oriented configuration. Every
# value below is a default: a -D on the command line wins.
include_guard(GLOBAL)

if(NOT TARGET CNA)
    set(CNAUI_CNA_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../cna" CACHE PATH "CNA source checkout")
    if(NOT EXISTS "${CNAUI_CNA_ROOT}/CMakeLists.txt")
        message(FATAL_ERROR
            "CNAUI: CNA was not found at '${CNAUI_CNA_ROOT}'. Clone it next to this repository, pass "
            "-DCNAUI_CNA_ROOT=<path>, or build the backend-independent modules with -DCNAUI_BUILD_CNA=OFF.")
    endif()
    set(CNA_BUILD_TESTS OFF CACHE BOOL "Build CNA tests")
    set(CNA_BUILD_EXAMPLES OFF CACHE BOOL "Build CNA example applications")
    set(CNA_ENABLE_NET OFF CACHE BOOL "Build CNA networking")
    set(CNA_ENABLE_GAMER_SERVICES OFF CACHE BOOL "Build CNA GamerServices")
    set(CNA_ENABLE_VIDEO OFF CACHE STRING "FFmpeg video playback")
    set(CNA_ENABLE_WAVEBANK_CODECS OFF CACHE STRING "FFmpeg WaveBank codecs")
    set(CNA_ENABLE_FONT_PIPELINE OFF CACHE STRING "SpriteFont source pipeline")
    set(EASYGL_BUILD_TESTS OFF CACHE BOOL "Build easy-gl tests")
    set(EASYGL_BUILD_EXAMPLES OFF CACHE BOOL "Build easy-gl examples")
    # SOFTWARE is linked beside the native renderer so the rendering tests produce the same pixels
    # on every machine.
    if(CNAUI_BUILD_TESTS AND NOT DEFINED CNA_GRAPHICS_RENDERERS AND NOT DEFINED CNA_GRAPHICS_RENDERER)
        set(CNA_GRAPHICS_RENDERER OPENGLES3 CACHE STRING "Default CNA renderer")
        set(CNA_GRAPHICS_RENDERERS "OPENGLES3;SOFTWARE" CACHE STRING "Linked CNA renderers")
    endif()
    # CNA would otherwise write its SDL build cache into its own checkout.
    set(CNA_SDL_PREBUILT_ROOT "${CMAKE_BINARY_DIR}/cna-sdl-prebuilt" CACHE PATH "CNA's SDL build cache")
    add_subdirectory("${CNAUI_CNA_ROOT}" CNA EXCLUDE_FROM_ALL SYSTEM)
endif()

# Makes an application of CNAUI a page when the build is for the web (Emscripten): an .html file
# beside its .js and .wasm, a heap that grows, and the browser context that CNA's renderer needs.
# RESOURCES puts directories into the browser's file system under the same paths, so that an
# application finds its files where it finds them natively. Does nothing in other builds.
set(CNAUI_WEB_SHELL "${CMAKE_CURRENT_LIST_DIR}/cnaui-web-shell.html" CACHE FILEPATH "The page around a CNAUI application on the web")
function(cnaui_web_application target)
    if(NOT EMSCRIPTEN)
        return()
    endif()
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "RESOURCES")
    set_target_properties(${target} PROPERTIES SUFFIX ".html")
    target_link_options(${target} PRIVATE -sALLOW_MEMORY_GROWTH=1
        "SHELL:--shell-file ${CNAUI_WEB_SHELL}")
    set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS "${CNAUI_WEB_SHELL}")
    if(COMMAND cna_apply_emscripten_renderer_link_contract)
        cna_apply_emscripten_renderer_link_contract(${target})
    endif()
    foreach(dir IN LISTS arg_RESOURCES)
        target_link_options(${target} PRIVATE "SHELL:--preload-file ${dir}@${dir}")
    endforeach()
endfunction()
