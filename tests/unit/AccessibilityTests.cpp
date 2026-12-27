// SPDX-License-Identifier: MIT
// Roles, answers and actions are those that JavaFX 21 gives for the same nodes.
#include "UiFixture.hpp"

#include "CNAUI/collections/FXCollections.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/CheckBox.hpp"
#include "CNAUI/scene/control/ComboBox.hpp"
#include "CNAUI/scene/control/DatePicker.hpp"
#include "CNAUI/scene/control/Hyperlink.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/control/ListView.hpp"
#include "CNAUI/scene/control/Pagination.hpp"
#include "CNAUI/scene/control/PasswordField.hpp"
#include "CNAUI/scene/control/ProgressBar.hpp"
#include "CNAUI/scene/control/RadioButton.hpp"
#include "CNAUI/scene/control/ScrollBar.hpp"
#include "CNAUI/scene/control/ScrollPane.hpp"
#include "CNAUI/scene/control/Slider.hpp"
#include "CNAUI/scene/control/Spinner.hpp"
#include "CNAUI/scene/control/TabPane.hpp"
#include "CNAUI/scene/control/TableView.hpp"
#include "CNAUI/scene/control/TextArea.hpp"
#include "CNAUI/scene/control/TextField.hpp"
#include "CNAUI/scene/control/TitledPane.hpp"
#include "CNAUI/scene/control/ToggleButton.hpp"
#include "CNAUI/scene/control/Tooltip.hpp"
#include "CNAUI/scene/control/TreeView.hpp"
#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/image/ImageView.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/scene/text/Text.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;
using Attribute = AccessibleAttribute;
using Action = AccessibleAction;

class Accessibility : public cnaui::test::UiTest
{
protected:
    template <typename T>
    static T answer(Node& node, Attribute attribute)
    {
        const std::any value = node.queryAccessibleAttribute(attribute);
        EXPECT_TRUE(value.has_value()) << attribute.ordinal();
        const T* typed = std::any_cast<T>(&value);
        EXPECT_NE(typed, nullptr) << attribute.ordinal();
        return typed != nullptr ? *typed : T();
    }
    static bool none(Node& node, Attribute attribute) { return !node.queryAccessibleAttribute(attribute).has_value(); }
    static std::string text(Node& node, Attribute attribute = Attribute::TEXT) { return answer<std::string>(node, attribute); }
};

