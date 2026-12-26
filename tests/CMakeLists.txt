# SPDX-License-Identifier: MIT
# GTest::gtest_main is what both a googletest checkout and an installed googletest (find_package) provide.
if(NOT TARGET GTest::gtest_main)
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
    unit/AnimationTests.cpp
    unit/ApplicationTests.cpp
    unit/AudioClipTests.cpp
    unit/BaseTests.cpp
    unit/BlendTests.cpp
    unit/BorderTests.cpp
    unit/TouchTests.cpp
    unit/Transform3DTests.cpp
    unit/Node3DTests.cpp
    unit/SubSceneTests.cpp
    unit/ProjectionTests.cpp
    unit/Shape3DTests.cpp
    unit/Pick3DTests.cpp
    unit/PublicSkinTests.cpp
    unit/CursorTests.cpp
    unit/ButtonTests.cpp
    unit/ListTests.cpp
    unit/MnemonicTests.cpp
    unit/AccessibilityTests.cpp
    unit/KeyTests.cpp
    unit/CssTests.cpp
    unit/ValueTests.cpp
    unit/SelectionTests.cpp
    unit/TextEditTests.cpp
    unit/CoordinateTests.cpp
    unit/LookupTests.cpp
    unit/ValueControlTests.cpp
    unit/TreeItemTests.cpp
    unit/FormatterTests.cpp
    unit/AnimationStateTests.cpp
    unit/StageEventTests.cpp
    unit/SceneGraphTests.cpp
    unit/DefaultsTests.cpp
    unit/FxmlCoverageTests.cpp
    unit/CssPropertyTests.cpp
    unit/ImageSizeTests.cpp
    unit/CanvasStateTests.cpp
    unit/ClipboardTests.cpp
    unit/LayoutSnapTests.cpp
    unit/FilledSizeTests.cpp
    unit/GettersKnown.cpp
    unit/GettersGraphicsTests.cpp
    unit/GettersControlsAToMTests.cpp
    unit/GettersControlsNToZTests.cpp
    unit/StyledKnown.cpp
    unit/StyledGraphicsTests.cpp
    unit/StyledControlsAToMTests.cpp
    unit/StyledControlsNToZTests.cpp
    unit/SettersKnown.cpp
    unit/SettersGraphicsTests.cpp
    unit/SettersShapesTests.cpp
    unit/SettersControlsAToMTests.cpp
    unit/SettersControlsNToZTests.cpp
    unit/MenuTests.cpp
    unit/OrientationTests.cpp
    unit/PaneTests.cpp
    unit/PropertyTests.cpp
    unit/ChartTests.cpp
    unit/CollectionTests.cpp
    unit/ConcurrentTests.cpp
    unit/DialogTests.cpp
    unit/DragTests.cpp
    unit/EffectTests.cpp
    unit/EventTests.cpp
    unit/FileChooserTests.cpp unit/FxmlTests.cpp
    unit/PickerTests.cpp
    unit/ImageTests.cpp
    unit/LayoutTests.cpp
    unit/SceneTests.cpp
    unit/ShapeTests.cpp
    unit/SkinTests.cpp
    unit/TableTests.cpp
    unit/TextInputTests.cpp
    unit/TextNodeTests.cpp
    unit/TextTests.cpp
    unit/TransformTests.cpp
    unit/TreeTests.cpp
    unit/NativeStageTests.cpp
    unit/WindowTests.cpp)
# The application module without its toolkit: the tests bring their own.
target_include_directories(cnaui_unit_tests PRIVATE support)
set_source_files_properties(unit/FxmlCoverageTests.cpp PROPERTIES COMPILE_DEFINITIONS "CNAUI_TEST_WRITABLE=\"${PROJECT_SOURCE_DIR}/tests/data/javafx-writable.txt\"")
set_source_files_properties(unit/ProjectionTests.cpp PROPERTIES COMPILE_DEFINITIONS "CNAUI_TEST_PROJECTION=\"${PROJECT_SOURCE_DIR}/tools/javafx-probes/ProjectionLab-fx.txt\"")
set_source_files_properties(unit/Shape3DTests.cpp PROPERTIES COMPILE_DEFINITIONS "CNAUI_TEST_PROBES=\"${PROJECT_SOURCE_DIR}/tools/javafx-probes\"")
set_source_files_properties(unit/DefaultsTests.cpp PROPERTIES COMPILE_DEFINITIONS "CNAUI_TEST_DEFAULTS=\"${PROJECT_SOURCE_DIR}/tests/data/javafx-defaults.txt\"")
target_link_libraries(cnaui_unit_tests PRIVATE cnaui::controls cnaui::fxml cnaui::media cnaui::application GTest::gtest_main cnaui_build_flags)
gtest_discover_tests(cnaui_unit_tests)

if(CNAUI_BUILD_CNA)
    add_executable(cnaui_render_tests support/RenderFixture.cpp render/PainterTests.cpp render/SceneRenderTests.cpp integration/AudioClipTests.cpp integration/PlatformProxyTests.cpp integration/NativeStageWindowTests.cpp integration/SystemClipboardTests.cpp
        integration/UiComponentTests.cpp integration/CnaViewTests.cpp)
    target_include_directories(cnaui_render_tests PRIVATE support "${PROJECT_SOURCE_DIR}/modules/cna-adapter/src")
    target_compile_definitions(cnaui_render_tests PRIVATE CNAUI_TEST_FONT="${PROJECT_SOURCE_DIR}/third_party/dejavu/DejaVuSans.ttf")
    target_link_libraries(cnaui_render_tests PRIVATE cnaui::cna cnaui::controls cnaui::media GTest::gtest_main cnaui_build_flags)
    # What the native windows of stages are like is asked of SDL, as the adapter does it.
    find_package(SDL3 CONFIG QUIET)
    if(TARGET SDL3::SDL3)
        target_link_libraries(cnaui_render_tests PRIVATE SDL3::SDL3)
        target_compile_definitions(cnaui_render_tests PRIVATE CNAUI_TEST_HAS_SDL3=1)
    endif()
    cna_deploy_runtime(cnaui_render_tests)
    # Deterministic, without a display and without sound: support/RenderFixture.cpp sees to that before main(),
    # because a list of variables does not survive gtest_discover_tests(). Set CNA_GRAPHICS_RENDERER=OPENGLES3 and
    # the drivers of SDL yourself, under xvfb-run, to try a real GPU.
    gtest_discover_tests(cnaui_render_tests DISCOVERY_MODE PRE_TEST)
    # The same pictures from a GPU driver without a display, where xvfb-run is there: CNAUI's shader that lights shapes
    # in space (decision 19) runs only on such a device.
    find_program(CNAUI_XVFB_RUN xvfb-run)
    if(CNAUI_XVFB_RUN AND "OPENGLES3" IN_LIST CNA_GRAPHICS_RENDERERS)
        add_test(NAME RenderTestsOnOpenGLES3 COMMAND ${CNAUI_XVFB_RUN} -a env CNA_GRAPHICS_RENDERER=OPENGLES3 SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy
                                                  $<TARGET_FILE:cnaui_render_tests> --gtest_filter=SceneRender.*:Painter*)
        set_tests_properties(RenderTestsOnOpenGLES3 PROPERTIES TIMEOUT 300)
    endif()
endif()
