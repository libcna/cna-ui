# SPDX-License-Identifier: MIT
cnaui_add_module(cna
    SOURCES src/CnaRenderer.cpp src/CnaPlatform.cpp src/CnaToolkit.cpp src/InputPump.cpp src/UiComponent.cpp
    PUBLIC cnaui::application CNA)
# Application::launch() needs a toolkit; this module is the one that has it. The two static
# libraries depend on each other, which CMake allows.
target_link_libraries(cnaui_application INTERFACE cnaui_cna)

# The sound of CNA for cnaui::media, which needs an implementation in the same way.
cnaui_add_module(cna_media
    SOURCES src/CnaAudio.cpp
    PUBLIC cnaui::media CNA)
target_link_libraries(cnaui_media INTERFACE cnaui_cna_media)