TEST_F(Accessibility, Roles)
{
    EXPECT_EQ(shape::Rectangle().getAccessibleRole(), AccessibleRole::NODE);
    EXPECT_EQ(VBox().getAccessibleRole(), AccessibleRole::PARENT);
    EXPECT_EQ(Group().getAccessibleRole(), AccessibleRole::PARENT);
    EXPECT_EQ(text::Text("t").getAccessibleRole(), AccessibleRole::TEXT);
    EXPECT_EQ(image::ImageView().getAccessibleRole(), AccessibleRole::IMAGE_VIEW);
    EXPECT_EQ(Button().getAccessibleRole(), AccessibleRole::BUTTON);
    EXPECT_EQ(Label().getAccessibleRole(), AccessibleRole::TEXT);
    EXPECT_EQ(CheckBox().getAccessibleRole(), AccessibleRole::CHECK_BOX);
    EXPECT_EQ(RadioButton().getAccessibleRole(), AccessibleRole::RADIO_BUTTON);
    EXPECT_EQ(ToggleButton().getAccessibleRole(), AccessibleRole::TOGGLE_BUTTON);
    EXPECT_EQ(Hyperlink().getAccessibleRole(), AccessibleRole::HYPERLINK);
    EXPECT_EQ(TextField().getAccessibleRole(), AccessibleRole::TEXT_FIELD);
    EXPECT_EQ(PasswordField().getAccessibleRole(), AccessibleRole::PASSWORD_FIELD);
    EXPECT_EQ(TextArea().getAccessibleRole(), AccessibleRole::TEXT_AREA);
    EXPECT_EQ(Slider().getAccessibleRole(), AccessibleRole::SLIDER);
    EXPECT_EQ(ScrollBar().getAccessibleRole(), AccessibleRole::SCROLL_BAR);
    EXPECT_EQ(ProgressBar().getAccessibleRole(), AccessibleRole::PROGRESS_INDICATOR);
    EXPECT_EQ(ProgressIndicator().getAccessibleRole(), AccessibleRole::PROGRESS_INDICATOR);
    EXPECT_EQ(TitledPane().getAccessibleRole(), AccessibleRole::TITLED_PANE);
    EXPECT_EQ(ListView<std::string>().getAccessibleRole(), AccessibleRole::LIST_VIEW);
    EXPECT_EQ(ListCell<std::string>().getAccessibleRole(), AccessibleRole::LIST_ITEM);
    EXPECT_EQ(TreeView<std::string>().getAccessibleRole(), AccessibleRole::TREE_VIEW);
    EXPECT_EQ(TreeCell<std::string>().getAccessibleRole(), AccessibleRole::TREE_ITEM);
    EXPECT_EQ(Spinner<int>(0, 10, 5).getAccessibleRole(), AccessibleRole::SPINNER);

    Label label("x");
    label.setAccessibleRole(AccessibleRole::BUTTON);
    EXPECT_EQ(answer<AccessibleRole>(label, Attribute::ROLE), AccessibleRole::BUTTON);
    int changes = 0;
    const auto listening = label.accessibleRoleProperty().subscribe([&] { ++changes; });
    EXPECT_EQ(label.accessibleRoleProperty().get(), AccessibleRole::BUTTON); // the property starts with what was set before
    label.setAccessibleRole(AccessibleRole::HYPERLINK);
    EXPECT_GE(changes, 1);
    EXPECT_EQ(label.getAccessibleRole(), AccessibleRole::HYPERLINK);
}

TEST_F(Accessibility, AnswersOfNodesAndControls)
{
    auto button = std::make_shared<Button>("_Go");
    button->setAccessibleHelp("help");
    button->setAccessibleRoleDescription("described");
    auto tipped = std::make_shared<Button>("Tip");
    tipped->setTooltip(std::make_shared<Tooltip>("the tip"));
    auto spoken = std::make_shared<Button>("Both");
    spoken->setTooltip(std::make_shared<Tooltip>("the tip"));
    spoken->setAccessibleHelp("the help");
    spoken->setAccessibleText("spoken");
    auto plain = std::make_shared<Label>("_Under"), parsed = std::make_shared<Label>("_Under");
    parsed->setMnemonicParsing(true);
    auto rectangle = std::make_shared<shape::Rectangle>(10, 10);
    auto box = std::make_shared<VBox>(button, tipped, spoken, plain, parsed, rectangle);
    show(box, 300, 300);
    frame();

    EXPECT_EQ(text(*button), "Go");
    EXPECT_EQ(text(*button, Attribute::MNEMONIC), "G");
    EXPECT_EQ(text(*button, Attribute::HELP), "help");
    EXPECT_EQ(text(*button, Attribute::ROLE_DESCRIPTION), "described");
    EXPECT_EQ(answer<AccessibleRole>(*button, Attribute::ROLE), AccessibleRole::BUTTON);
    EXPECT_EQ(answer<Parent*>(*button, Attribute::PARENT), box.get());
    EXPECT_EQ(answer<Scene*>(*button, Attribute::SCENE), scene.get());
    EXPECT_FALSE(answer<bool>(*button, Attribute::DISABLED));
    EXPECT_TRUE(answer<bool>(*button, Attribute::VISIBLE));
    EXPECT_EQ(answer<cnaui::geometry::Bounds>(*button, Attribute::BOUNDS), button->localToScreen(button->getBoundsInLocal()));
    EXPECT_EQ(text(*tipped, Attribute::HELP), "the tip");
    EXPECT_EQ(text(*spoken, Attribute::HELP), "the help");
    EXPECT_EQ(text(*spoken), "spoken");
    EXPECT_EQ(text(*plain), "_Under");
    EXPECT_TRUE(none(*plain, Attribute::MNEMONIC));
    EXPECT_EQ(text(*plain, Attribute::HELP), ""); // a control answers with an empty text
    EXPECT_EQ(text(*parsed), "Under");
    EXPECT_EQ(text(*parsed, Attribute::MNEMONIC), "U");

    // A node that is no control has a text and a help only if they were set.
    EXPECT_TRUE(none(*rectangle, Attribute::TEXT));
    EXPECT_TRUE(none(*rectangle, Attribute::HELP));
    EXPECT_TRUE(none(*rectangle, Attribute::ROLE_DESCRIPTION));
    rectangle->setAccessibleText("rect");
    EXPECT_EQ(text(*rectangle), "rect");
    EXPECT_TRUE(none(*rectangle, Attribute::CHILDREN));
    EXPECT_EQ(answer<std::vector<NodePtr>>(*box, Attribute::CHILDREN).size(), 6U);
    EXPECT_TRUE(none(*box, Attribute::TEXT));
    EXPECT_EQ(text::Text("t").queryAccessibleAttribute(Attribute::TEXT).has_value(), true);

    // The node itself counts for VISIBLE, the parents too for DISABLED.
    box->setVisible(false);
    EXPECT_TRUE(answer<bool>(*button, Attribute::VISIBLE));
    box->setVisible(true);
    box->setDisable(true);
    EXPECT_TRUE(answer<bool>(*button, Attribute::DISABLED));
}

