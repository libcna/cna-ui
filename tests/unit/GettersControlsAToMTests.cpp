// SPDX-License-Identifier: MIT
// Written by tools/gen_defaults_test.py from tests/data/javafx-defaults.txt: what the getters of new objects tell,
// next to JavaFX 21. Do not edit; the differences that are meant are in GettersSupport.hpp.
#include "GettersSupport.hpp"

#include "CNAUI/scene/control/Accordion.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/ButtonBar.hpp"
#include "CNAUI/scene/control/Cell.hpp"
#include "CNAUI/scene/control/CheckBox.hpp"
#include "CNAUI/scene/control/CheckBoxTreeItem.hpp"
#include "CNAUI/scene/control/CheckMenuItem.hpp"
#include "CNAUI/scene/control/ChoiceBox.hpp"
#include "CNAUI/scene/control/ChoiceDialog.hpp"
#include "CNAUI/scene/control/ColorPicker.hpp"
#include "CNAUI/scene/control/ComboBox.hpp"
#include "CNAUI/scene/control/ContextMenu.hpp"
#include "CNAUI/scene/control/CustomMenuItem.hpp"
#include "CNAUI/scene/control/DateCell.hpp"
#include "CNAUI/scene/control/DatePicker.hpp"
#include "CNAUI/scene/control/Dialog.hpp"
#include "CNAUI/scene/control/DialogPane.hpp"
#include "CNAUI/scene/control/Hyperlink.hpp"
#include "CNAUI/scene/control/IndexedCell.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/control/ListCell.hpp"
#include "CNAUI/scene/control/ListView.hpp"
#include "CNAUI/scene/control/Menu.hpp"
#include "CNAUI/scene/control/MenuBar.hpp"
#include "CNAUI/scene/control/MenuButton.hpp"
#include "CNAUI/scene/control/MenuItem.hpp"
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

