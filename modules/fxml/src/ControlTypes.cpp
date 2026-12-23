// SPDX-License-Identifier: MIT
#include "Types.hpp"

#include "CNAUI/reflect/TypeRegistry.hpp"
#include "CNAUI/fxml/ControlTypes.hpp"
#include "CNAUI/scene/control/Accordion.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/ButtonBar.hpp"
#include "CNAUI/scene/control/ButtonBase.hpp"
#include "CNAUI/scene/control/ButtonType.hpp"
#include "CNAUI/scene/control/CheckBox.hpp"
#include "CNAUI/scene/control/ColorPicker.hpp"
#include "CNAUI/scene/control/ContextMenu.hpp"
#include "CNAUI/scene/control/Control.hpp"
#include "CNAUI/scene/control/DatePicker.hpp"
#include "CNAUI/scene/control/DialogPane.hpp"
#include "CNAUI/scene/control/Hyperlink.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/control/Labeled.hpp"
#include "CNAUI/scene/control/MenuBar.hpp"
#include "CNAUI/scene/control/MenuButton.hpp"
#include "CNAUI/scene/control/MenuItem.hpp"
#include "CNAUI/scene/control/Pagination.hpp"
#include "CNAUI/scene/control/PasswordField.hpp"
#include "CNAUI/scene/control/ProgressBar.hpp"
#include "CNAUI/scene/control/ProgressIndicator.hpp"
#include "CNAUI/scene/control/RadioButton.hpp"
#include "CNAUI/scene/control/ScrollBar.hpp"
#include "CNAUI/scene/control/ScrollPane.hpp"
#include "CNAUI/scene/control/Separator.hpp"
#include "CNAUI/scene/control/Slider.hpp"
#include "CNAUI/scene/control/SplitPane.hpp"
#include "CNAUI/scene/control/Tab.hpp"
#include "CNAUI/scene/control/TabPane.hpp"
#include "CNAUI/scene/control/TextArea.hpp"
#include "CNAUI/scene/control/TextField.hpp"
#include "CNAUI/scene/control/TextInputControl.hpp"
#include "CNAUI/scene/control/TitledPane.hpp"
#include "CNAUI/scene/control/ToggleButton.hpp"
#include "CNAUI/scene/control/ToggleGroup.hpp"
#include "CNAUI/scene/control/ToolBar.hpp"
#include "CNAUI/scene/control/Tooltip.hpp"

#define P(name) .property(#name, [](auto& o) -> auto& { return o.name##Property(); })
#define L(name, Name) .list(#name, [](auto& o) -> auto& { return o.get##Name(); })

namespace cnaui::fxml
{
    using reflect::Arguments;
    using reflect::TypeRegistry;
    using geometry::Insets;
    using scene::Node;

    namespace
    {
        std::vector<double> numbers(const std::string& text)
        {
            std::vector<double> result;
            for (std::size_t start = 0; start < text.size();)
            {
                const auto end = std::min(text.find(',', start), text.size());
                const auto first = text.find_first_not_of(' ', start);
                result.push_back(reflect::fromText<double>(text.substr(first, text.find_last_not_of(' ', end - 1) + 1 - first)));
                start = end + 1;
            }
            return result;
        }
        /// A generic control, whose elements are texts unless a controller says otherwise.
        template <template <typename> class C>
        void ofText(const std::string& name)
        {
            (void)TypeRegistry::get<C<std::string>>();
            (void)TypeRegistry::add<C<std::string>>("javafx.scene.control." + name);
        }
    }