TEST_F(Accessibility, ValuesOfControls)
{
    CheckBox check("Check");
    check.setAllowIndeterminate(true);
    check.setIndeterminate(true);
    EXPECT_TRUE(answer<bool>(check, Attribute::INDETERMINATE));
    EXPECT_FALSE(answer<bool>(check, Attribute::SELECTED));
    ToggleButton toggle("T");
    toggle.setSelected(true);
    EXPECT_TRUE(answer<bool>(toggle, Attribute::SELECTED));
    EXPECT_FALSE(answer<bool>(*std::make_shared<RadioButton>("r"), Attribute::SELECTED));
    Hyperlink link("link");
    link.setVisited(true);
    EXPECT_TRUE(answer<bool>(link, Attribute::VISITED));

    Slider slider(1, 9, 4);
    EXPECT_EQ(answer<double>(slider, Attribute::VALUE), 4);
    EXPECT_EQ(answer<double>(slider, Attribute::MIN_VALUE), 1);
    EXPECT_EQ(answer<double>(slider, Attribute::MAX_VALUE), 9);
    EXPECT_EQ(answer<cnaui::geometry::Orientation>(slider, Attribute::ORIENTATION), cnaui::geometry::Orientation::HORIZONTAL);
    ScrollBar scroll;
    scroll.setMax(50);
    scroll.setValue(10);
    EXPECT_EQ(answer<double>(scroll, Attribute::VALUE), 10);
    EXPECT_EQ(answer<double>(scroll, Attribute::MAX_VALUE), 50);
    ProgressBar bar(0.25);
    EXPECT_EQ(answer<double>(bar, Attribute::VALUE), 0.25);
    EXPECT_EQ(answer<double>(bar, Attribute::MAX_VALUE), 1);
    EXPECT_FALSE(answer<bool>(bar, Attribute::INDETERMINATE));
    EXPECT_EQ(answer<cnaui::geometry::Orientation>(bar, Attribute::ORIENTATION), cnaui::geometry::Orientation::HORIZONTAL);
    ProgressIndicator indicator;
    EXPECT_TRUE(answer<bool>(indicator, Attribute::INDETERMINATE));
    EXPECT_EQ(answer<double>(indicator, Attribute::VALUE), -1);
    EXPECT_TRUE(none(indicator, Attribute::ORIENTATION));
    TitledPane titled("Title", std::make_shared<Label>("in"));
    EXPECT_TRUE(answer<bool>(titled, Attribute::EXPANDED));
    EXPECT_EQ(text(titled), "Title");

    TextArea area("one\ntwo");
    area.selectRange(1, 3);
    EXPECT_EQ(text(area), "one\ntwo");
    EXPECT_EQ(answer<int>(area, Attribute::CARET_OFFSET), 3);
    EXPECT_EQ(answer<int>(area, Attribute::SELECTION_START), 1);
    EXPECT_EQ(answer<int>(area, Attribute::SELECTION_END), 3);
    EXPECT_TRUE(answer<bool>(area, Attribute::EDITABLE));
    EXPECT_EQ(answer<text::Font>(area, Attribute::FONT), area.getFont());
    TextField empty;
    empty.setPromptText("prompt");
    EXPECT_EQ(text(empty), "prompt");
    PasswordField password;
    password.setText("secret");
    EXPECT_TRUE(none(password, Attribute::TEXT));
    EXPECT_EQ(answer<int>(password, Attribute::CARET_OFFSET), 0);

    ListView<std::string> list(cnaui::collections::FXCollections::observableArrayList<std::string>("a", "b"));
    EXPECT_EQ(answer<int>(list, Attribute::ITEM_COUNT), 2);
    EXPECT_FALSE(answer<bool>(list, Attribute::MULTIPLE_SELECTION));
    Spinner<int> spinner(0, 10, 5);
    EXPECT_EQ(text(spinner), "5");
}

