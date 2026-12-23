// SPDX-License-Identifier: MIT
// Written by tools/gen_defaults_test.py from tests/data/javafx-defaults.txt: what the getters of new objects tell,
// next to JavaFX 21. Do not edit; the differences that are meant are in GettersSupport.hpp.
#include "GettersSupport.hpp"

#include "CNAUI/scene/control/Pagination.hpp"
#include "CNAUI/scene/control/PasswordField.hpp"
#include "CNAUI/scene/control/PopupControl.hpp"
#include "CNAUI/scene/control/ProgressBar.hpp"
#include "CNAUI/scene/control/ProgressIndicator.hpp"
#include "CNAUI/scene/control/RadioButton.hpp"
#include "CNAUI/scene/control/RadioMenuItem.hpp"
#include "CNAUI/scene/control/ScrollBar.hpp"
#include "CNAUI/scene/control/ScrollPane.hpp"
#include "CNAUI/scene/control/Separator.hpp"
#include "CNAUI/scene/control/SeparatorMenuItem.hpp"
#include "CNAUI/scene/control/Slider.hpp"
#include "CNAUI/scene/control/Spinner.hpp"
#include "CNAUI/scene/control/SplitMenuButton.hpp"
#include "CNAUI/scene/control/SplitPane.hpp"
#include "CNAUI/scene/control/Tab.hpp"
#include "CNAUI/scene/control/TabPane.hpp"
#include "CNAUI/scene/control/TableCell.hpp"
#include "CNAUI/scene/control/TableColumn.hpp"
#include "CNAUI/scene/control/TableRow.hpp"
#include "CNAUI/scene/control/TableView.hpp"
#include "CNAUI/scene/control/TextArea.hpp"
#include "CNAUI/scene/control/TextField.hpp"
#include "CNAUI/scene/control/TextInputDialog.hpp"
#include "CNAUI/scene/control/TitledPane.hpp"
#include "CNAUI/scene/control/ToggleButton.hpp"
#include "CNAUI/scene/control/ToolBar.hpp"
#include "CNAUI/scene/control/Tooltip.hpp"
#include "CNAUI/scene/control/TreeCell.hpp"
#include "CNAUI/scene/control/TreeItem.hpp"
#include "CNAUI/scene/control/TreeTableCell.hpp"
#include "CNAUI/scene/control/TreeTableColumn.hpp"
#include "CNAUI/scene/control/TreeTableRow.hpp"
#include "CNAUI/scene/control/TreeTableView.hpp"
#include "CNAUI/scene/control/TreeView.hpp"
#include "CNAUI/scene/control/cell/ProgressBarTableCell.hpp"
#include "CNAUI/scene/control/cell/ProgressBarTreeTableCell.hpp"
#include "CNAUI/scene/control/cell/TextFieldListCell.hpp"
#include "CNAUI/scene/control/cell/TextFieldTableCell.hpp"
#include "CNAUI/scene/control/cell/TextFieldTreeCell.hpp"
#include "CNAUI/scene/control/cell/TextFieldTreeTableCell.hpp"

