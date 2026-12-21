# SPDX-License-Identifier: MIT
cnaui_add_module(cna
    SOURCES src/CnaRenderer.cpp src/CnaPlatform.cpp src/CnaToolkit.cpp src/InputPump.cpp src/UiComponent.cpp
    PUBLIC cnaui::application CNA)
# Application::launch() needs a toolkit; this module is the one that has it. The two static
# libraries depend on each other, which CMake allows.
target_link_libraries(cnaui_application INTERFACE cnaui_cna)
