# SPDX-License-Identifier: MIT
cnaui_add_module(cna
    SOURCES src/CnaRenderer.cpp src/CnaView.cpp src/MeshShader.cpp src/CnaPlatform.cpp src/CnaToolkit.cpp src/InputPump.cpp src/NativeWindows.cpp src/PlatformProxy.cpp
            src/PopupWindows.cpp src/StageWindow.cpp src/SystemClipboard.cpp src/UiComponent.cpp
    PUBLIC cnaui::application CNA)
# CNA cannot move or raise a window, or make one belong to another. Where its platform is SDL3 the
# adapter asks SDL, which it finds in the running program: see src/NativeWindows.cpp and
# docs/decisions/0015-native-windows.md. Nothing of SDL is needed to build.
target_link_libraries(cnaui_cna PRIVATE ${CMAKE_DL_LIBS})
# An application waits for its next frame inside its own loop, which a page can do only with Asyncify
# (docs/emscripten-mainloop-game-lifetime.md of CNA).
if(EMSCRIPTEN)
    target_link_libraries(cnaui_cna INTERFACE CNA::EmscriptenAsyncify)
endif()

# Application::launch() needs a toolkit; this module is the one that has it. The two static
# libraries depend on each other, which CMake allows.
target_link_libraries(cnaui_application INTERFACE cnaui_cna)

# The sound of CNA for cnaui::media, which needs an implementation in the same way.
cnaui_add_module(cna_media
    SOURCES src/CnaAudio.cpp
    PUBLIC cnaui::media CNA)
target_link_libraries(cnaui_media INTERFACE cnaui_cna_media)
