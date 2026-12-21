# SPDX-License-Identifier: MIT
# Compiler policy shared by every CNAUI target. It is attached to our own targets only, never to
# dependencies or to consumers.
include_guard(GLOBAL)

add_library(cnaui_build_flags INTERFACE)
if(MSVC)
    target_compile_options(cnaui_build_flags INTERFACE /W4 /utf-8 $<$<BOOL:${CNAUI_WARNINGS_AS_ERRORS}>:/WX>)
else()
    target_compile_options(cnaui_build_flags INTERFACE
        $<$<COMPILE_LANGUAGE:CXX>:-Wall -Wextra -Wpedantic -Wshadow -Wnon-virtual-dtor -Woverloaded-virtual>
        $<$<BOOL:${CNAUI_WARNINGS_AS_ERRORS}>:-Werror>)
endif()
if(CNAUI_SANITIZE)
    target_compile_options(cnaui_build_flags INTERFACE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(cnaui_build_flags INTERFACE -fsanitize=address,undefined)
endif()

# cnaui_add_module(<name> SOURCES ... [PUBLIC deps...] [PRIVATE deps...])
# Creates the static library cnaui_<name> with the alias cnaui::<name>. Public headers live in
# include/CNAUI, private ones next to the sources in src/.
function(cnaui_add_module name)
    cmake_parse_arguments(ARG "" "" "SOURCES;PUBLIC;PRIVATE" ${ARGN})
    set(target cnaui_${name})
    add_library(${target} STATIC ${ARG_SOURCES})
    add_library(cnaui::${name} ALIAS ${target})
    set_target_properties(${target} PROPERTIES EXPORT_NAME ${name} POSITION_INDEPENDENT_CODE ON)
    target_compile_features(${target} PUBLIC cxx_std_23)
    target_include_directories(${target}
        PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> $<INSTALL_INTERFACE:include>
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(${target} PUBLIC ${ARG_PUBLIC} PRIVATE ${ARG_PRIVATE} $<BUILD_INTERFACE:cnaui_build_flags>)
endfunction()