TEST_F(Accessibility, ViewsAndCells)
{
    using Item = TreeItem<std::string>;
    auto root = std::make_shared<Item>("root"), child = std::make_shared<Item>("child");
    child->getChildren().add(std::make_shared<Item>("leaf"));
    root->getChildren().add(child);
    root->setExpanded(true);
    auto tree = std::make_shared<TreeView<std::string>>(root);
    tree->getSelectionModel()->select(1);
    auto list = std::make_shared<ListView<std::string>>(cnaui::collections::FXCollections::observableArrayList<std::string>("a", "b"));
    list->getSelectionModel()->select(1);
    auto table = std::make_shared<TableView<std::string>>(cnaui::collections::FXCollections::observableArrayList<std::string>("a", "b", "c"));
    auto one = std::make_shared<TableColumn<std::string, std::string>>("one"), two = std::make_shared<TableColumn<std::string, std::string>>("two");
    one->setCellValueFactory([](auto& data) { return data.getValue(); });
    two->setCellValueFactory([](auto& data) { return data.getValue() + "2"; });
    table->getColumns().addAll(one, two);
    auto tabs = std::make_shared<TabPane>(std::make_shared<Tab>("one"), std::make_shared<Tab>("two"));
    auto combo = std::make_shared<ComboBox<std::string>>(cnaui::collections::FXCollections::observableArrayList<std::string>("a", "b"));
    auto scroll = std::make_shared<ScrollPane>(std::make_shared<Label>("content"));
    auto pagination = std::make_shared<Pagination>(5, 2);
    auto date = std::make_shared<DatePicker>(std::chrono::year(2024) / 2 / 29);
    show(std::make_shared<VBox>(table, tree, tabs, list, combo, scroll, pagination, date), 500, 1200);
    frame();

    EXPECT_EQ(answer<int>(*table, Attribute::ROW_COUNT), 3);
    EXPECT_EQ(answer<int>(*table, Attribute::COLUMN_COUNT), 2);
    EXPECT_FALSE(answer<bool>(*table, Attribute::MULTIPLE_SELECTION));
    EXPECT_EQ(answer<int>(*tree, Attribute::ROW_COUNT), 2);
    EXPECT_FALSE(answer<bool>(*tree, Attribute::MULTIPLE_SELECTION));
    EXPECT_EQ(answer<int>(*tabs, Attribute::ITEM_COUNT), 2);
    EXPECT_EQ(answer<int>(*pagination, Attribute::ITEM_COUNT), 5);
    EXPECT_EQ(answer<NodePtr>(*scroll, Attribute::CONTENTS), scroll->getContent());
    EXPECT_EQ(answer<std::chrono::year_month_day>(*date, Attribute::DATE), std::chrono::year(2024) / 2 / 29);
    EXPECT_TRUE(answer<bool>(*date, Attribute::EDITABLE));
    EXPECT_FALSE(answer<bool>(*date, Attribute::EXPANDED));
    EXPECT_FALSE(answer<bool>(*combo, Attribute::EDITABLE));
    combo->executeAccessibleAction(Action::EXPAND);
    EXPECT_TRUE(combo->isShowing());
    EXPECT_TRUE(answer<bool>(*combo, Attribute::EXPANDED));
    combo->executeAccessibleAction(Action::COLLAPSE);
    EXPECT_FALSE(combo->isShowing());

    const auto second = [](Node& view, const char* selector) {
        const auto cells = view.lookupAll(selector);
        return cells.size() > 1 ? cells[1] : nullptr;
    };
    const auto listCell = second(*list, ".list-cell");
    ASSERT_TRUE(listCell);
    EXPECT_EQ(answer<int>(*listCell, Attribute::INDEX), 1);
    EXPECT_TRUE(answer<bool>(*listCell, Attribute::SELECTED));
    EXPECT_EQ(text(*listCell), "b");
    const auto treeCell = second(*tree, ".tree-cell");
    ASSERT_TRUE(treeCell);
    EXPECT_EQ(answer<int>(*treeCell, Attribute::INDEX), 1);
    EXPECT_EQ(answer<int>(*treeCell, Attribute::DISCLOSURE_LEVEL), 1);
    EXPECT_FALSE(answer<bool>(*treeCell, Attribute::EXPANDED));
    EXPECT_FALSE(answer<bool>(*treeCell, Attribute::LEAF));
    EXPECT_TRUE(answer<bool>(*treeCell, Attribute::SELECTED));
    EXPECT_EQ(text(*treeCell), "child");
    const auto tableCell = second(*table, ".table-cell"); // the second cell of the first row
    ASSERT_TRUE(tableCell);
    EXPECT_EQ(answer<int>(*tableCell, Attribute::ROW_INDEX), 0);
    EXPECT_EQ(answer<int>(*tableCell, Attribute::COLUMN_INDEX), 1);
    EXPECT_EQ(text(*tableCell), "a2");
    EXPECT_EQ(static_cast<int>(AccessibleAttribute::ToggleState::INDETERMINATE), 2);
}

