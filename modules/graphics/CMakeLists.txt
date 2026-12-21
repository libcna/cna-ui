# SPDX-License-Identifier: MIT
cnaui_add_module(graphics
    SOURCES
        src/render/DrawList.cpp src/render/Path2D.cpp src/render/PathRasterizer.cpp src/render/RenderCache.cpp
        src/render/Painter.cpp
        src/scene/Transform.cpp src/scene/Paint.cpp src/scene/Image.cpp
        src/text/FontFace.cpp
    PUBLIC cnaui::base
    PRIVATE Freetype::Freetype $<BUILD_INTERFACE:cnaui_harfbuzz>)
target_include_directories(cnaui_graphics SYSTEM PRIVATE "${PROJECT_SOURCE_DIR}/third_party/stb")
