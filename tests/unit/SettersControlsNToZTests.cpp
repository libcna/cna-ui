// SPDX-License-Identifier: MIT
// Written by tools/gen_setters_test.py from tests/data/javafx-setters.txt: what a getter tells after its setter was
// given a number, next to JavaFX 21. Do not edit; the differences that are meant are in SettersKnown.cpp.
#include "GettersSupport.hpp"

#include <limits>

#include "CNAUI/scene/control/Pagination.hpp"
#include "CNAUI/scene/control/PasswordField.hpp"
#include "CNAUI/scene/control/PopupControl.hpp"
#include "CNAUI/scene/control/ProgressBar.hpp"
#include "CNAUI/scene/control/ProgressIndicator.hpp"
#include "CNAUI/scene/control/ScrollBar.hpp"
#include "CNAUI/scene/control/ScrollPane.hpp"
#include "CNAUI/scene/control/Slider.hpp"
#include "CNAUI/scene/control/TabPane.hpp"
#include "CNAUI/scene/control/TableColumn.hpp"
#include "CNAUI/scene/control/TableView.hpp"
#include "CNAUI/scene/control/TextArea.hpp"
#include "CNAUI/scene/control/TextField.hpp"
#include "CNAUI/scene/control/TextInputDialog.hpp"
#include "CNAUI/scene/control/Tooltip.hpp"
#include "CNAUI/scene/control/TreeTableColumn.hpp"
#include "CNAUI/scene/control/TreeTableView.hpp"
#include "CNAUI/scene/control/TreeView.hpp"

