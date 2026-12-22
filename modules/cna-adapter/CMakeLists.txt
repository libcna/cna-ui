# SPDX-License-Identifier: MIT
cnaui_add_module(cna
    SOURCES src/CnaRenderer.cpp src/CnaPlatform.cpp src/CnaToolkit.cpp src/InputPump.cpp src/NativeWindows.cpp src/PlatformProxy.cpp
            src/StageWindow.cpp src/UiComponent.cpp
    PUBLIC cnaui::application CNA)
# CNA cannot move or raise a window, or make one belong to another. Where its platform is SDL3 the
# adapter asks SDL, which CNA has loaded anyway; see docs/decisions/0015-native-windows.md.
find_package(SDL3 CONFIG QUIET)
if(TARGET SDL3::SDL3)
    target_link_libraries(cnaui_cna PRIVATE SDL3::SDL3)
    target_compile_definitions(cnaui_cna PRIVATE CNAUI_CNA_HAS_SDL3=1)
    message(STATUS "CNAUI: native windows are moved and raised through SDL3")
else()
    message(STATUS "CNAUI: SDL3 not found; native windows cannot be moved after they are shown")
endif()

# Application::launch() needs a toolkit; this module is the one that has it. The two static
# libraries depend on each other, which CMake allows.
target_link_libraries(cnaui_application INTERFACE cnaui_cna)

# The sound of CNA for cnaui::media, which needs an implementation in the same way.
cnaui_add_module(cna_media
    SOURCES src/CnaAudio.cpp
    PUBLIC cnaui::media CNA)
target_link_libraries(cnaui_media INTERFACE cnaui_cna_media)