TEST_F(Accessibility, Actions)
{
    auto first = std::make_shared<Button>("first"), plain = std::make_shared<Button>("a"), untraversable = std::make_shared<Button>("b"), disabled = std::make_shared<Button>("d");
    untraversable->setFocusTraversable(false);
    disabled->setDisable(true);
    auto rectangle = std::make_shared<shape::Rectangle>(10, 10), traversable = std::make_shared<shape::Rectangle>(10, 10);
    traversable->setFocusTraversable(true);
    show(std::make_shared<VBox>(first, rectangle, plain, untraversable, traversable, disabled), 300, 200);
    const auto asked = [&](Node& node) {
        first->requestFocus();
        node.executeAccessibleAction(Action::REQUEST_FOCUS);
        return node.isFocused();
    };
    EXPECT_FALSE(asked(*rectangle));
    EXPECT_TRUE(asked(*plain));
    EXPECT_FALSE(asked(*untraversable));
    EXPECT_TRUE(asked(*traversable));
    EXPECT_FALSE(asked(*disabled));

    int fired = 0;
    plain->setOnAction([&] { ++fired; });
    disabled->setOnAction([&] { ++fired; });
    plain->executeAccessibleAction(Action::FIRE);
    EXPECT_EQ(fired, 1);
    disabled->executeAccessibleAction(Action::FIRE);
    EXPECT_EQ(fired, 1);
    CheckBox check;
    check.executeAccessibleAction(Action::FIRE);
    EXPECT_TRUE(check.isSelected());
    RadioButton radio("r");
    radio.executeAccessibleAction(Action::FIRE);
    EXPECT_TRUE(radio.isSelected());

    Slider slider(1, 9, 4);
    slider.executeAccessibleAction(Action::INCREMENT); // by a block, which is 10
    EXPECT_EQ(slider.getValue(), 9);
    Slider wide(0, 100, 50);
    wide.executeAccessibleAction(Action::DECREMENT);
    EXPECT_EQ(wide.getValue(), 40);
    wide.executeAccessibleAction(Action::SET_VALUE, {70.0});
    EXPECT_EQ(wide.getValue(), 70);
    ScrollBar scroll;
    scroll.setMax(50);
    scroll.setValue(10);
    scroll.executeAccessibleAction(Action::INCREMENT);
    EXPECT_EQ(scroll.getValue(), 11);
    scroll.executeAccessibleAction(Action::BLOCK_INCREMENT);
    EXPECT_EQ(scroll.getValue(), 21);
    scroll.executeAccessibleAction(Action::DECREMENT);
    EXPECT_EQ(scroll.getValue(), 20);
    scroll.executeAccessibleAction(Action::BLOCK_DECREMENT); // JavaFX goes up by a block here
    EXPECT_EQ(scroll.getValue(), 10);
    scroll.executeAccessibleAction(Action::SET_VALUE, {33});
    EXPECT_EQ(scroll.getValue(), 33);
    TitledPane titled("Title", std::make_shared<Label>("in"));
    titled.executeAccessibleAction(Action::COLLAPSE);
    EXPECT_FALSE(titled.isExpanded());
    titled.executeAccessibleAction(Action::EXPAND);
    EXPECT_TRUE(titled.isExpanded());
    TextField field("abc");
    field.executeAccessibleAction(Action::SET_TEXT, {std::string("xyz")});
    EXPECT_EQ(field.getText(), "xyz");
    field.executeAccessibleAction(Action::SET_TEXT, {"literal"});
    EXPECT_EQ(field.getText(), "literal");
    field.executeAccessibleAction(Action::SET_TEXT_SELECTION, {0, 2});
    EXPECT_EQ(field.getSelectedText(), "li");
    Spinner<int> spinner(0, 10, 5);
    spinner.executeAccessibleAction(Action::INCREMENT);
    EXPECT_EQ(spinner.getValue(), 6);
}

