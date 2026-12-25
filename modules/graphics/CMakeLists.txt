# SPDX-License-Identifier: MIT
cnaui_add_module(graphics
    SOURCES
        src/render/DrawList.cpp src/render/Path2D.cpp src/render/SvgPath.cpp src/render/PathArea.cpp src/render/PathRasterizer.cpp src/render/RenderCache.cpp
        src/render/Painter.cpp src/render/Projection.cpp src/render/SoftwareRenderer.cpp src/scene/Pixels.cpp
        src/animation/Animation.cpp src/animation/Transitions.cpp
        src/concurrent/Worker.cpp
        src/effect/Effects.cpp
        src/css/CssParser.cpp src/css/StyleConverter.cpp src/css/StyleEngine.cpp
        src/layout/Boxes.cpp src/layout/GridPane.cpp src/layout/Panes.cpp src/layout/Region.cpp
        src/scene/Canvas.cpp src/scene/ClipboardExchange.cpp src/scene/Cursor.cpp src/scene/DragGesture.cpp src/scene/Image.cpp src/scene/ImageView.cpp src/scene/Input.cpp src/scene/Node.cpp src/scene/Paint.cpp src/scene/Parent.cpp
        src/scene/Robot.cpp src/scene/Scene.cpp src/scene/SubScene.cpp src/scene/SpaceRenderer.cpp src/scene/Shape3D.cpp src/scene/TriangleMesh.cpp src/scene/Material.cpp src/scene/Lights.cpp src/scene/Transform.cpp src/scene/ValueTexts.cpp src/scene/TouchGestures.cpp src/scene/UiHost.cpp src/scene/UiThread.cpp src/scene/Window.cpp
        src/text/BundledFonts.cpp src/text/FontDatabase.cpp src/text/FontFace.cpp src/text/TextLayout.cpp
        src/text/TextNodes.cpp src/text/Unicode.cpp
        src/shape/Shapes.cpp
    PUBLIC cnaui::base
    PRIVATE Freetype::Freetype $<BUILD_INTERFACE:cnaui_harfbuzz>)
target_include_directories(cnaui_graphics SYSTEM PRIVATE "${PROJECT_SOURCE_DIR}/third_party/stb")
set(fonts "${PROJECT_SOURCE_DIR}/third_party/dejavu")
set_source_files_properties(src/text/BundledFonts.cpp PROPERTIES
    COMPILE_DEFINITIONS "CNAUI_FONT_DIR=\"${fonts}\""
    OBJECT_DEPENDS "${fonts}/DejaVuSans.ttf;${fonts}/DejaVuSans-Bold.ttf")
if(EMSCRIPTEN)
    # WebAssembly has no assembler that includes a file; the compiler embeds the fonts (#embed).
    set_property(SOURCE src/text/BundledFonts.cpp APPEND PROPERTY COMPILE_OPTIONS "--embed-dir=${fonts}")
endif()
