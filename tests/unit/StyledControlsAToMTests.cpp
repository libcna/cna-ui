// SPDX-License-Identifier: MIT
// Written by tools/gen_defaults_test.py from tests/data/javafx-styled.txt: what nodes tell once they are in a scene and styled,
// next to JavaFX 21. Do not edit; the differences that are meant are in StyledKnown.cpp.
#include "GettersSupport.hpp"

#include "CNAUI/scene/control/Accordion.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/ButtonBar.hpp"
#include "CNAUI/scene/control/Cell.hpp"
#include "CNAUI/scene/control/CheckBox.hpp"
#include "CNAUI/scene/control/ChoiceBox.hpp"
#include "CNAUI/scene/control/ColorPicker.hpp"
#include "CNAUI/scene/control/ComboBox.hpp"
#include "CNAUI/scene/control/DateCell.hpp"
#include "CNAUI/scene/control/DatePicker.hpp"
#include "CNAUI/scene/control/DialogPane.hpp"
#include "CNAUI/scene/control/Hyperlink.hpp"
#include "CNAUI/scene/control/IndexedCell.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/control/ListCell.hpp"
#include "CNAUI/scene/control/ListView.hpp"
#include "CNAUI/scene/control/MenuBar.hpp"
#include "CNAUI/scene/control/MenuButton.hpp"
#include "CNAUI/scene/control/cell/CheckBoxListCell.hpp"
#include "CNAUI/scene/control/cell/CheckBoxTableCell.hpp"
#include "CNAUI/scene/control/cell/CheckBoxTreeCell.hpp"
#include "CNAUI/scene/control/cell/CheckBoxTreeTableCell.hpp"
#include "CNAUI/scene/control/cell/ChoiceBoxListCell.hpp"
#include "CNAUI/scene/control/cell/ChoiceBoxTableCell.hpp"
#include "CNAUI/scene/control/cell/ChoiceBoxTreeCell.hpp"
#include "CNAUI/scene/control/cell/ChoiceBoxTreeTableCell.hpp"
#include "CNAUI/scene/control/cell/ComboBoxListCell.hpp"
#include "CNAUI/scene/control/cell/ComboBoxTableCell.hpp"
#include "CNAUI/scene/control/cell/ComboBoxTreeCell.hpp"
#include "CNAUI/scene/control/cell/ComboBoxTreeTableCell.hpp"