// A control asks its skin before it answers itself, and hands it the actions, as in JavaFX.
#include "CNAUI/scene/control/skin/ButtonSkin.hpp"

namespace
{
    struct TalkingSkin final : skin::ButtonSkin
    {
        using ButtonSkin::ButtonSkin;
        std::any queryAccessibleAttribute(Attribute attribute, const std::vector<std::any>& parameters = {}) override
        {
            if (attribute == Attribute::ITEM_COUNT)
                return 3;
            if (attribute == Attribute::ITEM_AT_INDEX)
                return std::any_cast<int>(parameters.at(0)) * 10;
            return ButtonSkin::queryAccessibleAttribute(attribute, parameters);
        }
        void executeAccessibleAction(Action action, const std::vector<std::any>& parameters = {}) override
        {
            if (action == Action::SHOW_MENU)
                ++menus;
            ButtonSkin::executeAccessibleAction(action, parameters);
        }
        int menus = 0;
    };
}

TEST_F(Accessibility, TheSkinIsAskedFirst)
{
    auto button = std::make_shared<cnaui::scene::control::Button>("Text");
    button->setTooltip(std::make_shared<Tooltip>("tip"));
    show(std::make_shared<VBox>(button));
    EXPECT_FALSE(button->queryAccessibleAttribute(Attribute::ITEM_COUNT).has_value()); // the skin of CNAUI knows nothing more
    auto talking = std::make_shared<TalkingSkin>(*button);
    button->setSkin(talking);
    EXPECT_EQ(std::any_cast<int>(button->queryAccessibleAttribute(Attribute::ITEM_COUNT)), 3);
    EXPECT_EQ(std::any_cast<int>(button->queryAccessibleAttribute(Attribute::ITEM_AT_INDEX, {4})), 40);
    EXPECT_EQ(std::any_cast<std::string>(button->queryAccessibleAttribute(Attribute::TEXT)), "Text"); // what the skin leaves, the control answers
    EXPECT_EQ(std::any_cast<std::string>(button->queryAccessibleAttribute(Attribute::HELP)), "tip");
    int fired = 0;
    button->setOnAction([&] { ++fired; });
    button->executeAccessibleAction(Action::SHOW_MENU);
    EXPECT_EQ(talking->menus, 1);
    button->executeAccessibleAction(Action::FIRE); // reaches the skin, and the control still acts
    EXPECT_EQ(fired, 1);
}