    void describeControlTypes()
    {
        TypeRegistry::add<scene::control::Control>("javafx.scene.control.Control").base<scene::layout::Region>()
            P(tooltip) P(contextMenu);
        TypeRegistry::add<scene::control::Labeled>("javafx.scene.control.Labeled").base<scene::control::Control>().defaultProperty("text")
            P(text) P(graphic) P(font) P(textFill) P(alignment) P(textAlignment) P(textOverrun) P(ellipsisString) P(wrapText) P(underline)
            P(lineSpacing) P(contentDisplay) P(graphicTextGap) P(mnemonicParsing);
        TypeRegistry::add<scene::control::Label>("javafx.scene.control.Label").base<scene::control::Labeled>()
            P(labelFor);
        TypeRegistry::add<scene::control::ButtonBase>("javafx.scene.control.ButtonBase").base<scene::control::Labeled>()
            P(onAction);
        TypeRegistry::add<scene::control::Button>("javafx.scene.control.Button").base<scene::control::ButtonBase>()
            P(defaultButton) P(cancelButton);
        TypeRegistry::add<scene::control::ToggleGroup>("javafx.scene.control.ToggleGroup") P(userData);
        TypeRegistry::add<scene::control::Toggle>("javafx.scene.control.Toggle");
        TypeRegistry::add<scene::control::ToggleButton>("javafx.scene.control.ToggleButton").base<scene::control::ButtonBase>().base<scene::control::Toggle>()
            P(selected) P(toggleGroup);
        TypeRegistry::add<scene::control::RadioButton>("javafx.scene.control.RadioButton").base<scene::control::ToggleButton>();
        TypeRegistry::add<scene::control::CheckBox>("javafx.scene.control.CheckBox").base<scene::control::ButtonBase>()
            P(selected) P(indeterminate) P(allowIndeterminate);
        TypeRegistry::add<scene::control::Hyperlink>("javafx.scene.control.Hyperlink").base<scene::control::ButtonBase>()
            P(visited);
        TypeRegistry::add<scene::control::MenuItem>("javafx.scene.control.MenuItem") P(onMenuValidation)
            P(text) P(graphic) P(id) P(style) P(disable) P(visible) P(mnemonicParsing) P(accelerator) P(userData) P(onAction)
            L(styleClass, StyleClass);
        TypeRegistry::add<scene::control::CheckMenuItem>("javafx.scene.control.CheckMenuItem").base<scene::control::MenuItem>()
            P(selected);
        TypeRegistry::add<scene::control::RadioMenuItem>("javafx.scene.control.RadioMenuItem").base<scene::control::MenuItem>().base<scene::control::Toggle>()
            P(selected) P(toggleGroup);
        TypeRegistry::add<scene::control::CustomMenuItem>("javafx.scene.control.CustomMenuItem").base<scene::control::MenuItem>()
            P(content) P(hideOnClick);
        TypeRegistry::add<scene::control::SeparatorMenuItem>("javafx.scene.control.SeparatorMenuItem").base<scene::control::CustomMenuItem>();
        TypeRegistry::add<scene::control::Menu>("javafx.scene.control.Menu").base<scene::control::MenuItem>().defaultProperty("items")
            P(onShowing) P(onShown) P(onHiding) P(onHidden) L(items, Items);
        TypeRegistry::add<scene::control::MenuBar>("javafx.scene.control.MenuBar").base<scene::control::Control>().defaultProperty("menus")
            L(menus, Menus);
        TypeRegistry::add<scene::control::PopupControl>("javafx.scene.control.PopupControl").base<stage::PopupWindow>()
            P(id) P(style) P(minWidth) P(minHeight) P(prefWidth) P(prefHeight) P(maxWidth) P(maxHeight) L(styleClass, StyleClass);
        TypeRegistry::add<scene::control::ContextMenu>("javafx.scene.control.ContextMenu").base<scene::control::PopupControl>()
            P(onAction) L(items, Items);
        TypeRegistry::add<scene::control::MenuButton>("javafx.scene.control.MenuButton").base<scene::control::ButtonBase>()
            P(popupSide) P(onShowing) P(onShown) P(onHiding) P(onHidden) L(items, Items);
        TypeRegistry::add<scene::control::SplitMenuButton>("javafx.scene.control.SplitMenuButton").base<scene::control::MenuButton>();
        TypeRegistry::add<scene::control::Accordion>("javafx.scene.control.Accordion").base<scene::control::Control>()
            P(expandedPane) L(panes, Panes);
        TypeRegistry::add<scene::control::TitledPane>("javafx.scene.control.TitledPane").base<scene::control::Labeled>().defaultProperty("content")
            P(content) P(expanded) P(animated) P(collapsible);
        TypeRegistry::add<scene::control::ButtonBar>("javafx.scene.control.ButtonBar").base<scene::control::Control>()
            P(buttonOrder) P(buttonMinWidth) L(buttons, Buttons)
            .attached<Node, scene::control::ButtonBar::ButtonData>("buttonData", [](const auto& node, auto value) { scene::control::ButtonBar::setButtonData(node, value); })
            .attached<Node, bool>("buttonUniformSize", [](const auto& node, bool value) { scene::control::ButtonBar::setButtonUniformSize(node, value); });
        TypeRegistry::add<scene::control::DialogPane>("javafx.scene.control.DialogPane").base<scene::layout::Pane>().defaultProperty("buttonTypes")
            P(header) P(headerText) P(graphic) P(content) P(contentText) P(expandableContent) P(expanded) L(buttonTypes, ButtonTypes);
        TypeRegistry::add<scene::control::Pagination>("javafx.scene.control.Pagination").base<scene::control::Control>()
            P(pageCount) P(currentPageIndex) P(maxPageIndicatorCount) P(pageFactory);
        TypeRegistry::add<scene::control::ProgressIndicator>("javafx.scene.control.ProgressIndicator").base<scene::control::Control>()
            P(progress);
        TypeRegistry::add<scene::control::ProgressBar>("javafx.scene.control.ProgressBar").base<scene::control::ProgressIndicator>();
        TypeRegistry::add<scene::control::ScrollBar>("javafx.scene.control.ScrollBar").base<scene::control::Control>()
            P(min) P(max) P(value) P(orientation) P(visibleAmount) P(unitIncrement) P(blockIncrement);
        TypeRegistry::add<scene::control::ScrollPane>("javafx.scene.control.ScrollPane").base<scene::control::Control>().defaultProperty("content")
            P(content) P(hbarPolicy) P(vbarPolicy) P(hvalue) P(vvalue) P(hmin) P(hmax) P(vmin) P(vmax) P(fitToWidth) P(fitToHeight) P(pannable)
            P(prefViewportWidth) P(prefViewportHeight) P(minViewportWidth) P(minViewportHeight);
        TypeRegistry::add<scene::control::Separator>("javafx.scene.control.Separator").base<scene::control::Control>()
            P(orientation) P(halignment) P(valignment);
        TypeRegistry::add<scene::control::Slider>("javafx.scene.control.Slider").base<scene::control::Control>()
            P(min) P(max) P(value) P(valueChanging) P(orientation) P(showTickLabels) P(showTickMarks) P(majorTickUnit) P(minorTickCount)
            P(snapToTicks) P(blockIncrement) P(labelFormatter);
        TypeRegistry::add<scene::control::SplitPane>("javafx.scene.control.SplitPane").base<scene::control::Control>().defaultProperty("items")
            P(orientation) L(items, Items)
            .setter<std::string>("dividerPositions", [](scene::control::SplitPane& pane, const std::string& text) { pane.setDividerPositions(numbers(text)); })
            .attached<Node, bool>("resizableWithParent", [](const auto& node, bool value) { scene::control::SplitPane::setResizableWithParent(*node, value); });
        TypeRegistry::add<scene::control::Tab>("javafx.scene.control.Tab").defaultProperty("content")
            P(text) P(graphic) P(content) P(id) P(style) P(tooltip) P(contextMenu) P(closable) P(disable) P(userData) P(onSelectionChanged)
            P(onCloseRequest) P(onClosed) L(styleClass, StyleClass);
        TypeRegistry::add<scene::control::TabPane>("javafx.scene.control.TabPane") P(rotateGraphic) P(tabDragPolicy).base<scene::control::Control>().defaultProperty("tabs")
            P(selectionModel) P(side) P(tabClosingPolicy) P(tabMinWidth) P(tabMaxWidth) P(tabMinHeight) P(tabMaxHeight) L(tabs, Tabs);
        TypeRegistry::add<scene::control::TextInputControl>("javafx.scene.control.TextInputControl").base<scene::control::Control>().defaultProperty("text")
            P(text) P(promptText) P(font) P(editable) P(textFormatter);
        TypeRegistry::add<scene::control::TextField>("javafx.scene.control.TextField").base<scene::control::TextInputControl>()
            P(prefColumnCount) P(alignment) P(onAction);
        TypeRegistry::add<scene::control::PasswordField>("javafx.scene.control.PasswordField").base<scene::control::TextField>();
        TypeRegistry::add<scene::control::TextArea>("javafx.scene.control.TextArea").base<scene::control::TextInputControl>()
            P(prefColumnCount) P(prefRowCount) P(wrapText) P(scrollTop) P(scrollLeft);
        TypeRegistry::add<scene::control::ToolBar>("javafx.scene.control.ToolBar").base<scene::control::Control>().defaultProperty("items")
            P(orientation) L(items, Items);
        TypeRegistry::add<scene::control::Tooltip>("javafx.scene.control.Tooltip").base<scene::control::PopupControl>()
            P(text) P(font) P(wrapText) P(graphic) P(contentDisplay) P(graphicTextGap) P(textAlignment) P(textOverrun) P(showDelay) P(showDuration)
            P(hideDelay);
        TypeRegistry::add<scene::control::ButtonType>("javafx.scene.control.ButtonType")
            .constant("OK", scene::control::ButtonType::OK).constant("CANCEL", scene::control::ButtonType::CANCEL).constant("CLOSE", scene::control::ButtonType::CLOSE)
            .constant("YES", scene::control::ButtonType::YES).constant("NO", scene::control::ButtonType::NO).constant("APPLY", scene::control::ButtonType::APPLY)
            .constant("FINISH", scene::control::ButtonType::FINISH).constant("NEXT", scene::control::ButtonType::NEXT).constant("PREVIOUS", scene::control::ButtonType::PREVIOUS)
            .constructor({"text", "buttonData"}, [](const Arguments& a) {
                return scene::control::ButtonType(a.get<std::string>("text"), a.get("buttonData", scene::control::ButtonBar::ButtonData::OTHER));
            });
        TypeRegistry::add<scene::control::DatePicker>("javafx.scene.control.DatePicker").base<scene::control::ComboBoxBase<std::chrono::year_month_day>>()
            P(showWeekNumbers);
        TypeRegistry::add<scene::control::ColorPicker>("javafx.scene.control.ColorPicker").base<scene::control::ComboBoxBase<scene::paint::Color>>();
        for (const char* name : {"PropertyValueFactory", "TreeItemPropertyValueFactory"})
            TypeRegistry::add<reflect::detail::PropertyName>(std::string("javafx.scene.control.cell.") + name).constructor({"property"}, [](const Arguments& a) {
                return reflect::detail::PropertyName{a.get<std::string>("property")};
            });

        ofText<scene::control::ListView>("ListView");
        ofText<scene::control::ComboBox>("ComboBox");
        ofText<scene::control::ChoiceBox>("ChoiceBox");
        ofText<scene::control::TreeView>("TreeView");
        ofText<scene::control::TreeItem>("TreeItem");
        // The classes inside SpinnerValueFactory, for <valueFactory> of a spinner.
        using scene::control::DoubleSpinnerValueFactory;
        using scene::control::IntegerSpinnerValueFactory;
        TypeRegistry::add<IntegerSpinnerValueFactory>("javafx.scene.control.SpinnerValueFactory.IntegerSpinnerValueFactory").base<scene::control::SpinnerValueFactory<int>>()
            P(min) P(max) P(amountToStepBy) P(wrapAround) P(value)
            .constructor({"min", "max", "initialValue", "amountToStepBy"}, [](const Arguments& a) {
                const int min = a.get<int>("min"), max = a.get<int>("max", 100);
                return std::make_shared<IntegerSpinnerValueFactory>(min, max, a.get<int>("initialValue", min), a.get<int>("amountToStepBy", 1));
            });
        TypeRegistry::add<DoubleSpinnerValueFactory>("javafx.scene.control.SpinnerValueFactory.DoubleSpinnerValueFactory").base<scene::control::SpinnerValueFactory<double>>()
            P(min) P(max) P(amountToStepBy) P(wrapAround) P(value)
            .constructor({"min", "max", "initialValue", "amountToStepBy"}, [](const Arguments& a) {
                const double min = a.get<double>("min"), max = a.get<double>("max", 100.0);
                return std::make_shared<DoubleSpinnerValueFactory>(min, max, a.get<double>("initialValue", min), a.get<double>("amountToStepBy", 1.0));
            });
        (void)TypeRegistry::get<scene::control::Spinner<int>>();
        (void)TypeRegistry::add<scene::control::Spinner<int>>("javafx.scene.control.Spinner");
    }
}
