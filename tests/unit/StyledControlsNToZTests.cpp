// SPDX-License-Identifier: MIT
// Written by tools/gen_defaults_test.py from tests/data/javafx-styled.txt: what nodes tell once they are in a scene and styled,
// next to JavaFX 21. Do not edit; the differences that are meant are in StyledKnown.cpp.
#include "GettersSupport.hpp"

#include "CNAUI/scene/control/Pagination.hpp"
#include "CNAUI/scene/control/PasswordField.hpp"
#include "CNAUI/scene/control/ProgressBar.hpp"
#include "CNAUI/scene/control/ProgressIndicator.hpp"
#include "CNAUI/scene/control/RadioButton.hpp"
#include "CNAUI/scene/control/ScrollBar.hpp"
#include "CNAUI/scene/control/ScrollPane.hpp"
#include "CNAUI/scene/control/Separator.hpp"
#include "CNAUI/scene/control/Slider.hpp"
#include "CNAUI/scene/control/Spinner.hpp"
#include "CNAUI/scene/control/SplitMenuButton.hpp"
#include "CNAUI/scene/control/SplitPane.hpp"
#include "CNAUI/scene/control/TabPane.hpp"
#include "CNAUI/scene/control/TableCell.hpp"
#include "CNAUI/scene/control/TableRow.hpp"
#include "CNAUI/scene/control/TableView.hpp"
#include "CNAUI/scene/control/TextArea.hpp"
#include "CNAUI/scene/control/TextField.hpp"
#include "CNAUI/scene/control/TitledPane.hpp"
#include "CNAUI/scene/control/ToggleButton.hpp"
#include "CNAUI/scene/control/ToolBar.hpp"
#include "CNAUI/scene/control/TreeCell.hpp"
#include "CNAUI/scene/control/TreeTableCell.hpp"
#include "CNAUI/scene/control/TreeTableRow.hpp"
#include "CNAUI/scene/control/TreeTableView.hpp"
#include "CNAUI/scene/control/TreeView.hpp"
#include "CNAUI/scene/control/cell/ProgressBarTableCell.hpp"
#include "CNAUI/scene/control/cell/ProgressBarTreeTableCell.hpp"
#include "CNAUI/scene/control/cell/TextFieldListCell.hpp"
#include "CNAUI/scene/control/cell/TextFieldTableCell.hpp"
#include "CNAUI/scene/control/cell/TextFieldTreeCell.hpp"
#include "CNAUI/scene/control/cell/TextFieldTreeTableCell.hpp"