// JavaFX 21, tools/javafx-probes/ToggleStateLab-fx.txt: TOGGLE_STATE, SELECTED and INDETERMINATE of a check box, a toggle button and a
// radio button in each state. None of them answers TOGGLE_STATE; only a check box answers INDETERMINATE.
TEST_F(Accessibility, ToggleStatesLikeJavaFX)
{
    using cnaui::scene::AccessibleAttribute;
    auto c = std::make_shared<CheckBox>("c");
    auto t = std::make_shared<cnaui::scene::control::ToggleButton>("t");
    auto r = std::make_shared<RadioButton>("r");
    show(std::make_shared<VBox>(c, t, r));
    const auto text = [](const std::any& answer) -> std::string {
        if (const auto* b = std::any_cast<bool>(&answer))
            return *b ? "true" : "false";
        return answer.has_value() ? "?" : "null";
    };
    std::string log;
    const auto ask = [&](const std::string& what, cnaui::scene::Node& n) {
        log += what + " -> TOGGLE_STATE " + text(n.queryAccessibleAttribute(AccessibleAttribute::TOGGLE_STATE)) + ", SELECTED " + text(n.queryAccessibleAttribute(AccessibleAttribute::SELECTED)) +
               ", INDETERMINATE " + text(n.queryAccessibleAttribute(AccessibleAttribute::INDETERMINATE)) + "\n";
    };
    ask("check box unchecked", *c);
    c->setSelected(true);
    ask("check box checked", *c);
    c->setIndeterminate(true);
    ask("check box indeterminate", *c);
    ask("toggle button unselected", *t);
    t->setSelected(true);
    ask("toggle button selected", *t);
    ask("radio button unselected", *r);
    r->setSelected(true);
    ask("radio button selected", *r);
    EXPECT_EQ(log, R"(check box unchecked -> TOGGLE_STATE null, SELECTED false, INDETERMINATE false
check box checked -> TOGGLE_STATE null, SELECTED true, INDETERMINATE false
check box indeterminate -> TOGGLE_STATE null, SELECTED true, INDETERMINATE true
toggle button unselected -> TOGGLE_STATE null, SELECTED false, INDETERMINATE null
toggle button selected -> TOGGLE_STATE null, SELECTED true, INDETERMINATE null
radio button unselected -> TOGGLE_STATE null, SELECTED false, INDETERMINATE null
radio button selected -> TOGGLE_STATE null, SELECTED true, INDETERMINATE null
)");
}