TEST_F(GettersLikeJavaFX, ControlsAToM)
{
    if (auto o = make<cnaui::scene::control::Accordion>())
    {
        CNAUI_GETTER("Accordion accessibleRole", getAccessibleRole, isAccessibleRole, "PARENT");
        CNAUI_GETTER("Accordion typeSelector", getTypeSelector, isTypeSelector, "\"Accordion\"");
    }
    if (auto o = make<cnaui::scene::control::Button>())
    {
        CNAUI_GETTER("Button accessibleHelp", getAccessibleHelp, isAccessibleHelp, "null");
        CNAUI_GETTER("Button accessibleRole", getAccessibleRole, isAccessibleRole, "BUTTON");
        CNAUI_GETTER("Button accessibleRoleDescription", getAccessibleRoleDescription, isAccessibleRoleDescription, "null");
        CNAUI_GETTER("Button accessibleText", getAccessibleText, isAccessibleText, "null");
        CNAUI_GETTER("Button alignment", getAlignment, isAlignment, "CENTER_LEFT");
        CNAUI_GETTER("Button armed", getArmed, isArmed, "false");
        CNAUI_GETTER("Button baselineOffset", getBaselineOffset, isBaselineOffset, "0.0");
        CNAUI_GETTER("Button blendMode", getBlendMode, isBlendMode, "null");
        CNAUI_GETTER("Button cache", getCache, isCache, "false");
        CNAUI_GETTER("Button cacheHint", getCacheHint, isCacheHint, "DEFAULT");
        CNAUI_GETTER("Button cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("Button cancelButton", getCancelButton, isCancelButton, "false");
        CNAUI_GETTER("Button centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("Button contentBias", getContentBias, isContentBias, "null");
        CNAUI_GETTER("Button contentDisplay", getContentDisplay, isContentDisplay, "LEFT");
        CNAUI_GETTER("Button defaultButton", getDefaultButton, isDefaultButton, "false");
        CNAUI_GETTER("Button depthTest", getDepthTest, isDepthTest, "INHERIT");
        CNAUI_GETTER("Button disable", getDisable, isDisable, "false");
        CNAUI_GETTER("Button disabled", getDisabled, isDisabled, "false");
        CNAUI_GETTER("Button effectiveNodeOrientation", getEffectiveNodeOrientation, isEffectiveNodeOrientation, "LEFT_TO_RIGHT");
        CNAUI_GETTER("Button ellipsisString", getEllipsisString, isEllipsisString, "\"...\"");
        CNAUI_GETTER("Button focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("Button focusVisible", getFocusVisible, isFocusVisible, "false");
        CNAUI_GETTER("Button focusWithin", getFocusWithin, isFocusWithin, "false");
        CNAUI_GETTER("Button focused", getFocused, isFocused, "false");
        CNAUI_GETTER("Button graphicTextGap", getGraphicTextGap, isGraphicTextGap, "4.0");
        CNAUI_GETTER("Button height", getHeight, isHeight, "0.0");
        CNAUI_GETTER("Button hover", getHover, isHover, "false");
        CNAUI_GETTER("Button id", getId, isId, "null");
        CNAUI_GETTER("Button insets", getInsets, isInsets, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("Button labelPadding", getLabelPadding, isLabelPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("Button layoutX", getLayoutX, isLayoutX, "0.0");
        CNAUI_GETTER("Button layoutY", getLayoutY, isLayoutY, "0.0");
        CNAUI_GETTER("Button lineSpacing", getLineSpacing, isLineSpacing, "0.0");
        CNAUI_GETTER("Button managed", getManaged, isManaged, "true");
        CNAUI_GETTER("Button maxHeight", getMaxHeight, isMaxHeight, "-1.0");
        CNAUI_GETTER("Button maxWidth", getMaxWidth, isMaxWidth, "-1.0");
        CNAUI_GETTER("Button minHeight", getMinHeight, isMinHeight, "-1.0");
        CNAUI_GETTER("Button minWidth", getMinWidth, isMinWidth, "-1.0");
        CNAUI_GETTER("Button mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "true");
        CNAUI_GETTER("Button mouseTransparent", getMouseTransparent, isMouseTransparent, "false");
        CNAUI_GETTER("Button needsLayout", getNeedsLayout, isNeedsLayout, "true");
        CNAUI_GETTER("Button nodeOrientation", getNodeOrientation, isNodeOrientation, "INHERIT");
        CNAUI_GETTER("Button opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("Button opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("Button padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("Button pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("Button prefHeight", getPrefHeight, isPrefHeight, "-1.0");
        CNAUI_GETTER("Button prefWidth", getPrefWidth, isPrefWidth, "-1.0");
        CNAUI_GETTER("Button pressed", getPressed, isPressed, "false");
        CNAUI_GETTER("Button resizable", getResizable, isResizable, "true");
        CNAUI_GETTER("Button rotate", getRotate, isRotate, "0.0");
        CNAUI_GETTER("Button rotationAxis", getRotationAxis, isRotationAxis, "Point3D [x = 0.0, y = 0.0, z = 1.0]");
        CNAUI_GETTER("Button scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("Button scaleX", getScaleX, isScaleX, "1.0");
        CNAUI_GETTER("Button scaleY", getScaleY, isScaleY, "1.0");
        CNAUI_GETTER("Button scaleZ", getScaleZ, isScaleZ, "1.0");
        CNAUI_GETTER("Button snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("Button style", getStyle, isStyle, "\"\"");
        CNAUI_GETTER("Button text", getText, isText, "\"\"");
        CNAUI_GETTER("Button textAlignment", getTextAlignment, isTextAlignment, "LEFT");
        CNAUI_GETTER("Button textFill", getTextFill, isTextFill, "0x000000ff");
        CNAUI_GETTER("Button textOverrun", getTextOverrun, isTextOverrun, "ELLIPSIS");
        CNAUI_GETTER("Button translateX", getTranslateX, isTranslateX, "0.0");
        CNAUI_GETTER("Button translateY", getTranslateY, isTranslateY, "0.0");
        CNAUI_GETTER("Button translateZ", getTranslateZ, isTranslateZ, "0.0");
        CNAUI_GETTER("Button typeSelector", getTypeSelector, isTypeSelector, "\"Button\"");
        CNAUI_GETTER("Button underline", getUnderline, isUnderline, "false");
        CNAUI_GETTER("Button userAgentStylesheet", getUserAgentStylesheet, isUserAgentStylesheet, "null");
        CNAUI_GETTER("Button viewOrder", getViewOrder, isViewOrder, "0.0");
        CNAUI_GETTER("Button visible", getVisible, isVisible, "true");
        CNAUI_GETTER("Button width", getWidth, isWidth, "0.0");
        CNAUI_GETTER("Button wrapText", getWrapText, isWrapText, "false");
    }
    if (auto o = make<cnaui::scene::control::ButtonBar>())
    {
        CNAUI_GETTER("ButtonBar accessibleRole", getAccessibleRole, isAccessibleRole, "PARENT");
        CNAUI_GETTER("ButtonBar buttonMinWidth", getButtonMinWidth, isButtonMinWidth, "85.0");
        CNAUI_GETTER("ButtonBar buttonOrder", getButtonOrder, isButtonOrder, "\"L_HE+UNYACBXIO_R\"");
        CNAUI_GETTER("ButtonBar typeSelector", getTypeSelector, isTypeSelector, "\"ButtonBar\"");
    }
    if (auto o = make<cnaui::scene::control::Cell<std::string>>())
    {
        CNAUI_GETTER("Cell accessibleRole", getAccessibleRole, isAccessibleRole, "PARENT");
        CNAUI_GETTER("Cell typeSelector", getTypeSelector, isTypeSelector, "\"Cell\"");
    }
    if (auto o = make<cnaui::scene::control::CheckBox>())
    {
        CNAUI_GETTER("CheckBox accessibleRole", getAccessibleRole, isAccessibleRole, "CHECK_BOX");
        CNAUI_GETTER("CheckBox allowIndeterminate", getAllowIndeterminate, isAllowIndeterminate, "false");
        CNAUI_GETTER("CheckBox armed", getArmed, isArmed, "false");
        CNAUI_GETTER("CheckBox focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("CheckBox indeterminate", getIndeterminate, isIndeterminate, "false");
        CNAUI_GETTER("CheckBox mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "true");
        CNAUI_GETTER("CheckBox text", getText, isText, "\"\"");
        CNAUI_GETTER("CheckBox typeSelector", getTypeSelector, isTypeSelector, "\"CheckBox\"");
    }
    if (auto o = make<cnaui::scene::control::CheckBoxTreeItem<std::string>>())
    {
        CNAUI_GETTER("CheckBoxTreeItem expanded", getExpanded, isExpanded, "false");
        CNAUI_GETTER("CheckBoxTreeItem independent", getIndependent, isIndependent, "false");
        CNAUI_GETTER("CheckBoxTreeItem indeterminate", getIndeterminate, isIndeterminate, "false");
        CNAUI_GETTER("CheckBoxTreeItem leaf", getLeaf, isLeaf, "true");
    }
    if (auto o = make<cnaui::scene::control::CheckMenuItem>())
    {
        CNAUI_GETTER("CheckMenuItem mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "true");
        CNAUI_GETTER("CheckMenuItem style", getStyle, isStyle, "null");
    }
    if (auto o = make<cnaui::scene::control::ChoiceBox<std::string>>())
    {
        CNAUI_GETTER("ChoiceBox accessibleRole", getAccessibleRole, isAccessibleRole, "COMBO_BOX");
        CNAUI_GETTER("ChoiceBox focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("ChoiceBox showing", getShowing, isShowing, "false");
        CNAUI_GETTER("ChoiceBox typeSelector", getTypeSelector, isTypeSelector, "\"ChoiceBox\"");
    }
    if (auto o = make<cnaui::scene::control::ChoiceDialog<std::string>>())
    {
        CNAUI_GETTER("ChoiceDialog contentText", getContentText, isContentText, "null");
        CNAUI_GETTER("ChoiceDialog headerText", getHeaderText, isHeaderText, "\"Confirmation\"");
        CNAUI_GETTER("ChoiceDialog height", getHeight, isHeight, "NaN");
        CNAUI_GETTER("ChoiceDialog modality", getModality, isModality, "APPLICATION_MODAL");
        CNAUI_GETTER("ChoiceDialog resizable", getResizable, isResizable, "false");
        CNAUI_GETTER("ChoiceDialog showing", getShowing, isShowing, "false");
        CNAUI_GETTER("ChoiceDialog title", getTitle, isTitle, "\"Confirmation\"");
        CNAUI_GETTER("ChoiceDialog width", getWidth, isWidth, "NaN");
        CNAUI_GETTER("ChoiceDialog x", getX, isX, "NaN");
        CNAUI_GETTER("ChoiceDialog y", getY, isY, "NaN");
    }
    if (auto o = make<cnaui::scene::control::ColorPicker>())
    {
        CNAUI_GETTER("ColorPicker accessibleRole", getAccessibleRole, isAccessibleRole, "PARENT");
        CNAUI_GETTER("ColorPicker armed", getArmed, isArmed, "false");
        CNAUI_GETTER("ColorPicker editable", getEditable, isEditable, "false");
        CNAUI_GETTER("ColorPicker focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("ColorPicker promptText", getPromptText, isPromptText, "null");
        CNAUI_GETTER("ColorPicker showing", getShowing, isShowing, "false");
        CNAUI_GETTER("ColorPicker typeSelector", getTypeSelector, isTypeSelector, "\"ColorPicker\"");
    }
    if (auto o = make<cnaui::scene::control::ComboBox<std::string>>())
    {
        CNAUI_GETTER("ComboBox accessibleRole", getAccessibleRole, isAccessibleRole, "COMBO_BOX");
        CNAUI_GETTER("ComboBox armed", getArmed, isArmed, "false");
        CNAUI_GETTER("ComboBox editable", getEditable, isEditable, "false");
        CNAUI_GETTER("ComboBox focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("ComboBox promptText", getPromptText, isPromptText, "null");
        CNAUI_GETTER("ComboBox showing", getShowing, isShowing, "false");
        CNAUI_GETTER("ComboBox typeSelector", getTypeSelector, isTypeSelector, "\"ComboBox\"");
        CNAUI_GETTER("ComboBox visibleRowCount", getVisibleRowCount, isVisibleRowCount, "10");
    }
    if (auto o = make<cnaui::scene::control::ContextMenu>())
    {
        CNAUI_GETTER("ContextMenu anchorLocation", getAnchorLocation, isAnchorLocation, "CONTENT_TOP_LEFT");
        CNAUI_GETTER("ContextMenu anchorX", getAnchorX, isAnchorX, "NaN");
        CNAUI_GETTER("ContextMenu anchorY", getAnchorY, isAnchorY, "NaN");
        CNAUI_GETTER("ContextMenu autoFix", getAutoFix, isAutoFix, "true");
        CNAUI_GETTER("ContextMenu autoHide", getAutoHide, isAutoHide, "true");
        CNAUI_GETTER("ContextMenu consumeAutoHidingEvents", getConsumeAutoHidingEvents, isConsumeAutoHidingEvents, "false");
        CNAUI_GETTER("ContextMenu forceIntegerRenderScale", getForceIntegerRenderScale, isForceIntegerRenderScale, "false");
        CNAUI_GETTER("ContextMenu hideOnEscape", getHideOnEscape, isHideOnEscape, "true");
        CNAUI_GETTER("ContextMenu outputScaleX", getOutputScaleX, isOutputScaleX, "1.0");
        CNAUI_GETTER("ContextMenu outputScaleY", getOutputScaleY, isOutputScaleY, "1.0");
        CNAUI_GETTER("ContextMenu renderScaleX", getRenderScaleX, isRenderScaleX, "1.0");
        CNAUI_GETTER("ContextMenu renderScaleY", getRenderScaleY, isRenderScaleY, "1.0");
        CNAUI_GETTER("ContextMenu showing", getShowing, isShowing, "false");
        CNAUI_GETTER("ContextMenu typeSelector", getTypeSelector, isTypeSelector, "\"PopupControl\"");
        CNAUI_GETTER("ContextMenu x", getX, isX, "NaN");
        CNAUI_GETTER("ContextMenu y", getY, isY, "NaN");
    }
    if (auto o = make<cnaui::scene::control::CustomMenuItem>())
    {
        CNAUI_GETTER("CustomMenuItem hideOnClick", getHideOnClick, isHideOnClick, "true");
        CNAUI_GETTER("CustomMenuItem mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "true");
        CNAUI_GETTER("CustomMenuItem style", getStyle, isStyle, "null");
    }
    if (auto o = make<cnaui::scene::control::DateCell>())
    {
        CNAUI_GETTER("DateCell accessibleRole", getAccessibleRole, isAccessibleRole, "TEXT");
        CNAUI_GETTER("DateCell typeSelector", getTypeSelector, isTypeSelector, "\"DateCell\"");
    }
    if (auto o = make<cnaui::scene::control::DatePicker>())
    {
        CNAUI_GETTER("DatePicker accessibleRole", getAccessibleRole, isAccessibleRole, "DATE_PICKER");
        CNAUI_GETTER("DatePicker armed", getArmed, isArmed, "false");
        CNAUI_GETTER("DatePicker focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("DatePicker promptText", getPromptText, isPromptText, "null");
        CNAUI_GETTER("DatePicker showWeekNumbers", getShowWeekNumbers, isShowWeekNumbers, "false");
        CNAUI_GETTER("DatePicker showing", getShowing, isShowing, "false");
        CNAUI_GETTER("DatePicker typeSelector", getTypeSelector, isTypeSelector, "\"DatePicker\"");
    }
    if (auto o = make<cnaui::scene::control::Dialog<std::string>>())
    {
        CNAUI_GETTER("Dialog contentText", getContentText, isContentText, "null");
        CNAUI_GETTER("Dialog headerText", getHeaderText, isHeaderText, "null");
        CNAUI_GETTER("Dialog height", getHeight, isHeight, "NaN");
        CNAUI_GETTER("Dialog modality", getModality, isModality, "APPLICATION_MODAL");
        CNAUI_GETTER("Dialog resizable", getResizable, isResizable, "false");
        CNAUI_GETTER("Dialog showing", getShowing, isShowing, "false");
        CNAUI_GETTER("Dialog title", getTitle, isTitle, "null");
        CNAUI_GETTER("Dialog width", getWidth, isWidth, "NaN");
        CNAUI_GETTER("Dialog x", getX, isX, "NaN");
        CNAUI_GETTER("Dialog y", getY, isY, "NaN");
    }
    if (auto o = make<cnaui::scene::control::DialogPane>())
    {
        CNAUI_GETTER("DialogPane accessibleRole", getAccessibleRole, isAccessibleRole, "DIALOG");
        CNAUI_GETTER("DialogPane contentText", getContentText, isContentText, "null");
        CNAUI_GETTER("DialogPane expanded", getExpanded, isExpanded, "false");
        CNAUI_GETTER("DialogPane headerText", getHeaderText, isHeaderText, "null");
        CNAUI_GETTER("DialogPane typeSelector", getTypeSelector, isTypeSelector, "\"DialogPane\"");
    }
    if (auto o = make<cnaui::scene::control::Hyperlink>())
    {
        CNAUI_GETTER("Hyperlink accessibleRole", getAccessibleRole, isAccessibleRole, "HYPERLINK");
        CNAUI_GETTER("Hyperlink armed", getArmed, isArmed, "false");
        CNAUI_GETTER("Hyperlink focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("Hyperlink text", getText, isText, "\"\"");
        CNAUI_GETTER("Hyperlink typeSelector", getTypeSelector, isTypeSelector, "\"Hyperlink\"");
        CNAUI_GETTER("Hyperlink visited", getVisited, isVisited, "false");
    }
    if (auto o = make<cnaui::scene::control::IndexedCell<std::string>>())
    {
        CNAUI_GETTER("IndexedCell accessibleRole", getAccessibleRole, isAccessibleRole, "PARENT");
        CNAUI_GETTER("IndexedCell typeSelector", getTypeSelector, isTypeSelector, "\"IndexedCell\"");
    }
    if (auto o = make<cnaui::scene::control::Label>())
    {
        CNAUI_GETTER("Label accessibleRole", getAccessibleRole, isAccessibleRole, "TEXT");
        CNAUI_GETTER("Label text", getText, isText, "\"\"");
        CNAUI_GETTER("Label typeSelector", getTypeSelector, isTypeSelector, "\"Label\"");
    }
    if (auto o = make<cnaui::scene::control::ListCell<std::string>>())
    {
        CNAUI_GETTER("ListCell accessibleRole", getAccessibleRole, isAccessibleRole, "LIST_ITEM");
        CNAUI_GETTER("ListCell typeSelector", getTypeSelector, isTypeSelector, "\"ListCell\"");
    }
    if (auto o = make<cnaui::scene::control::ListView<std::string>>())
    {
        CNAUI_GETTER("ListView accessibleHelp", getAccessibleHelp, isAccessibleHelp, "null");
        CNAUI_GETTER("ListView accessibleRole", getAccessibleRole, isAccessibleRole, "LIST_VIEW");
        CNAUI_GETTER("ListView accessibleRoleDescription", getAccessibleRoleDescription, isAccessibleRoleDescription, "null");
        CNAUI_GETTER("ListView accessibleText", getAccessibleText, isAccessibleText, "null");
        CNAUI_GETTER("ListView baselineOffset", getBaselineOffset, isBaselineOffset, "0.0");
        CNAUI_GETTER("ListView blendMode", getBlendMode, isBlendMode, "null");
        CNAUI_GETTER("ListView cache", getCache, isCache, "false");
        CNAUI_GETTER("ListView cacheHint", getCacheHint, isCacheHint, "DEFAULT");
        CNAUI_GETTER("ListView cacheShape", getCacheShape, isCacheShape, "true");
        CNAUI_GETTER("ListView centerShape", getCenterShape, isCenterShape, "true");
        CNAUI_GETTER("ListView contentBias", getContentBias, isContentBias, "null");
        CNAUI_GETTER("ListView depthTest", getDepthTest, isDepthTest, "INHERIT");
        CNAUI_GETTER("ListView disable", getDisable, isDisable, "false");
        CNAUI_GETTER("ListView disabled", getDisabled, isDisabled, "false");
        CNAUI_GETTER("ListView editable", getEditable, isEditable, "false");
        CNAUI_GETTER("ListView editingIndex", getEditingIndex, isEditingIndex, "-1");
        CNAUI_GETTER("ListView effectiveNodeOrientation", getEffectiveNodeOrientation, isEffectiveNodeOrientation, "LEFT_TO_RIGHT");
        CNAUI_GETTER("ListView fixedCellSize", getFixedCellSize, isFixedCellSize, "-1.0");
        CNAUI_GETTER("ListView focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("ListView focusVisible", getFocusVisible, isFocusVisible, "false");
        CNAUI_GETTER("ListView focusWithin", getFocusWithin, isFocusWithin, "false");
        CNAUI_GETTER("ListView focused", getFocused, isFocused, "false");
        CNAUI_GETTER("ListView height", getHeight, isHeight, "0.0");
        CNAUI_GETTER("ListView hover", getHover, isHover, "false");
        CNAUI_GETTER("ListView id", getId, isId, "null");
        CNAUI_GETTER("ListView insets", getInsets, isInsets, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("ListView layoutX", getLayoutX, isLayoutX, "0.0");
        CNAUI_GETTER("ListView layoutY", getLayoutY, isLayoutY, "0.0");
        CNAUI_GETTER("ListView managed", getManaged, isManaged, "true");
        CNAUI_GETTER("ListView maxHeight", getMaxHeight, isMaxHeight, "-1.0");
        CNAUI_GETTER("ListView maxWidth", getMaxWidth, isMaxWidth, "-1.0");
        CNAUI_GETTER("ListView minHeight", getMinHeight, isMinHeight, "-1.0");
        CNAUI_GETTER("ListView minWidth", getMinWidth, isMinWidth, "-1.0");
        CNAUI_GETTER("ListView mouseTransparent", getMouseTransparent, isMouseTransparent, "false");
        CNAUI_GETTER("ListView needsLayout", getNeedsLayout, isNeedsLayout, "true");
        CNAUI_GETTER("ListView nodeOrientation", getNodeOrientation, isNodeOrientation, "INHERIT");
        CNAUI_GETTER("ListView opacity", getOpacity, isOpacity, "1.0");
        CNAUI_GETTER("ListView opaqueInsets", getOpaqueInsets, isOpaqueInsets, "null");
        CNAUI_GETTER("ListView orientation", getOrientation, isOrientation, "VERTICAL");
        CNAUI_GETTER("ListView padding", getPadding, isPadding, "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
        CNAUI_GETTER("ListView pickOnBounds", getPickOnBounds, isPickOnBounds, "true");
        CNAUI_GETTER("ListView prefHeight", getPrefHeight, isPrefHeight, "-1.0");
        CNAUI_GETTER("ListView prefWidth", getPrefWidth, isPrefWidth, "-1.0");
        CNAUI_GETTER("ListView pressed", getPressed, isPressed, "false");
        CNAUI_GETTER("ListView resizable", getResizable, isResizable, "true");
        CNAUI_GETTER("ListView rotate", getRotate, isRotate, "0.0");
        CNAUI_GETTER("ListView rotationAxis", getRotationAxis, isRotationAxis, "Point3D [x = 0.0, y = 0.0, z = 1.0]");
        CNAUI_GETTER("ListView scaleShape", getScaleShape, isScaleShape, "true");
        CNAUI_GETTER("ListView scaleX", getScaleX, isScaleX, "1.0");
        CNAUI_GETTER("ListView scaleY", getScaleY, isScaleY, "1.0");
        CNAUI_GETTER("ListView scaleZ", getScaleZ, isScaleZ, "1.0");
        CNAUI_GETTER("ListView snapToPixel", getSnapToPixel, isSnapToPixel, "true");
        CNAUI_GETTER("ListView style", getStyle, isStyle, "\"\"");
        CNAUI_GETTER("ListView translateX", getTranslateX, isTranslateX, "0.0");
        CNAUI_GETTER("ListView translateY", getTranslateY, isTranslateY, "0.0");
        CNAUI_GETTER("ListView translateZ", getTranslateZ, isTranslateZ, "0.0");
        CNAUI_GETTER("ListView typeSelector", getTypeSelector, isTypeSelector, "\"ListView\"");
        CNAUI_GETTER("ListView userAgentStylesheet", getUserAgentStylesheet, isUserAgentStylesheet, "null");
        CNAUI_GETTER("ListView viewOrder", getViewOrder, isViewOrder, "0.0");
        CNAUI_GETTER("ListView visible", getVisible, isVisible, "true");
        CNAUI_GETTER("ListView width", getWidth, isWidth, "0.0");
    }
    if (auto o = make<cnaui::scene::control::Menu>())
    {
        CNAUI_GETTER("Menu mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "true");
        CNAUI_GETTER("Menu showing", getShowing, isShowing, "false");
        CNAUI_GETTER("Menu style", getStyle, isStyle, "null");
        CNAUI_GETTER("Menu text", getText, isText, "\"\"");
    }
    if (auto o = make<cnaui::scene::control::MenuBar>())
    {
        CNAUI_GETTER("MenuBar accessibleRole", getAccessibleRole, isAccessibleRole, "MENU_BAR");
        CNAUI_GETTER("MenuBar typeSelector", getTypeSelector, isTypeSelector, "\"MenuBar\"");
        CNAUI_GETTER("MenuBar useSystemMenuBar", getUseSystemMenuBar, isUseSystemMenuBar, "false");
    }
    if (auto o = make<cnaui::scene::control::MenuButton>())
    {
        CNAUI_GETTER("MenuButton accessibleRole", getAccessibleRole, isAccessibleRole, "MENU_BUTTON");
        CNAUI_GETTER("MenuButton armed", getArmed, isArmed, "false");
        CNAUI_GETTER("MenuButton focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("MenuButton mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "true");
        CNAUI_GETTER("MenuButton popupSide", getPopupSide, isPopupSide, "BOTTOM");
        CNAUI_GETTER("MenuButton showing", getShowing, isShowing, "false");
        CNAUI_GETTER("MenuButton text", getText, isText, "\"\"");
        CNAUI_GETTER("MenuButton typeSelector", getTypeSelector, isTypeSelector, "\"MenuButton\"");
    }
    if (auto o = make<cnaui::scene::control::MenuItem>())
    {
        CNAUI_GETTER("MenuItem mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "true");
        CNAUI_GETTER("MenuItem style", getStyle, isStyle, "null");
    }
    if (auto o = make<cnaui::scene::control::cell::CheckBoxListCell<std::string>>())
    {
        CNAUI_GETTER("CheckBoxListCell accessibleRole", getAccessibleRole, isAccessibleRole, "LIST_ITEM");
        CNAUI_GETTER("CheckBoxListCell typeSelector", getTypeSelector, isTypeSelector, "\"CheckBoxListCell\"");
    }
    if (auto o = make<cnaui::scene::control::cell::CheckBoxTableCell<std::string, std::string>>())
    {
        CNAUI_GETTER("CheckBoxTableCell accessibleRole", getAccessibleRole, isAccessibleRole, "TABLE_CELL");
        CNAUI_GETTER("CheckBoxTableCell typeSelector", getTypeSelector, isTypeSelector, "\"CheckBoxTableCell\"");
    }
    if (auto o = make<cnaui::scene::control::cell::CheckBoxTreeCell<std::string>>())
    {
        CNAUI_GETTER("CheckBoxTreeCell accessibleRole", getAccessibleRole, isAccessibleRole, "CHECK_BOX_TREE_ITEM");
        CNAUI_GETTER("CheckBoxTreeCell typeSelector", getTypeSelector, isTypeSelector, "\"CheckBoxTreeCell\"");
    }
    if (auto o = make<cnaui::scene::control::cell::CheckBoxTreeTableCell<std::string, std::string>>())
    {
        CNAUI_GETTER("CheckBoxTreeTableCell accessibleRole", getAccessibleRole, isAccessibleRole, "TREE_TABLE_CELL");
        CNAUI_GETTER("CheckBoxTreeTableCell typeSelector", getTypeSelector, isTypeSelector, "\"CheckBoxTreeTableCell\"");
    }
    if (auto o = make<cnaui::scene::control::cell::ChoiceBoxListCell<std::string>>())
    {
        CNAUI_GETTER("ChoiceBoxListCell accessibleRole", getAccessibleRole, isAccessibleRole, "LIST_ITEM");
        CNAUI_GETTER("ChoiceBoxListCell typeSelector", getTypeSelector, isTypeSelector, "\"ChoiceBoxListCell\"");
    }
    if (auto o = make<cnaui::scene::control::cell::ChoiceBoxTableCell<std::string, std::string>>())
    {
        CNAUI_GETTER("ChoiceBoxTableCell accessibleRole", getAccessibleRole, isAccessibleRole, "TABLE_CELL");
        CNAUI_GETTER("ChoiceBoxTableCell typeSelector", getTypeSelector, isTypeSelector, "\"ChoiceBoxTableCell\"");
    }
    if (auto o = make<cnaui::scene::control::cell::ChoiceBoxTreeCell<std::string>>())
    {
        CNAUI_GETTER("ChoiceBoxTreeCell accessibleRole", getAccessibleRole, isAccessibleRole, "TREE_ITEM");
        CNAUI_GETTER("ChoiceBoxTreeCell typeSelector", getTypeSelector, isTypeSelector, "\"ChoiceBoxTreeCell\"");
    }
    if (auto o = make<cnaui::scene::control::cell::ChoiceBoxTreeTableCell<std::string, std::string>>())
    {
        CNAUI_GETTER("ChoiceBoxTreeTableCell accessibleRole", getAccessibleRole, isAccessibleRole, "TREE_TABLE_CELL");
        CNAUI_GETTER("ChoiceBoxTreeTableCell typeSelector", getTypeSelector, isTypeSelector, "\"ChoiceBoxTreeTableCell\"");
    }
    if (auto o = make<cnaui::scene::control::cell::ComboBoxListCell<std::string>>())
    {
        CNAUI_GETTER("ComboBoxListCell accessibleRole", getAccessibleRole, isAccessibleRole, "LIST_ITEM");
        CNAUI_GETTER("ComboBoxListCell comboBoxEditable", getComboBoxEditable, isComboBoxEditable, "false");
        CNAUI_GETTER("ComboBoxListCell typeSelector", getTypeSelector, isTypeSelector, "\"ComboBoxListCell\"");
    }
    if (auto o = make<cnaui::scene::control::cell::ComboBoxTableCell<std::string, std::string>>())
    {
        CNAUI_GETTER("ComboBoxTableCell accessibleRole", getAccessibleRole, isAccessibleRole, "TABLE_CELL");
        CNAUI_GETTER("ComboBoxTableCell comboBoxEditable", getComboBoxEditable, isComboBoxEditable, "false");
        CNAUI_GETTER("ComboBoxTableCell typeSelector", getTypeSelector, isTypeSelector, "\"ComboBoxTableCell\"");
    }
    if (auto o = make<cnaui::scene::control::cell::ComboBoxTreeCell<std::string>>())
    {
        CNAUI_GETTER("ComboBoxTreeCell accessibleRole", getAccessibleRole, isAccessibleRole, "TREE_ITEM");
        CNAUI_GETTER("ComboBoxTreeCell comboBoxEditable", getComboBoxEditable, isComboBoxEditable, "false");
        CNAUI_GETTER("ComboBoxTreeCell typeSelector", getTypeSelector, isTypeSelector, "\"ComboBoxTreeCell\"");
    }
    if (auto o = make<cnaui::scene::control::cell::ComboBoxTreeTableCell<std::string, std::string>>())
    {
        CNAUI_GETTER("ComboBoxTreeTableCell accessibleRole", getAccessibleRole, isAccessibleRole, "TREE_TABLE_CELL");
        CNAUI_GETTER("ComboBoxTreeTableCell comboBoxEditable", getComboBoxEditable, isComboBoxEditable, "false");
        CNAUI_GETTER("ComboBoxTreeTableCell typeSelector", getTypeSelector, isTypeSelector, "\"ComboBoxTreeTableCell\"");
    }
    finish();
}