TEST_F(SettersLikeJavaFX, ControlsNToZ)
{
    {
        using T = cnaui::scene::control::Pagination;
        CNAUI_SETTER("Pagination currentPageIndex -5", setCurrentPageIndex, getCurrentPageIndex, -5, "0");
        CNAUI_SETTER("Pagination currentPageIndex 0", setCurrentPageIndex, getCurrentPageIndex, 0, "0");
        CNAUI_SETTER("Pagination currentPageIndex 3", setCurrentPageIndex, getCurrentPageIndex, 3, "3");
        CNAUI_SETTER("Pagination currentPageIndex 150", setCurrentPageIndex, getCurrentPageIndex, 150, "150");
        CNAUI_SETTER("Pagination maxPageIndicatorCount -5", setMaxPageIndicatorCount, getMaxPageIndicatorCount, -5, "10");
        CNAUI_SETTER("Pagination maxPageIndicatorCount 0", setMaxPageIndicatorCount, getMaxPageIndicatorCount, 0, "10");
        CNAUI_SETTER("Pagination maxPageIndicatorCount 3", setMaxPageIndicatorCount, getMaxPageIndicatorCount, 3, "3");
        CNAUI_SETTER("Pagination maxPageIndicatorCount 150", setMaxPageIndicatorCount, getMaxPageIndicatorCount, 150, "150");
        CNAUI_SETTER("Pagination pageCount -5", setPageCount, getPageCount, -5, "2147483647");
        CNAUI_SETTER("Pagination pageCount 0", setPageCount, getPageCount, 0, "2147483647");
        CNAUI_SETTER("Pagination pageCount 3", setPageCount, getPageCount, 3, "3");
        CNAUI_SETTER("Pagination pageCount 150", setPageCount, getPageCount, 150, "150");
    }
    {
        using T = cnaui::scene::control::PasswordField;
        CNAUI_SETTER("PasswordField prefColumnCount -5", setPrefColumnCount, getPrefColumnCount, -5, "!Exception");
        CNAUI_SETTER("PasswordField prefColumnCount 0", setPrefColumnCount, getPrefColumnCount, 0, "0");
        CNAUI_SETTER("PasswordField prefColumnCount 3", setPrefColumnCount, getPrefColumnCount, 3, "3");
        CNAUI_SETTER("PasswordField prefColumnCount 150", setPrefColumnCount, getPrefColumnCount, 150, "150");
    }
    {
        using T = cnaui::scene::control::PopupControl;
        CNAUI_SETTER("PopupControl anchorX -5.0", setAnchorX, getAnchorX, -5.0, "-5.0");
        CNAUI_SETTER("PopupControl anchorX 0.0", setAnchorX, getAnchorX, 0.0, "0.0");
        CNAUI_SETTER("PopupControl anchorX 0.5", setAnchorX, getAnchorX, 0.5, "0.5");
        CNAUI_SETTER("PopupControl anchorX 2.0", setAnchorX, getAnchorX, 2.0, "2.0");
        CNAUI_SETTER("PopupControl anchorX 150.0", setAnchorX, getAnchorX, 150.0, "150.0");
        CNAUI_SETTER("PopupControl anchorX NaN", setAnchorX, getAnchorX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("PopupControl anchorY -5.0", setAnchorY, getAnchorY, -5.0, "-5.0");
        CNAUI_SETTER("PopupControl anchorY 0.0", setAnchorY, getAnchorY, 0.0, "0.0");
        CNAUI_SETTER("PopupControl anchorY 0.5", setAnchorY, getAnchorY, 0.5, "0.5");
        CNAUI_SETTER("PopupControl anchorY 2.0", setAnchorY, getAnchorY, 2.0, "2.0");
        CNAUI_SETTER("PopupControl anchorY 150.0", setAnchorY, getAnchorY, 150.0, "150.0");
        CNAUI_SETTER("PopupControl anchorY NaN", setAnchorY, getAnchorY, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("PopupControl height -5.0", setHeight, getHeight, -5.0, "-5.0");
        CNAUI_SETTER("PopupControl height 0.0", setHeight, getHeight, 0.0, "0.0");
        CNAUI_SETTER("PopupControl height 0.5", setHeight, getHeight, 0.5, "0.5");
        CNAUI_SETTER("PopupControl height 2.0", setHeight, getHeight, 2.0, "2.0");
        CNAUI_SETTER("PopupControl height 150.0", setHeight, getHeight, 150.0, "150.0");
        CNAUI_SETTER("PopupControl height NaN", setHeight, getHeight, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("PopupControl renderScaleX -5.0", setRenderScaleX, getRenderScaleX, -5.0, "-5.0");
        CNAUI_SETTER("PopupControl renderScaleX 0.0", setRenderScaleX, getRenderScaleX, 0.0, "0.0");
        CNAUI_SETTER("PopupControl renderScaleX 0.5", setRenderScaleX, getRenderScaleX, 0.5, "0.5");
        CNAUI_SETTER("PopupControl renderScaleX 2.0", setRenderScaleX, getRenderScaleX, 2.0, "2.0");
        CNAUI_SETTER("PopupControl renderScaleX 150.0", setRenderScaleX, getRenderScaleX, 150.0, "150.0");
        CNAUI_SETTER("PopupControl renderScaleX NaN", setRenderScaleX, getRenderScaleX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("PopupControl renderScaleY -5.0", setRenderScaleY, getRenderScaleY, -5.0, "-5.0");
        CNAUI_SETTER("PopupControl renderScaleY 0.0", setRenderScaleY, getRenderScaleY, 0.0, "0.0");
        CNAUI_SETTER("PopupControl renderScaleY 0.5", setRenderScaleY, getRenderScaleY, 0.5, "0.5");
        CNAUI_SETTER("PopupControl renderScaleY 2.0", setRenderScaleY, getRenderScaleY, 2.0, "2.0");
        CNAUI_SETTER("PopupControl renderScaleY 150.0", setRenderScaleY, getRenderScaleY, 150.0, "150.0");
        CNAUI_SETTER("PopupControl renderScaleY NaN", setRenderScaleY, getRenderScaleY, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("PopupControl width -5.0", setWidth, getWidth, -5.0, "-5.0");
        CNAUI_SETTER("PopupControl width 0.0", setWidth, getWidth, 0.0, "0.0");
        CNAUI_SETTER("PopupControl width 0.5", setWidth, getWidth, 0.5, "0.5");
        CNAUI_SETTER("PopupControl width 2.0", setWidth, getWidth, 2.0, "2.0");
        CNAUI_SETTER("PopupControl width 150.0", setWidth, getWidth, 150.0, "150.0");
        CNAUI_SETTER("PopupControl width NaN", setWidth, getWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::control::ProgressBar;
        CNAUI_SETTER("ProgressBar progress -5.0", setProgress, getProgress, -5.0, "-5.0");
        CNAUI_SETTER("ProgressBar progress 0.0", setProgress, getProgress, 0.0, "0.0");
        CNAUI_SETTER("ProgressBar progress 0.5", setProgress, getProgress, 0.5, "0.5");
        CNAUI_SETTER("ProgressBar progress 2.0", setProgress, getProgress, 2.0, "2.0");
        CNAUI_SETTER("ProgressBar progress 150.0", setProgress, getProgress, 150.0, "150.0");
        CNAUI_SETTER("ProgressBar progress NaN", setProgress, getProgress, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::control::ProgressIndicator;
        CNAUI_SETTER("ProgressIndicator progress -5.0", setProgress, getProgress, -5.0, "-5.0");
        CNAUI_SETTER("ProgressIndicator progress 0.0", setProgress, getProgress, 0.0, "0.0");
        CNAUI_SETTER("ProgressIndicator progress 0.5", setProgress, getProgress, 0.5, "0.5");
        CNAUI_SETTER("ProgressIndicator progress 2.0", setProgress, getProgress, 2.0, "2.0");
        CNAUI_SETTER("ProgressIndicator progress 150.0", setProgress, getProgress, 150.0, "150.0");
        CNAUI_SETTER("ProgressIndicator progress NaN", setProgress, getProgress, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::control::ScrollBar;
        CNAUI_SETTER("ScrollBar blockIncrement -5.0", setBlockIncrement, getBlockIncrement, -5.0, "-5.0");
        CNAUI_SETTER("ScrollBar blockIncrement 0.0", setBlockIncrement, getBlockIncrement, 0.0, "0.0");
        CNAUI_SETTER("ScrollBar blockIncrement 0.5", setBlockIncrement, getBlockIncrement, 0.5, "0.5");
        CNAUI_SETTER("ScrollBar blockIncrement 2.0", setBlockIncrement, getBlockIncrement, 2.0, "2.0");
        CNAUI_SETTER("ScrollBar blockIncrement 150.0", setBlockIncrement, getBlockIncrement, 150.0, "150.0");
        CNAUI_SETTER("ScrollBar blockIncrement NaN", setBlockIncrement, getBlockIncrement, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ScrollBar max -5.0", setMax, getMax, -5.0, "-5.0");
        CNAUI_SETTER("ScrollBar max 0.0", setMax, getMax, 0.0, "0.0");
        CNAUI_SETTER("ScrollBar max 0.5", setMax, getMax, 0.5, "0.5");
        CNAUI_SETTER("ScrollBar max 2.0", setMax, getMax, 2.0, "2.0");
        CNAUI_SETTER("ScrollBar max 150.0", setMax, getMax, 150.0, "150.0");
        CNAUI_SETTER("ScrollBar max NaN", setMax, getMax, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ScrollBar min -5.0", setMin, getMin, -5.0, "-5.0");
        CNAUI_SETTER("ScrollBar min 0.0", setMin, getMin, 0.0, "0.0");
        CNAUI_SETTER("ScrollBar min 0.5", setMin, getMin, 0.5, "0.5");
        CNAUI_SETTER("ScrollBar min 2.0", setMin, getMin, 2.0, "2.0");
        CNAUI_SETTER("ScrollBar min 150.0", setMin, getMin, 150.0, "150.0");
        CNAUI_SETTER("ScrollBar min NaN", setMin, getMin, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ScrollBar unitIncrement -5.0", setUnitIncrement, getUnitIncrement, -5.0, "-5.0");
        CNAUI_SETTER("ScrollBar unitIncrement 0.0", setUnitIncrement, getUnitIncrement, 0.0, "0.0");
        CNAUI_SETTER("ScrollBar unitIncrement 0.5", setUnitIncrement, getUnitIncrement, 0.5, "0.5");
        CNAUI_SETTER("ScrollBar unitIncrement 2.0", setUnitIncrement, getUnitIncrement, 2.0, "2.0");
        CNAUI_SETTER("ScrollBar unitIncrement 150.0", setUnitIncrement, getUnitIncrement, 150.0, "150.0");
        CNAUI_SETTER("ScrollBar unitIncrement NaN", setUnitIncrement, getUnitIncrement, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ScrollBar value -5.0", setValue, getValue, -5.0, "-5.0");
        CNAUI_SETTER("ScrollBar value 0.0", setValue, getValue, 0.0, "0.0");
        CNAUI_SETTER("ScrollBar value 0.5", setValue, getValue, 0.5, "0.5");
        CNAUI_SETTER("ScrollBar value 2.0", setValue, getValue, 2.0, "2.0");
        CNAUI_SETTER("ScrollBar value 150.0", setValue, getValue, 150.0, "150.0");
        CNAUI_SETTER("ScrollBar value NaN", setValue, getValue, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ScrollBar visibleAmount -5.0", setVisibleAmount, getVisibleAmount, -5.0, "-5.0");
        CNAUI_SETTER("ScrollBar visibleAmount 0.0", setVisibleAmount, getVisibleAmount, 0.0, "0.0");
        CNAUI_SETTER("ScrollBar visibleAmount 0.5", setVisibleAmount, getVisibleAmount, 0.5, "0.5");
        CNAUI_SETTER("ScrollBar visibleAmount 2.0", setVisibleAmount, getVisibleAmount, 2.0, "2.0");
        CNAUI_SETTER("ScrollBar visibleAmount 150.0", setVisibleAmount, getVisibleAmount, 150.0, "150.0");
        CNAUI_SETTER("ScrollBar visibleAmount NaN", setVisibleAmount, getVisibleAmount, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::control::ScrollPane;
        CNAUI_SETTER("ScrollPane hmax -5.0", setHmax, getHmax, -5.0, "-5.0");
        CNAUI_SETTER("ScrollPane hmax 0.0", setHmax, getHmax, 0.0, "0.0");
        CNAUI_SETTER("ScrollPane hmax 0.5", setHmax, getHmax, 0.5, "0.5");
        CNAUI_SETTER("ScrollPane hmax 2.0", setHmax, getHmax, 2.0, "2.0");
        CNAUI_SETTER("ScrollPane hmax 150.0", setHmax, getHmax, 150.0, "150.0");
        CNAUI_SETTER("ScrollPane hmax NaN", setHmax, getHmax, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ScrollPane hmin -5.0", setHmin, getHmin, -5.0, "-5.0");
        CNAUI_SETTER("ScrollPane hmin 0.0", setHmin, getHmin, 0.0, "0.0");
        CNAUI_SETTER("ScrollPane hmin 0.5", setHmin, getHmin, 0.5, "0.5");
        CNAUI_SETTER("ScrollPane hmin 2.0", setHmin, getHmin, 2.0, "2.0");
        CNAUI_SETTER("ScrollPane hmin 150.0", setHmin, getHmin, 150.0, "150.0");
        CNAUI_SETTER("ScrollPane hmin NaN", setHmin, getHmin, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ScrollPane hvalue -5.0", setHvalue, getHvalue, -5.0, "-5.0");
        CNAUI_SETTER("ScrollPane hvalue 0.0", setHvalue, getHvalue, 0.0, "0.0");
        CNAUI_SETTER("ScrollPane hvalue 0.5", setHvalue, getHvalue, 0.5, "0.5");
        CNAUI_SETTER("ScrollPane hvalue 2.0", setHvalue, getHvalue, 2.0, "2.0");
        CNAUI_SETTER("ScrollPane hvalue 150.0", setHvalue, getHvalue, 150.0, "150.0");
        CNAUI_SETTER("ScrollPane hvalue NaN", setHvalue, getHvalue, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ScrollPane minViewportHeight -5.0", setMinViewportHeight, getMinViewportHeight, -5.0, "-5.0");
        CNAUI_SETTER("ScrollPane minViewportHeight 0.0", setMinViewportHeight, getMinViewportHeight, 0.0, "0.0");
        CNAUI_SETTER("ScrollPane minViewportHeight 0.5", setMinViewportHeight, getMinViewportHeight, 0.5, "0.5");
        CNAUI_SETTER("ScrollPane minViewportHeight 2.0", setMinViewportHeight, getMinViewportHeight, 2.0, "2.0");
        CNAUI_SETTER("ScrollPane minViewportHeight 150.0", setMinViewportHeight, getMinViewportHeight, 150.0, "150.0");
        CNAUI_SETTER("ScrollPane minViewportHeight NaN", setMinViewportHeight, getMinViewportHeight, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ScrollPane minViewportWidth -5.0", setMinViewportWidth, getMinViewportWidth, -5.0, "-5.0");
        CNAUI_SETTER("ScrollPane minViewportWidth 0.0", setMinViewportWidth, getMinViewportWidth, 0.0, "0.0");
        CNAUI_SETTER("ScrollPane minViewportWidth 0.5", setMinViewportWidth, getMinViewportWidth, 0.5, "0.5");
        CNAUI_SETTER("ScrollPane minViewportWidth 2.0", setMinViewportWidth, getMinViewportWidth, 2.0, "2.0");
        CNAUI_SETTER("ScrollPane minViewportWidth 150.0", setMinViewportWidth, getMinViewportWidth, 150.0, "150.0");
        CNAUI_SETTER("ScrollPane minViewportWidth NaN", setMinViewportWidth, getMinViewportWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ScrollPane prefViewportHeight -5.0", setPrefViewportHeight, getPrefViewportHeight, -5.0, "-5.0");
        CNAUI_SETTER("ScrollPane prefViewportHeight 0.0", setPrefViewportHeight, getPrefViewportHeight, 0.0, "0.0");
        CNAUI_SETTER("ScrollPane prefViewportHeight 0.5", setPrefViewportHeight, getPrefViewportHeight, 0.5, "0.5");
        CNAUI_SETTER("ScrollPane prefViewportHeight 2.0", setPrefViewportHeight, getPrefViewportHeight, 2.0, "2.0");
        CNAUI_SETTER("ScrollPane prefViewportHeight 150.0", setPrefViewportHeight, getPrefViewportHeight, 150.0, "150.0");
        CNAUI_SETTER("ScrollPane prefViewportHeight NaN", setPrefViewportHeight, getPrefViewportHeight, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ScrollPane prefViewportWidth -5.0", setPrefViewportWidth, getPrefViewportWidth, -5.0, "-5.0");
        CNAUI_SETTER("ScrollPane prefViewportWidth 0.0", setPrefViewportWidth, getPrefViewportWidth, 0.0, "0.0");
        CNAUI_SETTER("ScrollPane prefViewportWidth 0.5", setPrefViewportWidth, getPrefViewportWidth, 0.5, "0.5");
        CNAUI_SETTER("ScrollPane prefViewportWidth 2.0", setPrefViewportWidth, getPrefViewportWidth, 2.0, "2.0");
        CNAUI_SETTER("ScrollPane prefViewportWidth 150.0", setPrefViewportWidth, getPrefViewportWidth, 150.0, "150.0");
        CNAUI_SETTER("ScrollPane prefViewportWidth NaN", setPrefViewportWidth, getPrefViewportWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ScrollPane vmax -5.0", setVmax, getVmax, -5.0, "-5.0");
        CNAUI_SETTER("ScrollPane vmax 0.0", setVmax, getVmax, 0.0, "0.0");
        CNAUI_SETTER("ScrollPane vmax 0.5", setVmax, getVmax, 0.5, "0.5");
        CNAUI_SETTER("ScrollPane vmax 2.0", setVmax, getVmax, 2.0, "2.0");
        CNAUI_SETTER("ScrollPane vmax 150.0", setVmax, getVmax, 150.0, "150.0");
        CNAUI_SETTER("ScrollPane vmax NaN", setVmax, getVmax, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ScrollPane vmin -5.0", setVmin, getVmin, -5.0, "-5.0");
        CNAUI_SETTER("ScrollPane vmin 0.0", setVmin, getVmin, 0.0, "0.0");
        CNAUI_SETTER("ScrollPane vmin 0.5", setVmin, getVmin, 0.5, "0.5");
        CNAUI_SETTER("ScrollPane vmin 2.0", setVmin, getVmin, 2.0, "2.0");
        CNAUI_SETTER("ScrollPane vmin 150.0", setVmin, getVmin, 150.0, "150.0");
        CNAUI_SETTER("ScrollPane vmin NaN", setVmin, getVmin, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("ScrollPane vvalue -5.0", setVvalue, getVvalue, -5.0, "-5.0");
        CNAUI_SETTER("ScrollPane vvalue 0.0", setVvalue, getVvalue, 0.0, "0.0");
        CNAUI_SETTER("ScrollPane vvalue 0.5", setVvalue, getVvalue, 0.5, "0.5");
        CNAUI_SETTER("ScrollPane vvalue 2.0", setVvalue, getVvalue, 2.0, "2.0");
        CNAUI_SETTER("ScrollPane vvalue 150.0", setVvalue, getVvalue, 150.0, "150.0");
        CNAUI_SETTER("ScrollPane vvalue NaN", setVvalue, getVvalue, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::control::Slider;
        CNAUI_SETTER("Slider blockIncrement -5.0", setBlockIncrement, getBlockIncrement, -5.0, "-5.0");
        CNAUI_SETTER("Slider blockIncrement 0.0", setBlockIncrement, getBlockIncrement, 0.0, "0.0");
        CNAUI_SETTER("Slider blockIncrement 0.5", setBlockIncrement, getBlockIncrement, 0.5, "0.5");
        CNAUI_SETTER("Slider blockIncrement 2.0", setBlockIncrement, getBlockIncrement, 2.0, "2.0");
        CNAUI_SETTER("Slider blockIncrement 150.0", setBlockIncrement, getBlockIncrement, 150.0, "150.0");
        CNAUI_SETTER("Slider blockIncrement NaN", setBlockIncrement, getBlockIncrement, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Slider majorTickUnit -5.0", setMajorTickUnit, getMajorTickUnit, -5.0, "!Exception");
        CNAUI_SETTER("Slider majorTickUnit 0.0", setMajorTickUnit, getMajorTickUnit, 0.0, "!Exception");
        CNAUI_SETTER("Slider majorTickUnit 0.5", setMajorTickUnit, getMajorTickUnit, 0.5, "0.5");
        CNAUI_SETTER("Slider majorTickUnit 2.0", setMajorTickUnit, getMajorTickUnit, 2.0, "2.0");
        CNAUI_SETTER("Slider majorTickUnit 150.0", setMajorTickUnit, getMajorTickUnit, 150.0, "150.0");
        CNAUI_SETTER("Slider majorTickUnit NaN", setMajorTickUnit, getMajorTickUnit, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Slider max -5.0", setMax, getMax, -5.0, "-5.0");
        CNAUI_SETTER("Slider max 0.0", setMax, getMax, 0.0, "0.0");
        CNAUI_SETTER("Slider max 0.5", setMax, getMax, 0.5, "0.5");
        CNAUI_SETTER("Slider max 2.0", setMax, getMax, 2.0, "2.0");
        CNAUI_SETTER("Slider max 150.0", setMax, getMax, 150.0, "150.0");
        CNAUI_SETTER("Slider max NaN", setMax, getMax, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Slider min -5.0", setMin, getMin, -5.0, "-5.0");
        CNAUI_SETTER("Slider min 0.0", setMin, getMin, 0.0, "0.0");
        CNAUI_SETTER("Slider min 0.5", setMin, getMin, 0.5, "0.5");
        CNAUI_SETTER("Slider min 2.0", setMin, getMin, 2.0, "2.0");
        CNAUI_SETTER("Slider min 150.0", setMin, getMin, 150.0, "150.0");
        CNAUI_SETTER("Slider min NaN", setMin, getMin, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Slider minorTickCount -5", setMinorTickCount, getMinorTickCount, -5, "-5");
        CNAUI_SETTER("Slider minorTickCount 0", setMinorTickCount, getMinorTickCount, 0, "0");
        CNAUI_SETTER("Slider minorTickCount 3", setMinorTickCount, getMinorTickCount, 3, "3");
        CNAUI_SETTER("Slider minorTickCount 150", setMinorTickCount, getMinorTickCount, 150, "150");
        CNAUI_SETTER("Slider value -5.0", setValue, getValue, -5.0, "0.0");
        CNAUI_SETTER("Slider value 0.0", setValue, getValue, 0.0, "0.0");
        CNAUI_SETTER("Slider value 0.5", setValue, getValue, 0.5, "0.5");
        CNAUI_SETTER("Slider value 2.0", setValue, getValue, 2.0, "2.0");
        CNAUI_SETTER("Slider value 150.0", setValue, getValue, 150.0, "100.0");
        CNAUI_SETTER("Slider value NaN", setValue, getValue, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::control::TabPane;
        CNAUI_SETTER("TabPane tabMaxHeight -5.0", setTabMaxHeight, getTabMaxHeight, -5.0, "-5.0");
        CNAUI_SETTER("TabPane tabMaxHeight 0.0", setTabMaxHeight, getTabMaxHeight, 0.0, "0.0");
        CNAUI_SETTER("TabPane tabMaxHeight 0.5", setTabMaxHeight, getTabMaxHeight, 0.5, "0.5");
        CNAUI_SETTER("TabPane tabMaxHeight 2.0", setTabMaxHeight, getTabMaxHeight, 2.0, "2.0");
        CNAUI_SETTER("TabPane tabMaxHeight 150.0", setTabMaxHeight, getTabMaxHeight, 150.0, "150.0");
        CNAUI_SETTER("TabPane tabMaxHeight NaN", setTabMaxHeight, getTabMaxHeight, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("TabPane tabMaxWidth -5.0", setTabMaxWidth, getTabMaxWidth, -5.0, "-5.0");
        CNAUI_SETTER("TabPane tabMaxWidth 0.0", setTabMaxWidth, getTabMaxWidth, 0.0, "0.0");
        CNAUI_SETTER("TabPane tabMaxWidth 0.5", setTabMaxWidth, getTabMaxWidth, 0.5, "0.5");
        CNAUI_SETTER("TabPane tabMaxWidth 2.0", setTabMaxWidth, getTabMaxWidth, 2.0, "2.0");
        CNAUI_SETTER("TabPane tabMaxWidth 150.0", setTabMaxWidth, getTabMaxWidth, 150.0, "150.0");
        CNAUI_SETTER("TabPane tabMaxWidth NaN", setTabMaxWidth, getTabMaxWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("TabPane tabMinHeight -5.0", setTabMinHeight, getTabMinHeight, -5.0, "-5.0");
        CNAUI_SETTER("TabPane tabMinHeight 0.0", setTabMinHeight, getTabMinHeight, 0.0, "0.0");
        CNAUI_SETTER("TabPane tabMinHeight 0.5", setTabMinHeight, getTabMinHeight, 0.5, "0.5");
        CNAUI_SETTER("TabPane tabMinHeight 2.0", setTabMinHeight, getTabMinHeight, 2.0, "2.0");
        CNAUI_SETTER("TabPane tabMinHeight 150.0", setTabMinHeight, getTabMinHeight, 150.0, "150.0");
        CNAUI_SETTER("TabPane tabMinHeight NaN", setTabMinHeight, getTabMinHeight, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("TabPane tabMinWidth -5.0", setTabMinWidth, getTabMinWidth, -5.0, "-5.0");
        CNAUI_SETTER("TabPane tabMinWidth 0.0", setTabMinWidth, getTabMinWidth, 0.0, "0.0");
        CNAUI_SETTER("TabPane tabMinWidth 0.5", setTabMinWidth, getTabMinWidth, 0.5, "0.5");
        CNAUI_SETTER("TabPane tabMinWidth 2.0", setTabMinWidth, getTabMinWidth, 2.0, "2.0");
        CNAUI_SETTER("TabPane tabMinWidth 150.0", setTabMinWidth, getTabMinWidth, 150.0, "150.0");
        CNAUI_SETTER("TabPane tabMinWidth NaN", setTabMinWidth, getTabMinWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::control::TableColumn<std::string, std::string>;
        CNAUI_SETTER("TableColumn minWidth -5.0", setMinWidth, getMinWidth, -5.0, "0.0");
    }
    {
        using T = cnaui::scene::control::TableView<std::string>;
        CNAUI_SETTER("TableView fixedCellSize -5.0", setFixedCellSize, getFixedCellSize, -5.0, "-5.0");
        CNAUI_SETTER("TableView fixedCellSize 0.0", setFixedCellSize, getFixedCellSize, 0.0, "0.0");
        CNAUI_SETTER("TableView fixedCellSize 0.5", setFixedCellSize, getFixedCellSize, 0.5, "0.5");
        CNAUI_SETTER("TableView fixedCellSize 2.0", setFixedCellSize, getFixedCellSize, 2.0, "2.0");
        CNAUI_SETTER("TableView fixedCellSize 150.0", setFixedCellSize, getFixedCellSize, 150.0, "150.0");
        CNAUI_SETTER("TableView fixedCellSize NaN", setFixedCellSize, getFixedCellSize, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::control::TextArea;
        CNAUI_SETTER("TextArea prefColumnCount -5", setPrefColumnCount, getPrefColumnCount, -5, "!Exception");
        CNAUI_SETTER("TextArea prefColumnCount 0", setPrefColumnCount, getPrefColumnCount, 0, "0");
        CNAUI_SETTER("TextArea prefColumnCount 3", setPrefColumnCount, getPrefColumnCount, 3, "3");
        CNAUI_SETTER("TextArea prefColumnCount 150", setPrefColumnCount, getPrefColumnCount, 150, "150");
        CNAUI_SETTER("TextArea prefRowCount -5", setPrefRowCount, getPrefRowCount, -5, "!Exception");
        CNAUI_SETTER("TextArea prefRowCount 0", setPrefRowCount, getPrefRowCount, 0, "0");
        CNAUI_SETTER("TextArea prefRowCount 3", setPrefRowCount, getPrefRowCount, 3, "3");
        CNAUI_SETTER("TextArea prefRowCount 150", setPrefRowCount, getPrefRowCount, 150, "150");
        CNAUI_SETTER("TextArea scrollLeft -5.0", setScrollLeft, getScrollLeft, -5.0, "-5.0");
        CNAUI_SETTER("TextArea scrollLeft 0.0", setScrollLeft, getScrollLeft, 0.0, "0.0");
        CNAUI_SETTER("TextArea scrollLeft 0.5", setScrollLeft, getScrollLeft, 0.5, "0.5");
        CNAUI_SETTER("TextArea scrollLeft 2.0", setScrollLeft, getScrollLeft, 2.0, "2.0");
        CNAUI_SETTER("TextArea scrollLeft 150.0", setScrollLeft, getScrollLeft, 150.0, "150.0");
        CNAUI_SETTER("TextArea scrollLeft NaN", setScrollLeft, getScrollLeft, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("TextArea scrollTop -5.0", setScrollTop, getScrollTop, -5.0, "-5.0");
        CNAUI_SETTER("TextArea scrollTop 0.0", setScrollTop, getScrollTop, 0.0, "0.0");
        CNAUI_SETTER("TextArea scrollTop 0.5", setScrollTop, getScrollTop, 0.5, "0.5");
        CNAUI_SETTER("TextArea scrollTop 2.0", setScrollTop, getScrollTop, 2.0, "2.0");
        CNAUI_SETTER("TextArea scrollTop 150.0", setScrollTop, getScrollTop, 150.0, "150.0");
        CNAUI_SETTER("TextArea scrollTop NaN", setScrollTop, getScrollTop, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::control::TextField;
        CNAUI_SETTER("TextField prefColumnCount -5", setPrefColumnCount, getPrefColumnCount, -5, "!Exception");
        CNAUI_SETTER("TextField prefColumnCount 0", setPrefColumnCount, getPrefColumnCount, 0, "0");
        CNAUI_SETTER("TextField prefColumnCount 3", setPrefColumnCount, getPrefColumnCount, 3, "3");
        CNAUI_SETTER("TextField prefColumnCount 150", setPrefColumnCount, getPrefColumnCount, 150, "150");
    }
    {
        using T = cnaui::scene::control::TextInputDialog;
        CNAUI_SETTER("TextInputDialog height -5.0", setHeight, getHeight, -5.0, "-5.0");
        CNAUI_SETTER("TextInputDialog height 0.0", setHeight, getHeight, 0.0, "0.0");
        CNAUI_SETTER("TextInputDialog height 0.5", setHeight, getHeight, 0.5, "0.5");
        CNAUI_SETTER("TextInputDialog height 2.0", setHeight, getHeight, 2.0, "2.0");
        CNAUI_SETTER("TextInputDialog height 150.0", setHeight, getHeight, 150.0, "150.0");
        CNAUI_SETTER("TextInputDialog height NaN", setHeight, getHeight, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("TextInputDialog width -5.0", setWidth, getWidth, -5.0, "-5.0");
        CNAUI_SETTER("TextInputDialog width 0.0", setWidth, getWidth, 0.0, "0.0");
        CNAUI_SETTER("TextInputDialog width 0.5", setWidth, getWidth, 0.5, "0.5");
        CNAUI_SETTER("TextInputDialog width 2.0", setWidth, getWidth, 2.0, "2.0");
        CNAUI_SETTER("TextInputDialog width 150.0", setWidth, getWidth, 150.0, "150.0");
        CNAUI_SETTER("TextInputDialog width NaN", setWidth, getWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::control::Tooltip;
        CNAUI_SETTER("Tooltip anchorX -5.0", setAnchorX, getAnchorX, -5.0, "-5.0");
        CNAUI_SETTER("Tooltip anchorX 0.0", setAnchorX, getAnchorX, 0.0, "0.0");
        CNAUI_SETTER("Tooltip anchorX 0.5", setAnchorX, getAnchorX, 0.5, "0.5");
        CNAUI_SETTER("Tooltip anchorX 2.0", setAnchorX, getAnchorX, 2.0, "2.0");
        CNAUI_SETTER("Tooltip anchorX 150.0", setAnchorX, getAnchorX, 150.0, "150.0");
        CNAUI_SETTER("Tooltip anchorX NaN", setAnchorX, getAnchorX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Tooltip anchorY -5.0", setAnchorY, getAnchorY, -5.0, "-5.0");
        CNAUI_SETTER("Tooltip anchorY 0.0", setAnchorY, getAnchorY, 0.0, "0.0");
        CNAUI_SETTER("Tooltip anchorY 0.5", setAnchorY, getAnchorY, 0.5, "0.5");
        CNAUI_SETTER("Tooltip anchorY 2.0", setAnchorY, getAnchorY, 2.0, "2.0");
        CNAUI_SETTER("Tooltip anchorY 150.0", setAnchorY, getAnchorY, 150.0, "150.0");
        CNAUI_SETTER("Tooltip anchorY NaN", setAnchorY, getAnchorY, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Tooltip height -5.0", setHeight, getHeight, -5.0, "-5.0");
        CNAUI_SETTER("Tooltip height 0.0", setHeight, getHeight, 0.0, "0.0");
        CNAUI_SETTER("Tooltip height 0.5", setHeight, getHeight, 0.5, "0.5");
        CNAUI_SETTER("Tooltip height 2.0", setHeight, getHeight, 2.0, "2.0");
        CNAUI_SETTER("Tooltip height 150.0", setHeight, getHeight, 150.0, "150.0");
        CNAUI_SETTER("Tooltip height NaN", setHeight, getHeight, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Tooltip renderScaleX -5.0", setRenderScaleX, getRenderScaleX, -5.0, "-5.0");
        CNAUI_SETTER("Tooltip renderScaleX 0.0", setRenderScaleX, getRenderScaleX, 0.0, "0.0");
        CNAUI_SETTER("Tooltip renderScaleX 0.5", setRenderScaleX, getRenderScaleX, 0.5, "0.5");
        CNAUI_SETTER("Tooltip renderScaleX 2.0", setRenderScaleX, getRenderScaleX, 2.0, "2.0");
        CNAUI_SETTER("Tooltip renderScaleX 150.0", setRenderScaleX, getRenderScaleX, 150.0, "150.0");
        CNAUI_SETTER("Tooltip renderScaleX NaN", setRenderScaleX, getRenderScaleX, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Tooltip renderScaleY -5.0", setRenderScaleY, getRenderScaleY, -5.0, "-5.0");
        CNAUI_SETTER("Tooltip renderScaleY 0.0", setRenderScaleY, getRenderScaleY, 0.0, "0.0");
        CNAUI_SETTER("Tooltip renderScaleY 0.5", setRenderScaleY, getRenderScaleY, 0.5, "0.5");
        CNAUI_SETTER("Tooltip renderScaleY 2.0", setRenderScaleY, getRenderScaleY, 2.0, "2.0");
        CNAUI_SETTER("Tooltip renderScaleY 150.0", setRenderScaleY, getRenderScaleY, 150.0, "150.0");
        CNAUI_SETTER("Tooltip renderScaleY NaN", setRenderScaleY, getRenderScaleY, std::numeric_limits<double>::quiet_NaN(), "NaN");
        CNAUI_SETTER("Tooltip width -5.0", setWidth, getWidth, -5.0, "-5.0");
        CNAUI_SETTER("Tooltip width 0.0", setWidth, getWidth, 0.0, "0.0");
        CNAUI_SETTER("Tooltip width 0.5", setWidth, getWidth, 0.5, "0.5");
        CNAUI_SETTER("Tooltip width 2.0", setWidth, getWidth, 2.0, "2.0");
        CNAUI_SETTER("Tooltip width 150.0", setWidth, getWidth, 150.0, "150.0");
        CNAUI_SETTER("Tooltip width NaN", setWidth, getWidth, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::control::TreeTableColumn<std::string, std::string>;
        CNAUI_SETTER("TreeTableColumn minWidth -5.0", setMinWidth, getMinWidth, -5.0, "0.0");
    }
    {
        using T = cnaui::scene::control::TreeTableView<std::string>;
        CNAUI_SETTER("TreeTableView fixedCellSize -5.0", setFixedCellSize, getFixedCellSize, -5.0, "-5.0");
        CNAUI_SETTER("TreeTableView fixedCellSize 0.0", setFixedCellSize, getFixedCellSize, 0.0, "0.0");
        CNAUI_SETTER("TreeTableView fixedCellSize 0.5", setFixedCellSize, getFixedCellSize, 0.5, "0.5");
        CNAUI_SETTER("TreeTableView fixedCellSize 2.0", setFixedCellSize, getFixedCellSize, 2.0, "2.0");
        CNAUI_SETTER("TreeTableView fixedCellSize 150.0", setFixedCellSize, getFixedCellSize, 150.0, "150.0");
        CNAUI_SETTER("TreeTableView fixedCellSize NaN", setFixedCellSize, getFixedCellSize, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    {
        using T = cnaui::scene::control::TreeView<std::string>;
        CNAUI_SETTER("TreeView fixedCellSize -5.0", setFixedCellSize, getFixedCellSize, -5.0, "-5.0");
        CNAUI_SETTER("TreeView fixedCellSize 0.0", setFixedCellSize, getFixedCellSize, 0.0, "0.0");
        CNAUI_SETTER("TreeView fixedCellSize 0.5", setFixedCellSize, getFixedCellSize, 0.5, "0.5");
        CNAUI_SETTER("TreeView fixedCellSize 2.0", setFixedCellSize, getFixedCellSize, 2.0, "2.0");
        CNAUI_SETTER("TreeView fixedCellSize 150.0", setFixedCellSize, getFixedCellSize, 150.0, "150.0");
        CNAUI_SETTER("TreeView fixedCellSize NaN", setFixedCellSize, getFixedCellSize, std::numeric_limits<double>::quiet_NaN(), "NaN");
    }
    finish();
}
