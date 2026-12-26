# SPDX-License-Identifier: MIT
# The samples of CNAUI: one program with a page for each JavaFX class that CNAUI has (README.md).
file(GLOB CNAUI_SAMPLE_PAGES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/pages/*.cpp)
add_executable(cnaui_samples main.cpp Sample.cpp ${CNAUI_SAMPLE_PAGES})
target_include_directories(cnaui_samples PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(cnaui_samples PRIVATE cnaui::cnaui cnaui_build_flags)
set_target_properties(cnaui_samples PROPERTIES OUTPUT_NAME samples)
cna_deploy_runtime(cnaui_samples)
cnaui_web_application(cnaui_samples)

# Every page is made and shown for a few frames, in memory, without a display or sound.
if(CNAUI_BUILD_TESTS)
    add_test(NAME SamplesShowEveryPage COMMAND env CNA_GRAPHICS_RENDERER=SOFTWARE SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy $<TARGET_FILE:cnaui_samples> --all)
    set_tests_properties(SamplesShowEveryPage PROPERTIES PASS_REGULAR_EXPRESSION "failures 0" FAIL_REGULAR_EXPRESSION "FAILED" TIMEOUT 600)
endif()
