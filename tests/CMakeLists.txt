# SPDX-License-Identifier: MIT
if(NOT TARGET gtest_main)
    set(CNAUI_GOOGLETEST_ROOT "${PROJECT_SOURCE_DIR}/../cna/vendor/googletest" CACHE PATH "googletest checkout")
    if(EXISTS "${CNAUI_GOOGLETEST_ROOT}/CMakeLists.txt")
        set(INSTALL_GTEST OFF CACHE BOOL "Install googletest")
        add_subdirectory("${CNAUI_GOOGLETEST_ROOT}" googletest EXCLUDE_FROM_ALL)
    else()
        find_package(GTest REQUIRED)
    endif()
endif()
include(GoogleTest)

add_executable(cnaui_unit_tests
    unit/PropertyTests.cpp
    unit/CollectionTests.cpp
    unit/EventTests.cpp)
target_link_libraries(cnaui_unit_tests PRIVATE cnaui::base gtest_main cnaui_build_flags)
gtest_discover_tests(cnaui_unit_tests)