TEST_F(GettersLikeJavaFX, ControlsNToZ)
{
    if (auto o = make<cnaui::scene::control::Pagination>())
    {
        CNAUI_GETTER("Pagination accessibleRole", getAccessibleRole, isAccessibleRole, "PAGINATION");
        CNAUI_GETTER("Pagination currentPageIndex", getCurrentPageIndex, isCurrentPageIndex, "0");
        CNAUI_GETTER("Pagination focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("Pagination maxPageIndicatorCount", getMaxPageIndicatorCount, isMaxPageIndicatorCount, "10");
        CNAUI_GETTER("Pagination pageCount", getPageCount, isPageCount, "2147483647");
        CNAUI_GETTER("Pagination typeSelector", getTypeSelector, isTypeSelector, "\"Pagination\"");
    }
    if (auto o = make<cnaui::scene::control::PasswordField>())
    {
        CNAUI_GETTER("PasswordField accessibleRole", getAccessibleRole, isAccessibleRole, "PASSWORD_FIELD");
        CNAUI_GETTER("PasswordField anchor", getAnchor, isAnchor, "0");
        CNAUI_GETTER("PasswordField caretPosition", getCaretPosition, isCaretPosition, "0");
        CNAUI_GETTER("PasswordField focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("PasswordField length", getLength, isLength, "0");
        CNAUI_GETTER("PasswordField prefColumnCount", getPrefColumnCount, isPrefColumnCount, "12");
        CNAUI_GETTER("PasswordField promptText", getPromptText, isPromptText, "\"\"");
        CNAUI_GETTER("PasswordField redoable", getRedoable, isRedoable, "false");
        CNAUI_GETTER("PasswordField selectedText", getSelectedText, isSelectedText, "\"\"");
        CNAUI_GETTER("PasswordField text", getText, isText, "\"\"");
        CNAUI_GETTER("PasswordField typeSelector", getTypeSelector, isTypeSelector, "\"PasswordField\"");
        CNAUI_GETTER("PasswordField undoable", getUndoable, isUndoable, "false");
    }
    if (auto o = make<cnaui::scene::control::PopupControl>())
    {
        CNAUI_GETTER("PopupControl anchorLocation", getAnchorLocation, isAnchorLocation, "CONTENT_TOP_LEFT");
        CNAUI_GETTER("PopupControl anchorX", getAnchorX, isAnchorX, "NaN");
        CNAUI_GETTER("PopupControl anchorY", getAnchorY, isAnchorY, "NaN");
        CNAUI_GETTER("PopupControl autoFix", getAutoFix, isAutoFix, "true");
        CNAUI_GETTER("PopupControl autoHide", getAutoHide, isAutoHide, "false");
        CNAUI_GETTER("PopupControl consumeAutoHidingEvents", getConsumeAutoHidingEvents, isConsumeAutoHidingEvents, "true");
        CNAUI_GETTER("PopupControl forceIntegerRenderScale", getForceIntegerRenderScale, isForceIntegerRenderScale, "false");
        CNAUI_GETTER("PopupControl hideOnEscape", getHideOnEscape, isHideOnEscape, "true");
        CNAUI_GETTER("PopupControl outputScaleX", getOutputScaleX, isOutputScaleX, "1.0");
        CNAUI_GETTER("PopupControl outputScaleY", getOutputScaleY, isOutputScaleY, "1.0");
        CNAUI_GETTER("PopupControl renderScaleX", getRenderScaleX, isRenderScaleX, "1.0");
        CNAUI_GETTER("PopupControl renderScaleY", getRenderScaleY, isRenderScaleY, "1.0");
        CNAUI_GETTER("PopupControl showing", getShowing, isShowing, "false");
        CNAUI_GETTER("PopupControl typeSelector", getTypeSelector, isTypeSelector, "\"PopupControl\"");
        CNAUI_GETTER("PopupControl x", getX, isX, "NaN");
        CNAUI_GETTER("PopupControl y", getY, isY, "NaN");
    }
    if (auto o = make<cnaui::scene::control::ProgressBar>())
    {
        CNAUI_GETTER("ProgressBar accessibleRole", getAccessibleRole, isAccessibleRole, "PROGRESS_INDICATOR");
        CNAUI_GETTER("ProgressBar indeterminate", getIndeterminate, isIndeterminate, "true");
        CNAUI_GETTER("ProgressBar progress", getProgress, isProgress, "-1.0");
        CNAUI_GETTER("ProgressBar typeSelector", getTypeSelector, isTypeSelector, "\"ProgressBar\"");
    }
    if (auto o = make<cnaui::scene::control::ProgressIndicator>())
    {
        CNAUI_GETTER("ProgressIndicator accessibleRole", getAccessibleRole, isAccessibleRole, "PROGRESS_INDICATOR");
        CNAUI_GETTER("ProgressIndicator indeterminate", getIndeterminate, isIndeterminate, "true");
        CNAUI_GETTER("ProgressIndicator progress", getProgress, isProgress, "-1.0");
        CNAUI_GETTER("ProgressIndicator typeSelector", getTypeSelector, isTypeSelector, "\"ProgressIndicator\"");
    }
    if (auto o = make<cnaui::scene::control::RadioButton>())
    {
        CNAUI_GETTER("RadioButton accessibleRole", getAccessibleRole, isAccessibleRole, "RADIO_BUTTON");
        CNAUI_GETTER("RadioButton armed", getArmed, isArmed, "false");
        CNAUI_GETTER("RadioButton focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("RadioButton mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "true");
        CNAUI_GETTER("RadioButton text", getText, isText, "\"\"");
        CNAUI_GETTER("RadioButton typeSelector", getTypeSelector, isTypeSelector, "\"RadioButton\"");
    }
    if (auto o = make<cnaui::scene::control::RadioMenuItem>())
    {
        CNAUI_GETTER("RadioMenuItem mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "true");
        CNAUI_GETTER("RadioMenuItem style", getStyle, isStyle, "null");
    }
    if (auto o = make<cnaui::scene::control::ScrollBar>())
    {
        CNAUI_GETTER("ScrollBar accessibleRole", getAccessibleRole, isAccessibleRole, "SCROLL_BAR");
        CNAUI_GETTER("ScrollBar blockIncrement", getBlockIncrement, isBlockIncrement, "10.0");
        CNAUI_GETTER("ScrollBar height", getHeight, isHeight, "100.0");
        CNAUI_GETTER("ScrollBar max", getMax, isMax, "100.0");
        CNAUI_GETTER("ScrollBar min", getMin, isMin, "0.0");
        CNAUI_GETTER("ScrollBar orientation", getOrientation, isOrientation, "HORIZONTAL");
        CNAUI_GETTER("ScrollBar typeSelector", getTypeSelector, isTypeSelector, "\"ScrollBar\"");
        CNAUI_GETTER("ScrollBar unitIncrement", getUnitIncrement, isUnitIncrement, "1.0");
        CNAUI_GETTER("ScrollBar value", getValue, isValue, "0.0");
        CNAUI_GETTER("ScrollBar visibleAmount", getVisibleAmount, isVisibleAmount, "15.0");
        CNAUI_GETTER("ScrollBar width", getWidth, isWidth, "20.0");
    }
    if (auto o = make<cnaui::scene::control::ScrollPane>())
    {
        CNAUI_GETTER("ScrollPane accessibleRole", getAccessibleRole, isAccessibleRole, "SCROLL_PANE");
        CNAUI_GETTER("ScrollPane fitToHeight", getFitToHeight, isFitToHeight, "false");
        CNAUI_GETTER("ScrollPane fitToWidth", getFitToWidth, isFitToWidth, "false");
        CNAUI_GETTER("ScrollPane hbarPolicy", getHbarPolicy, isHbarPolicy, "AS_NEEDED");
        CNAUI_GETTER("ScrollPane hmax", getHmax, isHmax, "1.0");
        CNAUI_GETTER("ScrollPane hmin", getHmin, isHmin, "0.0");
        CNAUI_GETTER("ScrollPane hvalue", getHvalue, isHvalue, "0.0");
        CNAUI_GETTER("ScrollPane minViewportHeight", getMinViewportHeight, isMinViewportHeight, "0.0");
        CNAUI_GETTER("ScrollPane minViewportWidth", getMinViewportWidth, isMinViewportWidth, "0.0");
        CNAUI_GETTER("ScrollPane pannable", getPannable, isPannable, "false");
        CNAUI_GETTER("ScrollPane prefViewportHeight", getPrefViewportHeight, isPrefViewportHeight, "0.0");
        CNAUI_GETTER("ScrollPane prefViewportWidth", getPrefViewportWidth, isPrefViewportWidth, "0.0");
        CNAUI_GETTER("ScrollPane typeSelector", getTypeSelector, isTypeSelector, "\"ScrollPane\"");
        CNAUI_GETTER("ScrollPane vbarPolicy", getVbarPolicy, isVbarPolicy, "AS_NEEDED");
        CNAUI_GETTER("ScrollPane vmax", getVmax, isVmax, "1.0");
        CNAUI_GETTER("ScrollPane vmin", getVmin, isVmin, "0.0");
        CNAUI_GETTER("ScrollPane vvalue", getVvalue, isVvalue, "0.0");
    }
    if (auto o = make<cnaui::scene::control::Separator>())
    {
        CNAUI_GETTER("Separator accessibleRole", getAccessibleRole, isAccessibleRole, "PARENT");
        CNAUI_GETTER("Separator halignment", getHalignment, isHalignment, "CENTER");
        CNAUI_GETTER("Separator orientation", getOrientation, isOrientation, "HORIZONTAL");
        CNAUI_GETTER("Separator typeSelector", getTypeSelector, isTypeSelector, "\"Separator\"");
        CNAUI_GETTER("Separator valignment", getValignment, isValignment, "CENTER");
    }
    if (auto o = make<cnaui::scene::control::SeparatorMenuItem>())
    {
        CNAUI_GETTER("SeparatorMenuItem hideOnClick", getHideOnClick, isHideOnClick, "false");
        CNAUI_GETTER("SeparatorMenuItem mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "true");
        CNAUI_GETTER("SeparatorMenuItem style", getStyle, isStyle, "null");
    }
    if (auto o = make<cnaui::scene::control::Slider>())
    {
        CNAUI_GETTER("Slider accessibleRole", getAccessibleRole, isAccessibleRole, "SLIDER");
        CNAUI_GETTER("Slider blockIncrement", getBlockIncrement, isBlockIncrement, "10.0");
        CNAUI_GETTER("Slider focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("Slider majorTickUnit", getMajorTickUnit, isMajorTickUnit, "25.0");
        CNAUI_GETTER("Slider max", getMax, isMax, "100.0");
        CNAUI_GETTER("Slider min", getMin, isMin, "0.0");
        CNAUI_GETTER("Slider minorTickCount", getMinorTickCount, isMinorTickCount, "3");
        CNAUI_GETTER("Slider orientation", getOrientation, isOrientation, "HORIZONTAL");
        CNAUI_GETTER("Slider showTickLabels", getShowTickLabels, isShowTickLabels, "false");
        CNAUI_GETTER("Slider showTickMarks", getShowTickMarks, isShowTickMarks, "false");
        CNAUI_GETTER("Slider snapToTicks", getSnapToTicks, isSnapToTicks, "false");
        CNAUI_GETTER("Slider typeSelector", getTypeSelector, isTypeSelector, "\"Slider\"");
        CNAUI_GETTER("Slider value", getValue, isValue, "0.0");
        CNAUI_GETTER("Slider valueChanging", getValueChanging, isValueChanging, "false");
    }
    if (auto o = make<cnaui::scene::control::Spinner<int>>())
    {
        CNAUI_GETTER("Spinner accessibleRole", getAccessibleRole, isAccessibleRole, "SPINNER");
        CNAUI_GETTER("Spinner editable", getEditable, isEditable, "false");
        CNAUI_GETTER("Spinner focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("Spinner initialDelay", getInitialDelay, isInitialDelay, "300.0 ms");
        CNAUI_GETTER("Spinner promptText", getPromptText, isPromptText, "\"\"");
        CNAUI_GETTER("Spinner repeatDelay", getRepeatDelay, isRepeatDelay, "60.0 ms");
        CNAUI_GETTER("Spinner typeSelector", getTypeSelector, isTypeSelector, "\"Spinner\"");
    }
    if (auto o = make<cnaui::scene::control::SplitMenuButton>())
    {
        CNAUI_GETTER("SplitMenuButton accessibleRole", getAccessibleRole, isAccessibleRole, "SPLIT_MENU_BUTTON");
        CNAUI_GETTER("SplitMenuButton armed", getArmed, isArmed, "false");
        CNAUI_GETTER("SplitMenuButton focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("SplitMenuButton mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "true");
        CNAUI_GETTER("SplitMenuButton popupSide", getPopupSide, isPopupSide, "BOTTOM");
        CNAUI_GETTER("SplitMenuButton showing", getShowing, isShowing, "false");
        CNAUI_GETTER("SplitMenuButton text", getText, isText, "\"\"");
        CNAUI_GETTER("SplitMenuButton typeSelector", getTypeSelector, isTypeSelector, "\"SplitMenuButton\"");
    }
    if (auto o = make<cnaui::scene::control::SplitPane>())
    {
        CNAUI_GETTER("SplitPane accessibleRole", getAccessibleRole, isAccessibleRole, "PARENT");
        CNAUI_GETTER("SplitPane orientation", getOrientation, isOrientation, "HORIZONTAL");
        CNAUI_GETTER("SplitPane typeSelector", getTypeSelector, isTypeSelector, "\"SplitPane\"");
    }
    if (auto o = make<cnaui::scene::control::Tab>())
    {
        CNAUI_GETTER("Tab closable", getClosable, isClosable, "true");
        CNAUI_GETTER("Tab style", getStyle, isStyle, "null");
        CNAUI_GETTER("Tab typeSelector", getTypeSelector, isTypeSelector, "\"Tab\"");
    }
    if (auto o = make<cnaui::scene::control::TabPane>())
    {
        CNAUI_GETTER("TabPane accessibleRole", getAccessibleRole, isAccessibleRole, "TAB_PANE");
        CNAUI_GETTER("TabPane focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("TabPane rotateGraphic", getRotateGraphic, isRotateGraphic, "false");
        CNAUI_GETTER("TabPane side", getSide, isSide, "TOP");
        CNAUI_GETTER("TabPane tabClosingPolicy", getTabClosingPolicy, isTabClosingPolicy, "SELECTED_TAB");
        CNAUI_GETTER("TabPane tabDragPolicy", getTabDragPolicy, isTabDragPolicy, "FIXED");
        CNAUI_GETTER("TabPane tabMaxHeight", getTabMaxHeight, isTabMaxHeight, "1.7976931348623157E308");
        CNAUI_GETTER("TabPane tabMaxWidth", getTabMaxWidth, isTabMaxWidth, "1.7976931348623157E308");
        CNAUI_GETTER("TabPane tabMinHeight", getTabMinHeight, isTabMinHeight, "0.0");
        CNAUI_GETTER("TabPane tabMinWidth", getTabMinWidth, isTabMinWidth, "0.0");
        CNAUI_GETTER("TabPane typeSelector", getTypeSelector, isTypeSelector, "\"TabPane\"");
    }
    if (auto o = make<cnaui::scene::control::TableCell<std::string, std::string>>())
    {
        CNAUI_GETTER("TableCell accessibleRole", getAccessibleRole, isAccessibleRole, "TABLE_CELL");
        CNAUI_GETTER("TableCell typeSelector", getTypeSelector, isTypeSelector, "\"TableCell\"");
    }
    if (auto o = make<cnaui::scene::control::TableColumn<std::string, std::string>>())
    {
        CNAUI_GETTER("TableColumn maxWidth", getMaxWidth, isMaxWidth, "5000.0");
        CNAUI_GETTER("TableColumn minWidth", getMinWidth, isMinWidth, "10.0");
        CNAUI_GETTER("TableColumn prefWidth", getPrefWidth, isPrefWidth, "80.0");
        CNAUI_GETTER("TableColumn reorderable", getReorderable, isReorderable, "true");
        CNAUI_GETTER("TableColumn sortType", getSortType, isSortType, "ASCENDING");
        CNAUI_GETTER("TableColumn sortable", getSortable, isSortable, "true");
        CNAUI_GETTER("TableColumn text", getText, isText, "\"\"");
        CNAUI_GETTER("TableColumn typeSelector", getTypeSelector, isTypeSelector, "\"TableColumn\"");
        CNAUI_GETTER("TableColumn width", getWidth, isWidth, "80.0");
    }
    if (auto o = make<cnaui::scene::control::TableRow<std::string>>())
    {
        CNAUI_GETTER("TableRow accessibleRole", getAccessibleRole, isAccessibleRole, "TABLE_ROW");
        CNAUI_GETTER("TableRow typeSelector", getTypeSelector, isTypeSelector, "\"TableRow\"");
    }
    if (auto o = make<cnaui::scene::control::TableView<std::string>>())
    {
        CNAUI_GETTER("TableView accessibleRole", getAccessibleRole, isAccessibleRole, "TABLE_VIEW");
        CNAUI_GETTER("TableView editable", getEditable, isEditable, "false");
        CNAUI_GETTER("TableView fixedCellSize", getFixedCellSize, isFixedCellSize, "-1.0");
        CNAUI_GETTER("TableView focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("TableView tableMenuButtonVisible", getTableMenuButtonVisible, isTableMenuButtonVisible, "false");
        CNAUI_GETTER("TableView typeSelector", getTypeSelector, isTypeSelector, "\"TableView\"");
    }
    if (auto o = make<cnaui::scene::control::TextArea>())
    {
        CNAUI_GETTER("TextArea accessibleRole", getAccessibleRole, isAccessibleRole, "TEXT_AREA");
        CNAUI_GETTER("TextArea anchor", getAnchor, isAnchor, "0");
        CNAUI_GETTER("TextArea caretPosition", getCaretPosition, isCaretPosition, "0");
        CNAUI_GETTER("TextArea focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("TextArea length", getLength, isLength, "0");
        CNAUI_GETTER("TextArea prefColumnCount", getPrefColumnCount, isPrefColumnCount, "40");
        CNAUI_GETTER("TextArea prefRowCount", getPrefRowCount, isPrefRowCount, "10");
        CNAUI_GETTER("TextArea promptText", getPromptText, isPromptText, "\"\"");
        CNAUI_GETTER("TextArea redoable", getRedoable, isRedoable, "false");
        CNAUI_GETTER("TextArea scrollLeft", getScrollLeft, isScrollLeft, "0.0");
        CNAUI_GETTER("TextArea scrollTop", getScrollTop, isScrollTop, "0.0");
        CNAUI_GETTER("TextArea selectedText", getSelectedText, isSelectedText, "\"\"");
        CNAUI_GETTER("TextArea text", getText, isText, "\"\"");
        CNAUI_GETTER("TextArea typeSelector", getTypeSelector, isTypeSelector, "\"TextArea\"");
        CNAUI_GETTER("TextArea undoable", getUndoable, isUndoable, "false");
    }
    if (auto o = make<cnaui::scene::control::TextField>())
    {
        CNAUI_GETTER("TextField accessibleRole", getAccessibleRole, isAccessibleRole, "TEXT_FIELD");
        CNAUI_GETTER("TextField anchor", getAnchor, isAnchor, "0");
        CNAUI_GETTER("TextField caretPosition", getCaretPosition, isCaretPosition, "0");
        CNAUI_GETTER("TextField focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("TextField length", getLength, isLength, "0");
        CNAUI_GETTER("TextField prefColumnCount", getPrefColumnCount, isPrefColumnCount, "12");
        CNAUI_GETTER("TextField promptText", getPromptText, isPromptText, "\"\"");
        CNAUI_GETTER("TextField redoable", getRedoable, isRedoable, "false");
        CNAUI_GETTER("TextField selectedText", getSelectedText, isSelectedText, "\"\"");
        CNAUI_GETTER("TextField text", getText, isText, "\"\"");
        CNAUI_GETTER("TextField typeSelector", getTypeSelector, isTypeSelector, "\"TextField\"");
        CNAUI_GETTER("TextField undoable", getUndoable, isUndoable, "false");
    }
    if (auto o = make<cnaui::scene::control::TextInputDialog>())
    {
        CNAUI_GETTER("TextInputDialog contentText", getContentText, isContentText, "null");
        CNAUI_GETTER("TextInputDialog defaultValue", getDefaultValue, isDefaultValue, "\"\"");
        CNAUI_GETTER("TextInputDialog headerText", getHeaderText, isHeaderText, "\"Confirmation\"");
        CNAUI_GETTER("TextInputDialog height", getHeight, isHeight, "NaN");
        CNAUI_GETTER("TextInputDialog modality", getModality, isModality, "APPLICATION_MODAL");
        CNAUI_GETTER("TextInputDialog resizable", getResizable, isResizable, "false");
        CNAUI_GETTER("TextInputDialog showing", getShowing, isShowing, "false");
        CNAUI_GETTER("TextInputDialog title", getTitle, isTitle, "\"Confirmation\"");
        CNAUI_GETTER("TextInputDialog width", getWidth, isWidth, "NaN");
        CNAUI_GETTER("TextInputDialog x", getX, isX, "NaN");
        CNAUI_GETTER("TextInputDialog y", getY, isY, "NaN");
    }
    if (auto o = make<cnaui::scene::control::TitledPane>())
    {
        CNAUI_GETTER("TitledPane accessibleRole", getAccessibleRole, isAccessibleRole, "TITLED_PANE");
        CNAUI_GETTER("TitledPane animated", getAnimated, isAnimated, "true");
        CNAUI_GETTER("TitledPane collapsible", getCollapsible, isCollapsible, "true");
        CNAUI_GETTER("TitledPane expanded", getExpanded, isExpanded, "true");
        CNAUI_GETTER("TitledPane focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("TitledPane text", getText, isText, "\"\"");
        CNAUI_GETTER("TitledPane typeSelector", getTypeSelector, isTypeSelector, "\"TitledPane\"");
    }
    if (auto o = make<cnaui::scene::control::ToggleButton>())
    {
        CNAUI_GETTER("ToggleButton accessibleRole", getAccessibleRole, isAccessibleRole, "TOGGLE_BUTTON");
        CNAUI_GETTER("ToggleButton alignment", getAlignment, isAlignment, "CENTER");
        CNAUI_GETTER("ToggleButton armed", getArmed, isArmed, "false");
        CNAUI_GETTER("ToggleButton focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("ToggleButton mnemonicParsing", getMnemonicParsing, isMnemonicParsing, "true");
        CNAUI_GETTER("ToggleButton text", getText, isText, "\"\"");
        CNAUI_GETTER("ToggleButton typeSelector", getTypeSelector, isTypeSelector, "\"ToggleButton\"");
    }
    if (auto o = make<cnaui::scene::control::ToolBar>())
    {
        CNAUI_GETTER("ToolBar accessibleRole", getAccessibleRole, isAccessibleRole, "TOOL_BAR");
        CNAUI_GETTER("ToolBar orientation", getOrientation, isOrientation, "HORIZONTAL");
        CNAUI_GETTER("ToolBar typeSelector", getTypeSelector, isTypeSelector, "\"ToolBar\"");
    }
    if (auto o = make<cnaui::scene::control::Tooltip>())
    {
        CNAUI_GETTER("Tooltip activated", getActivated, isActivated, "false");
        CNAUI_GETTER("Tooltip anchorLocation", getAnchorLocation, isAnchorLocation, "CONTENT_TOP_LEFT");
        CNAUI_GETTER("Tooltip anchorX", getAnchorX, isAnchorX, "NaN");
        CNAUI_GETTER("Tooltip anchorY", getAnchorY, isAnchorY, "NaN");
        CNAUI_GETTER("Tooltip autoFix", getAutoFix, isAutoFix, "true");
        CNAUI_GETTER("Tooltip autoHide", getAutoHide, isAutoHide, "false");
        CNAUI_GETTER("Tooltip consumeAutoHidingEvents", getConsumeAutoHidingEvents, isConsumeAutoHidingEvents, "true");
        CNAUI_GETTER("Tooltip forceIntegerRenderScale", getForceIntegerRenderScale, isForceIntegerRenderScale, "false");
        CNAUI_GETTER("Tooltip hideDelay", getHideDelay, isHideDelay, "200.0 ms");
        CNAUI_GETTER("Tooltip hideOnEscape", getHideOnEscape, isHideOnEscape, "true");
        CNAUI_GETTER("Tooltip outputScaleX", getOutputScaleX, isOutputScaleX, "1.0");
        CNAUI_GETTER("Tooltip outputScaleY", getOutputScaleY, isOutputScaleY, "1.0");
        CNAUI_GETTER("Tooltip renderScaleX", getRenderScaleX, isRenderScaleX, "1.0");
        CNAUI_GETTER("Tooltip renderScaleY", getRenderScaleY, isRenderScaleY, "1.0");
        CNAUI_GETTER("Tooltip showDelay", getShowDelay, isShowDelay, "1000.0 ms");
        CNAUI_GETTER("Tooltip showDuration", getShowDuration, isShowDuration, "5000.0 ms");
        CNAUI_GETTER("Tooltip showing", getShowing, isShowing, "false");
        CNAUI_GETTER("Tooltip text", getText, isText, "\"\"");
        CNAUI_GETTER("Tooltip typeSelector", getTypeSelector, isTypeSelector, "\"PopupControl\"");
        CNAUI_GETTER("Tooltip x", getX, isX, "NaN");
        CNAUI_GETTER("Tooltip y", getY, isY, "NaN");
    }
    if (auto o = make<cnaui::scene::control::TreeCell<std::string>>())
    {
        CNAUI_GETTER("TreeCell accessibleRole", getAccessibleRole, isAccessibleRole, "TREE_ITEM");
        CNAUI_GETTER("TreeCell typeSelector", getTypeSelector, isTypeSelector, "\"TreeCell\"");
    }
    if (auto o = make<cnaui::scene::control::TreeItem<std::string>>())
    {
        CNAUI_GETTER("TreeItem expanded", getExpanded, isExpanded, "false");
        CNAUI_GETTER("TreeItem leaf", getLeaf, isLeaf, "true");
    }
    if (auto o = make<cnaui::scene::control::TreeTableCell<std::string, std::string>>())
    {
        CNAUI_GETTER("TreeTableCell accessibleRole", getAccessibleRole, isAccessibleRole, "TREE_TABLE_CELL");
        CNAUI_GETTER("TreeTableCell typeSelector", getTypeSelector, isTypeSelector, "\"TreeTableCell\"");
    }
    if (auto o = make<cnaui::scene::control::TreeTableColumn<std::string, std::string>>())
    {
        CNAUI_GETTER("TreeTableColumn maxWidth", getMaxWidth, isMaxWidth, "5000.0");
        CNAUI_GETTER("TreeTableColumn minWidth", getMinWidth, isMinWidth, "10.0");
        CNAUI_GETTER("TreeTableColumn prefWidth", getPrefWidth, isPrefWidth, "80.0");
        CNAUI_GETTER("TreeTableColumn reorderable", getReorderable, isReorderable, "true");
        CNAUI_GETTER("TreeTableColumn sortType", getSortType, isSortType, "ASCENDING");
        CNAUI_GETTER("TreeTableColumn sortable", getSortable, isSortable, "true");
        CNAUI_GETTER("TreeTableColumn text", getText, isText, "\"\"");
        CNAUI_GETTER("TreeTableColumn typeSelector", getTypeSelector, isTypeSelector, "\"TreeTableColumn\"");
        CNAUI_GETTER("TreeTableColumn width", getWidth, isWidth, "80.0");
    }
    if (auto o = make<cnaui::scene::control::TreeTableRow<std::string>>())
    {
        CNAUI_GETTER("TreeTableRow accessibleRole", getAccessibleRole, isAccessibleRole, "TREE_TABLE_ROW");
        CNAUI_GETTER("TreeTableRow typeSelector", getTypeSelector, isTypeSelector, "\"TreeTableRow\"");
    }
    if (auto o = make<cnaui::scene::control::TreeTableView<std::string>>())
    {
        CNAUI_GETTER("TreeTableView accessibleRole", getAccessibleRole, isAccessibleRole, "TREE_TABLE_VIEW");
        CNAUI_GETTER("TreeTableView editable", getEditable, isEditable, "false");
        CNAUI_GETTER("TreeTableView expandedItemCount", getExpandedItemCount, isExpandedItemCount, "0");
        CNAUI_GETTER("TreeTableView fixedCellSize", getFixedCellSize, isFixedCellSize, "-1.0");
        CNAUI_GETTER("TreeTableView focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("TreeTableView showRoot", getShowRoot, isShowRoot, "true");
        CNAUI_GETTER("TreeTableView sortMode", getSortMode, isSortMode, "ALL_DESCENDANTS");
        CNAUI_GETTER("TreeTableView tableMenuButtonVisible", getTableMenuButtonVisible, isTableMenuButtonVisible, "false");
        CNAUI_GETTER("TreeTableView typeSelector", getTypeSelector, isTypeSelector, "\"TreeTableView\"");
    }
    if (auto o = make<cnaui::scene::control::TreeView<std::string>>())
    {
        CNAUI_GETTER("TreeView accessibleRole", getAccessibleRole, isAccessibleRole, "TREE_VIEW");
        CNAUI_GETTER("TreeView editable", getEditable, isEditable, "false");
        CNAUI_GETTER("TreeView expandedItemCount", getExpandedItemCount, isExpandedItemCount, "0");
        CNAUI_GETTER("TreeView fixedCellSize", getFixedCellSize, isFixedCellSize, "-1.0");
        CNAUI_GETTER("TreeView focusTraversable", getFocusTraversable, isFocusTraversable, "true");
        CNAUI_GETTER("TreeView showRoot", getShowRoot, isShowRoot, "true");
        CNAUI_GETTER("TreeView typeSelector", getTypeSelector, isTypeSelector, "\"TreeView\"");
    }
    if (auto o = make<cnaui::scene::control::cell::ProgressBarTableCell<std::string>>())
    {
        CNAUI_GETTER("ProgressBarTableCell accessibleRole", getAccessibleRole, isAccessibleRole, "TABLE_CELL");
        CNAUI_GETTER("ProgressBarTableCell typeSelector", getTypeSelector, isTypeSelector, "\"ProgressBarTableCell\"");
    }
    if (auto o = make<cnaui::scene::control::cell::ProgressBarTreeTableCell<std::string>>())
    {
        CNAUI_GETTER("ProgressBarTreeTableCell accessibleRole", getAccessibleRole, isAccessibleRole, "TREE_TABLE_CELL");
        CNAUI_GETTER("ProgressBarTreeTableCell typeSelector", getTypeSelector, isTypeSelector, "\"ProgressBarTreeTableCell\"");
    }
    if (auto o = make<cnaui::scene::control::cell::TextFieldListCell<std::string>>())
    {
        CNAUI_GETTER("TextFieldListCell accessibleRole", getAccessibleRole, isAccessibleRole, "LIST_ITEM");
        CNAUI_GETTER("TextFieldListCell typeSelector", getTypeSelector, isTypeSelector, "\"TextFieldListCell\"");
    }
    if (auto o = make<cnaui::scene::control::cell::TextFieldTableCell<std::string, std::string>>())
    {
        CNAUI_GETTER("TextFieldTableCell accessibleRole", getAccessibleRole, isAccessibleRole, "TABLE_CELL");
        CNAUI_GETTER("TextFieldTableCell typeSelector", getTypeSelector, isTypeSelector, "\"TextFieldTableCell\"");
    }
    if (auto o = make<cnaui::scene::control::cell::TextFieldTreeCell<std::string>>())
    {
        CNAUI_GETTER("TextFieldTreeCell accessibleRole", getAccessibleRole, isAccessibleRole, "TREE_ITEM");
        CNAUI_GETTER("TextFieldTreeCell typeSelector", getTypeSelector, isTypeSelector, "\"TextFieldTreeCell\"");
    }
    if (auto o = make<cnaui::scene::control::cell::TextFieldTreeTableCell<std::string, std::string>>())
    {
        CNAUI_GETTER("TextFieldTreeTableCell accessibleRole", getAccessibleRole, isAccessibleRole, "TREE_TABLE_CELL");
        CNAUI_GETTER("TextFieldTreeTableCell typeSelector", getTypeSelector, isTypeSelector, "\"TextFieldTreeTableCell\"");
    }
    finish();
}
