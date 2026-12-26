# SPDX-License-Identifier: MIT
cmake_minimum_required(VERSION 3.25)

project(CNAUI VERSION 0.1.0 DESCRIPTION "Native C++ JavaFX-inspired UI framework" LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# Programs that link libcna.so are linked with -z nocopyreloc, which needs position independent code.
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(CNAUI_BUILD_CNA "Build the CNA adapter (standalone applications and the in-game UiComponent)" ON)
option(CNAUI_BUILD_TESTS "Build the CNAUI tests" ${PROJECT_IS_TOP_LEVEL})
option(CNAUI_BUILD_EXAMPLES "Build the CNAUI example applications" ${PROJECT_IS_TOP_LEVEL})
option(CNAUI_WARNINGS_AS_ERRORS "Treat warnings in CNAUI's own code as errors" OFF)
option(CNAUI_SANITIZE "Build CNAUI's own targets with AddressSanitizer and UBSan" OFF)

include(cmake/CnauiTargets.cmake)
include(cmake/CnauiText.cmake)

if(CNAUI_BUILD_CNA)
    include(cmake/CnauiCna.cmake)
endif()

add_subdirectory(modules/base)
add_subdirectory(modules/graphics)
add_subdirectory(modules/controls)
add_subdirectory(modules/fxml)
add_subdirectory(modules/media)
add_subdirectory(modules/application)
if(CNAUI_BUILD_CNA)
    add_subdirectory(modules/cna-adapter)
endif()

# Everything an application needs.
add_library(cnaui INTERFACE)
add_library(cnaui::cnaui ALIAS cnaui)
target_link_libraries(cnaui INTERFACE cnaui::controls cnaui::fxml cnaui::media cnaui::application)
if(CNAUI_BUILD_CNA)
    target_link_libraries(cnaui INTERFACE cnaui::cna)
endif()

if(CNAUI_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
if(CNAUI_BUILD_EXAMPLES AND CNAUI_BUILD_CNA)
    add_subdirectory(examples)
    add_subdirectory(samples)
endif()