TEST_F(StyledLikeJavaFX, ControlsAToM)
{
    if (auto o = shown<cnaui::scene::control::Accordion>())
    {
        CNAUI_GETTER("Accordion cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("Accordion centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("Accordion focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("Accordion opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Accordion opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("Accordion padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("Accordion pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("Accordion scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("Accordion snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::control::Button>())
    {
        CNAUI_GETTER("Button alignment", getAlignment, isAlignment, "CENTER");
        CNAUI_GETTER("Button cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("Button centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("Button contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("Button ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("Button focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("Button graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("Button labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("Button lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("Button mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "true");
        CNAUI_GETTER("Button opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Button opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("Button padding", getPadding, isPadding, "Insets [top=4.3, right=8.7, bottom=4.3, left=8.7]");
        CNAUI_GETTER("Button pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("Button scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("Button snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("Button textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("Button textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("Button textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("Button underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("Button wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::ButtonBar>())
    {
        CNAUI_GETTER("ButtonBar cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("ButtonBar centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("ButtonBar focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("ButtonBar opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ButtonBar opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("ButtonBar padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("ButtonBar pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("ButtonBar scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("ButtonBar snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::control::Cell<std::string>>())
    {
        CNAUI_GETTER("Cell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("Cell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("Cell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("Cell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("Cell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("Cell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("Cell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("Cell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("Cell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("Cell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("Cell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("Cell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Cell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("Cell padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("Cell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("Cell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("Cell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("Cell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("Cell textFill", getTextFill, isTextFill, "0x000000ff");
        CNAUI_GETTER("Cell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("Cell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("Cell wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::CheckBox>())
    {
        CNAUI_GETTER("CheckBox alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("CheckBox cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("CheckBox centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("CheckBox contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("CheckBox ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("CheckBox focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("CheckBox graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("CheckBox indeterminate", getIndeterminate, isIndeterminate, "false");
        CNAUI_GETTER("CheckBox labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=5.4]");
        CNAUI_GETTER("CheckBox lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("CheckBox mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "true");
        CNAUI_GETTER("CheckBox opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("CheckBox opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("CheckBox padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("CheckBox pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("CheckBox scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("CheckBox snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("CheckBox textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("CheckBox textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("CheckBox textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("CheckBox underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("CheckBox wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::ChoiceBox<std::string>>())
    {
        CNAUI_GETTER("ChoiceBox cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("ChoiceBox centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("ChoiceBox focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("ChoiceBox opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ChoiceBox opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("ChoiceBox padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("ChoiceBox pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("ChoiceBox scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("ChoiceBox snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::control::ColorPicker>())
    {
        CNAUI_GETTER("ColorPicker cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("ColorPicker centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("ColorPicker editable", getEditable, isEditable, "false");
        CNAUI_GETTER("ColorPicker focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("ColorPicker opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ColorPicker opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("ColorPicker padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("ColorPicker pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("ColorPicker scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("ColorPicker snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::control::ComboBox<std::string>>())
    {
        CNAUI_GETTER("ComboBox cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("ComboBox centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("ComboBox editable", getEditable, isEditable, "false");
        CNAUI_GETTER("ComboBox focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("ComboBox opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ComboBox opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("ComboBox padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("ComboBox pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("ComboBox scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("ComboBox snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::control::DateCell>())
    {
        CNAUI_GETTER("DateCell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("DateCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("DateCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("DateCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("DateCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("DateCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("DateCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("DateCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("DateCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("DateCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("DateCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("DateCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("DateCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("DateCell padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("DateCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("DateCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("DateCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("DateCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("DateCell textFill", getTextFill, isTextFill, "0x000000ff");
        CNAUI_GETTER("DateCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("DateCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("DateCell wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::DatePicker>())
    {
        CNAUI_GETTER("DatePicker cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("DatePicker centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("DatePicker editable", getEditable, isEditable, "true");
        CNAUI_GETTER("DatePicker focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("DatePicker opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("DatePicker opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("DatePicker padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("DatePicker pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("DatePicker scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("DatePicker showWeekNumbers", getShowWeekNumbers, isShowWeekNumbers, "false");
        CNAUI_GETTER("DatePicker snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::control::DialogPane>())
    {
        CNAUI_GETTER("DialogPane cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("DialogPane centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("DialogPane expanded", getExpanded, isExpanded, "false");
        CNAUI_GETTER("DialogPane focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("DialogPane opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("DialogPane opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("DialogPane padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("DialogPane pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("DialogPane scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("DialogPane snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::control::Hyperlink>())
    {
        CNAUI_GETTER("Hyperlink alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("Hyperlink cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("Hyperlink centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("Hyperlink contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("Hyperlink ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("Hyperlink focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("Hyperlink graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("Hyperlink labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("Hyperlink lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("Hyperlink mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("Hyperlink opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Hyperlink opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("Hyperlink padding", getPadding, isPadding, "Insets [top=2.2, right=3.3, bottom=2.2, left=3.3]");
        CNAUI_GETTER("Hyperlink pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("Hyperlink scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("Hyperlink snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("Hyperlink textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("Hyperlink textFill", getTextFill, isTextFill, "0x0096c9ff");
        CNAUI_GETTER("Hyperlink textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("Hyperlink underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("Hyperlink visited", getVisited, isVisited, "false");
        CNAUI_GETTER("Hyperlink wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::IndexedCell<std::string>>())
    {
        CNAUI_GETTER("IndexedCell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("IndexedCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("IndexedCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("IndexedCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("IndexedCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("IndexedCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("IndexedCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("IndexedCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("IndexedCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("IndexedCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("IndexedCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("IndexedCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("IndexedCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("IndexedCell padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("IndexedCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("IndexedCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("IndexedCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("IndexedCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("IndexedCell textFill", getTextFill, isTextFill, "0x000000ff");
        CNAUI_GETTER("IndexedCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("IndexedCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("IndexedCell wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::Label>())
    {
        CNAUI_GETTER("Label alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("Label cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("Label centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("Label contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("Label ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("Label focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("Label graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("Label labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("Label lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("Label mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("Label opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Label opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("Label padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("Label pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("Label scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("Label snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("Label textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("Label textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("Label textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("Label underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("Label wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::ListCell<std::string>>())
    {
        CNAUI_GETTER("ListCell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("ListCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("ListCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("ListCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("ListCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("ListCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("ListCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("ListCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("ListCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("ListCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("ListCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("ListCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ListCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("ListCell padding", getPadding, isPadding, "Insets [top=3.3, right=7.6, bottom=3.3, left=7.6]");
        CNAUI_GETTER("ListCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("ListCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("ListCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("ListCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("ListCell textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("ListCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("ListCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("ListCell wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::ListView<std::string>>())
    {
        CNAUI_GETTER("ListView cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("ListView centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("ListView editable", getEditable, isEditable, "false");
        CNAUI_GETTER("ListView fixedCellSize", getFixedCellSize, isFixedCellSize, "-1.0");
        CNAUI_GETTER("ListView focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("ListView opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ListView opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("ListView orientation", getOrientation, isOrientation, "VERTICAL");
        CNAUI_GETTER("ListView padding", getPadding, isPadding, "Insets [top=1.0, right=1.0, bottom=1.0, left=1.0]");
        CNAUI_GETTER("ListView pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("ListView scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("ListView snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::control::MenuBar>())
    {
        CNAUI_GETTER("MenuBar cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("MenuBar centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("MenuBar focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("MenuBar opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("MenuBar opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("MenuBar padding", getPadding, isPadding, "Insets [top=0.0, right=8.7, bottom=0.0, left=8.7]");
        CNAUI_GETTER("MenuBar pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("MenuBar scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("MenuBar snapToPixel", getSnapToPixel, isSnapToPixel, "true");
    }
    if (auto o = shown<cnaui::scene::control::MenuButton>())
    {
        CNAUI_GETTER("MenuButton alignment", getAlignment, isAlignment, "CENTER");
        CNAUI_GETTER("MenuButton cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("MenuButton centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("MenuButton contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("MenuButton ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("MenuButton focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("MenuButton graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("MenuButton labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("MenuButton lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("MenuButton mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "true");
        CNAUI_GETTER("MenuButton opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("MenuButton opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("MenuButton padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("MenuButton pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("MenuButton scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("MenuButton snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("MenuButton textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("MenuButton textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("MenuButton textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("MenuButton underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("MenuButton wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::cell::CheckBoxListCell<std::string>>())
    {
        CNAUI_GETTER("CheckBoxListCell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("CheckBoxListCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("CheckBoxListCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("CheckBoxListCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("CheckBoxListCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("CheckBoxListCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("CheckBoxListCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("CheckBoxListCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("CheckBoxListCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("CheckBoxListCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("CheckBoxListCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("CheckBoxListCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("CheckBoxListCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("CheckBoxListCell padding", getPadding, isPadding, "Insets [top=3.3, right=7.6, bottom=3.3, left=7.6]");
        CNAUI_GETTER("CheckBoxListCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("CheckBoxListCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("CheckBoxListCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("CheckBoxListCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("CheckBoxListCell textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("CheckBoxListCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("CheckBoxListCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("CheckBoxListCell wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::cell::CheckBoxTableCell<std::string, std::string>>())
    {
        CNAUI_GETTER("CheckBoxTableCell alignment", getAlignment, isAlignment, "CENTER");
        CNAUI_GETTER("CheckBoxTableCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("CheckBoxTableCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("CheckBoxTableCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("CheckBoxTableCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("CheckBoxTableCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("CheckBoxTableCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("CheckBoxTableCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("CheckBoxTableCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("CheckBoxTableCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("CheckBoxTableCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("CheckBoxTableCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("CheckBoxTableCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("CheckBoxTableCell padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("CheckBoxTableCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("CheckBoxTableCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("CheckBoxTableCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("CheckBoxTableCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("CheckBoxTableCell textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("CheckBoxTableCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("CheckBoxTableCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("CheckBoxTableCell wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::cell::CheckBoxTreeCell<std::string>>())
    {
        CNAUI_GETTER("CheckBoxTreeCell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("CheckBoxTreeCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("CheckBoxTreeCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("CheckBoxTreeCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("CheckBoxTreeCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("CheckBoxTreeCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("CheckBoxTreeCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("CheckBoxTreeCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("CheckBoxTreeCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("CheckBoxTreeCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("CheckBoxTreeCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("CheckBoxTreeCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("CheckBoxTreeCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("CheckBoxTreeCell padding", getPadding, isPadding, "Insets [top=3.3, right=3.3, bottom=3.3, left=3.3]");
        CNAUI_GETTER("CheckBoxTreeCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("CheckBoxTreeCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("CheckBoxTreeCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("CheckBoxTreeCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("CheckBoxTreeCell textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("CheckBoxTreeCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("CheckBoxTreeCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("CheckBoxTreeCell wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::cell::CheckBoxTreeTableCell<std::string, std::string>>())
    {
        CNAUI_GETTER("CheckBoxTreeTableCell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("CheckBoxTreeTableCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("CheckBoxTreeTableCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("CheckBoxTreeTableCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("CheckBoxTreeTableCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("CheckBoxTreeTableCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("CheckBoxTreeTableCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("CheckBoxTreeTableCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("CheckBoxTreeTableCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("CheckBoxTreeTableCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("CheckBoxTreeTableCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("CheckBoxTreeTableCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("CheckBoxTreeTableCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("CheckBoxTreeTableCell padding", getPadding, isPadding, "Insets [top=3.3, right=2.2, bottom=1.1, left=2.2]");
        CNAUI_GETTER("CheckBoxTreeTableCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("CheckBoxTreeTableCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("CheckBoxTreeTableCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("CheckBoxTreeTableCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("CheckBoxTreeTableCell textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("CheckBoxTreeTableCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("CheckBoxTreeTableCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("CheckBoxTreeTableCell wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::cell::ChoiceBoxListCell<std::string>>())
    {
        CNAUI_GETTER("ChoiceBoxListCell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("ChoiceBoxListCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("ChoiceBoxListCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("ChoiceBoxListCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("ChoiceBoxListCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("ChoiceBoxListCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("ChoiceBoxListCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("ChoiceBoxListCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("ChoiceBoxListCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("ChoiceBoxListCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("ChoiceBoxListCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("ChoiceBoxListCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ChoiceBoxListCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("ChoiceBoxListCell padding", getPadding, isPadding, "Insets [top=3.3, right=7.6, bottom=3.3, left=7.6]");
        CNAUI_GETTER("ChoiceBoxListCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("ChoiceBoxListCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("ChoiceBoxListCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("ChoiceBoxListCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("ChoiceBoxListCell textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("ChoiceBoxListCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("ChoiceBoxListCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("ChoiceBoxListCell wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::cell::ChoiceBoxTableCell<std::string, std::string>>())
    {
        CNAUI_GETTER("ChoiceBoxTableCell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("ChoiceBoxTableCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("ChoiceBoxTableCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("ChoiceBoxTableCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("ChoiceBoxTableCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("ChoiceBoxTableCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("ChoiceBoxTableCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("ChoiceBoxTableCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("ChoiceBoxTableCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("ChoiceBoxTableCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("ChoiceBoxTableCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("ChoiceBoxTableCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ChoiceBoxTableCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("ChoiceBoxTableCell padding", getPadding, isPadding, "Insets [top=2.2, right=2.2, bottom=2.2, left=2.2]");
        CNAUI_GETTER("ChoiceBoxTableCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("ChoiceBoxTableCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("ChoiceBoxTableCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("ChoiceBoxTableCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("ChoiceBoxTableCell textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("ChoiceBoxTableCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("ChoiceBoxTableCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("ChoiceBoxTableCell wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::cell::ChoiceBoxTreeCell<std::string>>())
    {
        CNAUI_GETTER("ChoiceBoxTreeCell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("ChoiceBoxTreeCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("ChoiceBoxTreeCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("ChoiceBoxTreeCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("ChoiceBoxTreeCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("ChoiceBoxTreeCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("ChoiceBoxTreeCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("ChoiceBoxTreeCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("ChoiceBoxTreeCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("ChoiceBoxTreeCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("ChoiceBoxTreeCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("ChoiceBoxTreeCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ChoiceBoxTreeCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("ChoiceBoxTreeCell padding", getPadding, isPadding, "Insets [top=3.3, right=3.3, bottom=3.3, left=3.3]");
        CNAUI_GETTER("ChoiceBoxTreeCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("ChoiceBoxTreeCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("ChoiceBoxTreeCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("ChoiceBoxTreeCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("ChoiceBoxTreeCell textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("ChoiceBoxTreeCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("ChoiceBoxTreeCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("ChoiceBoxTreeCell wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::cell::ChoiceBoxTreeTableCell<std::string, std::string>>())
    {
        CNAUI_GETTER("ChoiceBoxTreeTableCell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("ChoiceBoxTreeTableCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("ChoiceBoxTreeTableCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("ChoiceBoxTreeTableCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("ChoiceBoxTreeTableCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("ChoiceBoxTreeTableCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("ChoiceBoxTreeTableCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("ChoiceBoxTreeTableCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("ChoiceBoxTreeTableCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("ChoiceBoxTreeTableCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("ChoiceBoxTreeTableCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("ChoiceBoxTreeTableCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ChoiceBoxTreeTableCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("ChoiceBoxTreeTableCell padding", getPadding, isPadding, "Insets [top=3.3, right=2.2, bottom=1.1, left=2.2]");
        CNAUI_GETTER("ChoiceBoxTreeTableCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("ChoiceBoxTreeTableCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("ChoiceBoxTreeTableCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("ChoiceBoxTreeTableCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("ChoiceBoxTreeTableCell textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("ChoiceBoxTreeTableCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("ChoiceBoxTreeTableCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("ChoiceBoxTreeTableCell wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::cell::ComboBoxListCell<std::string>>())
    {
        CNAUI_GETTER("ComboBoxListCell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("ComboBoxListCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("ComboBoxListCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("ComboBoxListCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("ComboBoxListCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("ComboBoxListCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("ComboBoxListCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("ComboBoxListCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("ComboBoxListCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("ComboBoxListCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("ComboBoxListCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("ComboBoxListCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ComboBoxListCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("ComboBoxListCell padding", getPadding, isPadding, "Insets [top=3.3, right=7.6, bottom=3.3, left=7.6]");
        CNAUI_GETTER("ComboBoxListCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("ComboBoxListCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("ComboBoxListCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("ComboBoxListCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("ComboBoxListCell textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("ComboBoxListCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("ComboBoxListCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("ComboBoxListCell wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::cell::ComboBoxTableCell<std::string, std::string>>())
    {
        CNAUI_GETTER("ComboBoxTableCell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("ComboBoxTableCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("ComboBoxTableCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("ComboBoxTableCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("ComboBoxTableCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("ComboBoxTableCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("ComboBoxTableCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("ComboBoxTableCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("ComboBoxTableCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("ComboBoxTableCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("ComboBoxTableCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("ComboBoxTableCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ComboBoxTableCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("ComboBoxTableCell padding", getPadding, isPadding, "Insets [top=2.2, right=2.2, bottom=2.2, left=2.2]");
        CNAUI_GETTER("ComboBoxTableCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("ComboBoxTableCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("ComboBoxTableCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("ComboBoxTableCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("ComboBoxTableCell textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("ComboBoxTableCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("ComboBoxTableCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("ComboBoxTableCell wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::cell::ComboBoxTreeCell<std::string>>())
    {
        CNAUI_GETTER("ComboBoxTreeCell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("ComboBoxTreeCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("ComboBoxTreeCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("ComboBoxTreeCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("ComboBoxTreeCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("ComboBoxTreeCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("ComboBoxTreeCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("ComboBoxTreeCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("ComboBoxTreeCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("ComboBoxTreeCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("ComboBoxTreeCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("ComboBoxTreeCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ComboBoxTreeCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("ComboBoxTreeCell padding", getPadding, isPadding, "Insets [top=3.3, right=3.3, bottom=3.3, left=3.3]");
        CNAUI_GETTER("ComboBoxTreeCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("ComboBoxTreeCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("ComboBoxTreeCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("ComboBoxTreeCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("ComboBoxTreeCell textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("ComboBoxTreeCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("ComboBoxTreeCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("ComboBoxTreeCell wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = shown<cnaui::scene::control::cell::ComboBoxTreeTableCell<std::string, std::string>>())
    {
        CNAUI_GETTER("ComboBoxTreeTableCell alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("ComboBoxTreeTableCell cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("ComboBoxTreeTableCell centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("ComboBoxTreeTableCell contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("ComboBoxTreeTableCell editable", getEditable, isEditable, "true");
        CNAUI_GETTER("ComboBoxTreeTableCell ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("ComboBoxTreeTableCell focusTraversable", getFocusTraversable, isFocusTraversable, "false");
        CNAUI_GETTER("ComboBoxTreeTableCell graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("ComboBoxTreeTableCell labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("ComboBoxTreeTableCell lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("ComboBoxTreeTableCell mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "false");
        CNAUI_GETTER("ComboBoxTreeTableCell opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ComboBoxTreeTableCell opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("ComboBoxTreeTableCell padding", getPadding, isPadding, "Insets [top=3.3, right=2.2, bottom=1.1, left=2.2]");
        CNAUI_GETTER("ComboBoxTreeTableCell pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("ComboBoxTreeTableCell scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("ComboBoxTreeTableCell snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("ComboBoxTreeTableCell textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("ComboBoxTreeTableCell textFill", getTextFill, isTextFill, "0x333333ff");
        CNAUI_GETTER("ComboBoxTreeTableCell textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("ComboBoxTreeTableCell underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("ComboBoxTreeTableCell wrapText", getWrapText, isWrapText, "false");
    }
    finish();
}