TEST_F(StyledLikeJavaFX, ControlsNToZ)
{
    if (auto o = shown<cnaui::scene::control::Pagination>())
    {
        CNAUI_GETTER("Pagination cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("Pagination centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("Pagination focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("Pagination maxPageIndicatorCount", getMaxPageIndicatorCount, isMaxPageIndicatorCount, "10");
        CNAUI_GETTER("Pagination opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Pagination opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("Pagination padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("Pagination pageCount", getPageCount, isPageCount, "2147483647");
        CNAUI_GETTER("Pagination pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("Pagination scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("Pagination snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::control::PasswordField>())
    {
        CNAUI_GETTER("PasswordField alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("PasswordField cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("PasswordField centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("PasswordField editable", getEditable, isEditable, "true");
        CNAUI_GETTER("PasswordField focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("PasswordField opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("PasswordField opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("PasswordField padding", getPadding, isPadding, "Insets [top=4.3, right=7.6, bottom=4.3, left=7.6]");
        CNAUI_GETTER("PasswordField pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("PasswordField prefColumnCount", getPrefColumnCount, isPrefColumnCount, "12");
        CNAUI_GETTER("PasswordField scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("PasswordField snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::control::ProgressBar>())
    {
        CNAUI_GETTER("ProgressBar cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("ProgressBar centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("ProgressBar focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("ProgressBar indeterminate", getIndeterminate, isIndeterminate, "true");
        CNAUI_GETTER("ProgressBar opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ProgressBar opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("ProgressBar padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("ProgressBar pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("ProgressBar progress", getProgress, isProgress, "-1.0");
        CNAUI_GETTER("ProgressBar scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("ProgressBar snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::control::ProgressIndicator>())
    {
        CNAUI_GETTER("ProgressIndicator cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("ProgressIndicator centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("ProgressIndicator focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("ProgressIndicator indeterminate", getIndeterminate, isIndeterminate, "true");
        CNAUI_GETTER("ProgressIndicator opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ProgressIndicator opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("ProgressIndicator padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("ProgressIndicator pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("ProgressIndicator progress", getProgress, isProgress, "-1.0");
        CNAUI_GETTER("ProgressIndicator scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("ProgressIndicator snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::control::RadioButton>())
    {
        CNAUI_GETTER("RadioButton alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("RadioButton cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("RadioButton centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("RadioButton contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("RadioButton ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("RadioButton focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("RadioButton graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("RadioButton labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=5.4]");
        CNAUI_GETTER("RadioButton lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("RadioButton mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "true");
        CNAUI_GETTER("RadioButton opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("RadioButton opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("RadioButton padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("RadioButton pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("RadioButton scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("RadioButton snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("RadioButton textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("RadioButton textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("RadioButton textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("RadioButton underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("RadioButton wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::ScrollBar>())
    {
        CNAUI_GETTER("ScrollBar blockIncrement", getBlockIncrement, isBlockIncrement, "10.0");
        CNAUI_GETTER("ScrollBar cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("ScrollBar centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("ScrollBar focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("ScrollBar opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ScrollBar opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("ScrollBar orientation", getOrientation, isOrientation, "HORIZONTAL");
        CNAUI_GETTER("ScrollBar padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("ScrollBar pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("ScrollBar scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("ScrollBar snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("ScrollBar unitIncrement", getUnitIncrement, isUnitIncrement, "1.0");
    }
    if (auto o = shown<cnaui::scene::control::ScrollPane>())
    {
        CNAUI_GETTER("ScrollPane cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("ScrollPane centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("ScrollPane fitToHeight", getFitToHeight, isFitToHeight, "false");
        CNAUI_GETTER("ScrollPane fitToWidth", getFitToWidth, isFitToWidth, "false");
        CNAUI_GETTER("ScrollPane focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("ScrollPane hbarPolicy", getHbarPolicy, isHbarPolicy, "AS_NEEDED");
        CNAUI_GETTER("ScrollPane opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ScrollPane opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("ScrollPane padding", getPadding, isPadding, "Insets [top=1.0, right=1.0, bottom=1.0, left=1.0]");
        CNAUI_GETTER("ScrollPane pannable", getPannable, isPannable, "false");
        CNAUI_GETTER("ScrollPane pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("ScrollPane scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("ScrollPane snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("ScrollPane vbarPolicy", getVbarPolicy, isVbarPolicy, "AS_NEEDED");
    }
    if (auto o = shown<cnaui::scene::control::Separator>())
    {
        CNAUI_GETTER("Separator cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("Separator centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("Separator focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("Separator opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Separator opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("Separator orientation", getOrientation, isOrientation, "HORIZONTAL");
        CNAUI_GETTER("Separator padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("Separator pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("Separator scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("Separator snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::control::Slider>())
    {
        CNAUI_GETTER("Slider blockIncrement", getBlockIncrement, isBlockIncrement, "10.0");
        CNAUI_GETTER("Slider cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("Slider centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("Slider focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("Slider majorTickUnit", getMajorTickUnit, isMajorTickUnit, "25.0");
        CNAUI_GETTER("Slider minorTickCount", getMinorTickCount, isMinorTickCount, "3");
        CNAUI_GETTER("Slider opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Slider opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("Slider orientation", getOrientation, isOrientation, "HORIZONTAL");
        CNAUI_GETTER("Slider padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("Slider pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("Slider scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("Slider showTickLabels", getShowTickLabels, isShowTickLabels, "false");
        CNAUI_GETTER("Slider showTickMarks", getShowTickMarks, isShowTickMarks, "false");
        CNAUI_GETTER("Slider snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("Slider snapToTicks", getSnapToTicks, isSnapToTicks, "false");
    }
    if (auto o = shown<cnaui::scene::control::Spinner<int>>())
    {
        CNAUI_GETTER("Spinner cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("Spinner centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("Spinner editable", getEditable, isEditable, "false");
        CNAUI_GETTER("Spinner focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("Spinner opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Spinner opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("Spinner padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("Spinner pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("Spinner scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("Spinner snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::control::SplitMenuButton>())
    {
        CNAUI_GETTER("SplitMenuButton alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("SplitMenuButton cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("SplitMenuButton centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("SplitMenuButton contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("SplitMenuButton ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("SplitMenuButton focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("SplitMenuButton graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("SplitMenuButton labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("SplitMenuButton lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("SplitMenuButton mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "true");
        CNAUI_GETTER("SplitMenuButton opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("SplitMenuButton opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("SplitMenuButton padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("SplitMenuButton pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("SplitMenuButton scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("SplitMenuButton snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("SplitMenuButton textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("SplitMenuButton textFill", getTextFill, isTextFill, "0x000000ff");
        CNAUI_GETTER("SplitMenuButton textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("SplitMenuButton underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("SplitMenuButton wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::SplitPane>())
    {
        CNAUI_GETTER("SplitPane cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("SplitPane centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("SplitPane focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("SplitPane opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("SplitPane opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("SplitPane orientation", getOrientation, isOrientation, "HORIZONTAL");
        CNAUI_GETTER("SplitPane padding", getPadding, isPadding, "Insets [top=1.0, right=1.0, bottom=1.0, left=1.0]");
        CNAUI_GETTER("SplitPane pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("SplitPane scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("SplitPane snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::control::TabPane>())
    {
        CNAUI_GETTER("TabPane cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("TabPane centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("TabPane focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("TabPane opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("TabPane opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("TabPane padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("TabPane pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("TabPane rotateGraphic", getRotateGraphic, isRotateGraphic, "false");
        CNAUI_GETTER("TabPane scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("TabPane side", getSide, isSide, "TOP");
        CNAUI_GETTER("TabPane snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("TabPane tabClosingPolicy", getTabClosingPolicy, isTabClosingPolicy, "SELECTED_TAB");
        CNAUI_GETTER("TabPane tabMaxHeight", getTabMaxHeight, isTabMaxHeight, "23.8");
        CNAUI_GETTER("TabPane tabMaxWidth", getTabMaxWidth, isTabMaxWidth, "1.7976931348623157E308");
        CNAUI_GETTER("TabPane tabMinHeight", getTabMinHeight, isTabMinHeight, "23.8");
        CNAUI_GETTER("TabPane tabMinWidth", getTabMinWidth, isTabMinWidth, "0.0");
    }
    if (auto o = shown<cnaui::scene::control::TableCell<std::string, std::string>>())
    {
        CNAUI_GETTER("TableCell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("TableCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("TableCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("TableCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("TableCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("TableCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("TableCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("TableCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("TableCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("TableCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("TableCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("TableCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("TableCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("TableCell padding", getPadding, isPadding, "Insets [top=2.2, right=2.2, bottom=2.2, left=2.2]");
        CNAUI_GETTER("TableCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("TableCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("TableCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("TableCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("TableCell textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("TableCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("TableCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("TableCell wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::TableRow<std::string>>())
    {
        CNAUI_GETTER("TableRow alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("TableRow cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("TableRow centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("TableRow contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("TableRow editable", getEditable, isEditable, "true");
        CNAUI_GETTER("TableRow ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("TableRow focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("TableRow graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("TableRow labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("TableRow lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("TableRow mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("TableRow opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("TableRow opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("TableRow padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("TableRow pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("TableRow scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("TableRow snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("TableRow textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("TableRow textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("TableRow textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("TableRow underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("TableRow wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::TableView<std::string>>())
    {
        CNAUI_GETTER("TableView cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("TableView centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("TableView editable", getEditable, isEditable, "false");
        CNAUI_GETTER("TableView fixedCellSize", getFixedCellSize, isFixedCellSize, "-1.0");
        CNAUI_GETTER("TableView focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("TableView opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("TableView opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("TableView padding", getPadding, isPadding, "Insets [top=1.0, right=1.0, bottom=1.0, left=1.0]");
        CNAUI_GETTER("TableView pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("TableView scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("TableView snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::control::TextArea>())
    {
        CNAUI_GETTER("TextArea cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("TextArea centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("TextArea editable", getEditable, isEditable, "true");
        CNAUI_GETTER("TextArea focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("TextArea opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("TextArea opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("TextArea padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("TextArea pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("TextArea prefColumnCount", getPrefColumnCount, isPrefColumnCount, "40");
        CNAUI_GETTER("TextArea prefRowCount", getPrefRowCount, isPrefRowCount, "10");
        CNAUI_GETTER("TextArea scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("TextArea snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("TextArea wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::TextField>())
    {
        CNAUI_GETTER("TextField alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("TextField cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("TextField centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("TextField editable", getEditable, isEditable, "true");
        CNAUI_GETTER("TextField focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("TextField opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("TextField opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("TextField padding", getPadding, isPadding, "Insets [top=4.3, right=7.6, bottom=4.3, left=7.6]");
        CNAUI_GETTER("TextField pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("TextField prefColumnCount", getPrefColumnCount, isPrefColumnCount, "12");
        CNAUI_GETTER("TextField scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("TextField snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::control::TitledPane>())
    {
        CNAUI_GETTER("TitledPane alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("TitledPane animated", getAnimated, isAnimated, "true");
        CNAUI_GETTER("TitledPane cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("TitledPane centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("TitledPane collapsible", getCollapsible, isCollapsible, "true");
        CNAUI_GETTER("TitledPane contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("TitledPane ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("TitledPane expanded", getExpanded, isExpanded, "true");
        CNAUI_GETTER("TitledPane focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("TitledPane graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("TitledPane labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("TitledPane lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("TitledPane mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("TitledPane opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("TitledPane opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("TitledPane padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("TitledPane pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("TitledPane scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("TitledPane snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("TitledPane textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("TitledPane textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("TitledPane textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("TitledPane underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("TitledPane wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::ToggleButton>())
    {
        CNAUI_GETTER("ToggleButton alignment", getAlignment, isAlignment, "CENTER");
        CNAUI_GETTER("ToggleButton cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("ToggleButton centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("ToggleButton contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("ToggleButton ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("ToggleButton focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("ToggleButton graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("ToggleButton labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("ToggleButton lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("ToggleButton mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "true");
        CNAUI_GETTER("ToggleButton opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ToggleButton opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("ToggleButton padding", getPadding, isPadding, "Insets [top=4.3, right=8.7, bottom=4.3, left=8.7]");
        CNAUI_GETTER("ToggleButton pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("ToggleButton scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("ToggleButton snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("ToggleButton textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("ToggleButton textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("ToggleButton textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("ToggleButton underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("ToggleButton wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::ToolBar>())
    {
        CNAUI_GETTER("ToolBar cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("ToolBar centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("ToolBar focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("ToolBar opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ToolBar opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("ToolBar orientation", getOrientation, isOrientation, "HORIZONTAL");
        CNAUI_GETTER("ToolBar padding", getPadding, isPadding, "Insets [top=5.4, right=6.5, bottom=5.4, left=6.5]");
        CNAUI_GETTER("ToolBar pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("ToolBar scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("ToolBar snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::control::TreeCell<std::string>>())
    {
        CNAUI_GETTER("TreeCell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("TreeCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("TreeCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("TreeCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("TreeCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("TreeCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("TreeCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("TreeCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("TreeCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("TreeCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("TreeCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("TreeCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("TreeCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("TreeCell padding", getPadding, isPadding, "Insets [top=3.3, right=3.3, bottom=3.3, left=3.3]");
        CNAUI_GETTER("TreeCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("TreeCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("TreeCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("TreeCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("TreeCell textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("TreeCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("TreeCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("TreeCell wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::TreeTableCell<std::string, std::string>>())
    {
        CNAUI_GETTER("TreeTableCell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("TreeTableCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("TreeTableCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("TreeTableCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("TreeTableCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("TreeTableCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("TreeTableCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("TreeTableCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("TreeTableCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("TreeTableCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("TreeTableCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("TreeTableCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("TreeTableCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("TreeTableCell padding", getPadding, isPadding, "Insets [top=3.3, right=2.2, bottom=1.1, left=2.2]");
        CNAUI_GETTER("TreeTableCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("TreeTableCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("TreeTableCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("TreeTableCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("TreeTableCell textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("TreeTableCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("TreeTableCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("TreeTableCell wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::TreeTableRow<std::string>>())
    {
        CNAUI_GETTER("TreeTableRow alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("TreeTableRow cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("TreeTableRow centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("TreeTableRow contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("TreeTableRow editable", getEditable, isEditable, "true");
        CNAUI_GETTER("TreeTableRow ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("TreeTableRow focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("TreeTableRow graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("TreeTableRow labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("TreeTableRow lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("TreeTableRow mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("TreeTableRow opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("TreeTableRow opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("TreeTableRow padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("TreeTableRow pickOnBounds", getPickOnBounds, isPickOnBounds, "false");
        CNAUI_GETTER("TreeTableRow scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("TreeTableRow snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("TreeTableRow textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("TreeTableRow textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("TreeTableRow textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("TreeTableRow underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("TreeTableRow wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::TreeTableView<std::string>>())
    {
        CNAUI_GETTER("TreeTableView cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("TreeTableView centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("TreeTableView editable", getEditable, isEditable, "false");
        CNAUI_GETTER("TreeTableView fixedCellSize", getFixedCellSize, isFixedCellSize, "-1.0");
        CNAUI_GETTER("TreeTableView focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("TreeTableView opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("TreeTableView opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("TreeTableView padding", getPadding, isPadding, "Insets [top=1.0, right=1.0, bottom=1.0, left=1.0]");
        CNAUI_GETTER("TreeTableView pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("TreeTableView scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("TreeTableView snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::control::TreeView<std::string>>())
    {
        CNAUI_GETTER("TreeView cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("TreeView centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("TreeView editable", getEditable, isEditable, "false");
        CNAUI_GETTER("TreeView fixedCellSize", getFixedCellSize, isFixedCellSize, "-1.0");
        CNAUI_GETTER("TreeView focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("TreeView opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("TreeView opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("TreeView padding", getPadding, isPadding, "Insets [top=1.0, right=1.0, bottom=1.0, left=1.0]");
        CNAUI_GETTER("TreeView pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("TreeView scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("TreeView snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::control::cell::ProgressBarTableCell<std::string>>())
    {
        CNAUI_GETTER("ProgressBarTableCell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("ProgressBarTableCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("ProgressBarTableCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("ProgressBarTableCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("ProgressBarTableCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("ProgressBarTableCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("ProgressBarTableCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("ProgressBarTableCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("ProgressBarTableCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("ProgressBarTableCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("ProgressBarTableCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("ProgressBarTableCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ProgressBarTableCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("ProgressBarTableCell padding", getPadding, isPadding, "Insets [top=2.2, right=2.2, bottom=2.2, left=2.2]");
        CNAUI_GETTER("ProgressBarTableCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("ProgressBarTableCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("ProgressBarTableCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("ProgressBarTableCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("ProgressBarTableCell textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("ProgressBarTableCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("ProgressBarTableCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("ProgressBarTableCell wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::cell::ProgressBarTreeTableCell<std::string>>())
    {
        CNAUI_GETTER("ProgressBarTreeTableCell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("ProgressBarTreeTableCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("ProgressBarTreeTableCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("ProgressBarTreeTableCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("ProgressBarTreeTableCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("ProgressBarTreeTableCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("ProgressBarTreeTableCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("ProgressBarTreeTableCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("ProgressBarTreeTableCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("ProgressBarTreeTableCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("ProgressBarTreeTableCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("ProgressBarTreeTableCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ProgressBarTreeTableCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("ProgressBarTreeTableCell padding", getPadding, isPadding, "Insets [top=3.3, right=2.2, bottom=1.1, left=2.2]");
        CNAUI_GETTER("ProgressBarTreeTableCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("ProgressBarTreeTableCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("ProgressBarTreeTableCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("ProgressBarTreeTableCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("ProgressBarTreeTableCell textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("ProgressBarTreeTableCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("ProgressBarTreeTableCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("ProgressBarTreeTableCell wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::cell::TextFieldListCell<std::string>>())
    {
        CNAUI_GETTER("TextFieldListCell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("TextFieldListCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("TextFieldListCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("TextFieldListCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("TextFieldListCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("TextFieldListCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("TextFieldListCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("TextFieldListCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("TextFieldListCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("TextFieldListCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("TextFieldListCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("TextFieldListCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("TextFieldListCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("TextFieldListCell padding", getPadding, isPadding, "Insets [top=3.3, right=7.6, bottom=3.3, left=7.6]");
        CNAUI_GETTER("TextFieldListCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("TextFieldListCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("TextFieldListCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("TextFieldListCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("TextFieldListCell textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("TextFieldListCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("TextFieldListCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("TextFieldListCell wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::cell::TextFieldTableCell<std::string, std::string>>())
    {
        CNAUI_GETTER("TextFieldTableCell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("TextFieldTableCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("TextFieldTableCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("TextFieldTableCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("TextFieldTableCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("TextFieldTableCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("TextFieldTableCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("TextFieldTableCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("TextFieldTableCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("TextFieldTableCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("TextFieldTableCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("TextFieldTableCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("TextFieldTableCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("TextFieldTableCell padding", getPadding, isPadding, "Insets [top=2.2, right=2.2, bottom=2.2, left=2.2]");
        CNAUI_GETTER("TextFieldTableCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("TextFieldTableCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("TextFieldTableCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("TextFieldTableCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("TextFieldTableCell textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("TextFieldTableCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("TextFieldTableCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("TextFieldTableCell wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::cell::TextFieldTreeCell<std::string>>())
    {
        CNAUI_GETTER("TextFieldTreeCell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("TextFieldTreeCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("TextFieldTreeCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("TextFieldTreeCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("TextFieldTreeCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("TextFieldTreeCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("TextFieldTreeCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("TextFieldTreeCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("TextFieldTreeCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("TextFieldTreeCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("TextFieldTreeCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("TextFieldTreeCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("TextFieldTreeCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("TextFieldTreeCell padding", getPadding, isPadding, "Insets [top=3.3, right=3.3, bottom=3.3, left=3.3]");
        CNAUI_GETTER("TextFieldTreeCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("TextFieldTreeCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("TextFieldTreeCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("TextFieldTreeCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("TextFieldTreeCell textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("TextFieldTreeCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("TextFieldTreeCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("TextFieldTreeCell wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::cell::TextFieldTreeTableCell<std::string, std::string>>())
    {
        CNAUI_GETTER("TextFieldTreeTableCell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("TextFieldTreeTableCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("TextFieldTreeTableCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("TextFieldTreeTableCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("TextFieldTreeTableCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("TextFieldTreeTableCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("TextFieldTreeTableCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("TextFieldTreeTableCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("TextFieldTreeTableCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("TextFieldTreeTableCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("TextFieldTreeTableCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("TextFieldTreeTableCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("TextFieldTreeTableCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("TextFieldTreeTableCell padding", getPadding, isPadding, "Insets [top=3.3, right=2.2, bottom=1.1, left=2.2]");
        CNAUI_GETTER("TextFieldTreeTableCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("TextFieldTreeTableCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("TextFieldTreeTableCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("TextFieldTreeTableCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("TextFieldTreeTableCell textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("TextFieldTreeTableCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("TextFieldTreeTableCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("TextFieldTreeTableCell wrapText", getWrapText, isWrapText, "false");
    }
    finish();
}
