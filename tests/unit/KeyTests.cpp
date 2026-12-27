// SPDX-License-Identifier: MIT
// What keys do on the controls. The expected texts are the logs of the same keys in JavaFX 21 on Linux
// (tools/javafx-probes/KeyLab.java): "|" stands before each key, and what the key changed follows it.
#include "UiFixture.hpp"

#include <format>

#include "CNAUI/beans/property/SimpleStringProperty.hpp"
#include "CNAUI/collections/FXCollections.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/CheckBox.hpp"
#include "CNAUI/scene/control/ChoiceBox.hpp"
#include "CNAUI/scene/control/ComboBox.hpp"
#include "CNAUI/scene/control/DatePicker.hpp"
#include "CNAUI/scene/control/Hyperlink.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/control/RadioButton.hpp"
#include "CNAUI/scene/control/Slider.hpp"
#include "CNAUI/scene/control/Spinner.hpp"
#include "CNAUI/scene/control/TitledPane.hpp"
#include "CNAUI/scene/control/ToggleButton.hpp"
#include "CNAUI/scene/layout/VBox.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;
using cnaui::collections::FXCollections;

class Keys : public cnaui::test::UiTest
{
protected:
    void SetUp() override
    {
        combo = std::make_shared<ComboBox<std::string>>(FXCollections::observableArrayList<std::string>("one", "two", "three"));
        choice = std::make_shared<ChoiceBox<std::string>>(FXCollections::observableArrayList<std::string>("one", "two", "three"));
        choice->setValue("one");
        spinner = std::make_shared<Spinner<int>>(0, 5, 3);
        date = std::make_shared<DatePicker>(std::chrono::year(2024) / 2 / 29);
        check = std::make_shared<CheckBox>("check");
        check->setAllowIndeterminate(true);
        group = std::make_shared<ToggleGroup>();
        r1 = std::make_shared<RadioButton>("r1");
        r2 = std::make_shared<RadioButton>("r2");
        r3 = std::make_shared<RadioButton>("r3");
        for (const auto& radio : {r1, r2, r3})
            radio->setToggleGroup(group);
        r1->setSelected(true);
        slider = std::make_shared<Slider>(0, 100, 50);
        toggle = std::make_shared<ToggleButton>("toggle");
        link = std::make_shared<Hyperlink>("link");
        titled = std::make_shared<TitledPane>("titled", std::make_shared<Label>("in"));
        button = std::make_shared<Button>("button");
        const auto say = [log = log](std::string text) { *log += text + ";"; }; // the scene tells of the focus when it goes, after the test
        const auto flag = [](bool value) { return value ? "true" : "false"; };
        combo->valueProperty().addListener([=](const auto&, const std::string&, const std::string& next) { say("combo value " + next); });
        combo->showingProperty().addListener([=](const auto&, bool, bool next) { say(std::string("combo showing ") + flag(next)); });
        choice->valueProperty().addListener([=](const auto&, const std::string&, const std::string& next) { say("choice value " + next); });
        choice->showingProperty().addListener([=](const auto&, bool, bool next) { say(std::string("choice showing ") + flag(next)); });
        spinner->getEditor()->textProperty().addListener([=](const auto&, const std::string&, const std::string& next) { say("spinner text " + next); });
        spinner->valueProperty().addListener([=](const auto&, int, int next) { say("spinner value " + std::to_string(next)); });
        date->valueProperty().addListener([=](const auto&, const auto&, const std::chrono::year_month_day& next) { say(std::format("date value {:%F}", next)); });
        date->getEditor()->textProperty().addListener([=](const auto&, const std::string&, const std::string&) { say("date text"); });
        date->showingProperty().addListener([=](const auto&, bool, bool next) { say(std::string("date showing ") + flag(next)); });
        check->selectedProperty().addListener([=](const auto&, bool, bool next) { say(std::string("check selected ") + flag(next)); });
        check->indeterminateProperty().addListener([=](const auto&, bool, bool next) { say(std::string("check indeterminate ") + flag(next)); });
        group->selectedToggleProperty().addListener([=](const auto&, Toggle*, Toggle* next) { say("radio " + (next == nullptr ? std::string("none") : dynamic_cast<RadioButton*>(next)->getText())); });
        slider->valueProperty().addListener([=](const auto&, double, double next) { say(std::format("slider value {:.1f}", next)); });
        toggle->selectedProperty().addListener([=](const auto&, bool, bool next) { say(std::string("toggle selected ") + flag(next)); });
        link->visitedProperty().addListener([=](const auto&, bool, bool next) { say(std::string("link visited ") + flag(next)); });
        link->setOnAction([=] { say("link fired"); });
        titled->expandedProperty().addListener([=](const auto&, bool, bool next) { say(std::string("titled expanded ") + flag(next)); });
        button->setOnAction([=] { say("button fired"); });
        auto box = std::make_shared<VBox>(4, combo, choice, spinner, date, check, r1, r2, r3, slider, toggle, link, titled, button);
        show(box, 300, 520);
        frame();
        scene->focusOwnerProperty().addListener([=, this, alive = std::weak_ptr<int>(life)](const auto&, Node*, Node* next) {
            if (alive.expired()) // the scene goes after the members of the test
                return;
            say("focus " + name(next));
        });
    }
    /// The text of a labeled control, else the name of the class, as the probe writes it; a part of a control
    /// counts as the control.
    std::string name(Node* node) const
    {
        const std::pair<Node*, const char*> known[] = {{combo.get(), "ComboBox"}, {choice.get(), "ChoiceBox"}, {spinner.get(), "Spinner"}, {date.get(), "DatePicker"}, {slider.get(), "Slider"}};
        for (Node* at = node; at != nullptr; at = at->getParent())
        {
            for (const auto& [which, text] : known)
                if (which == at)
                    return text;
            if (const auto* labeled = dynamic_cast<Labeled*>(at); labeled != nullptr && at == node)
                return labeled->getText();
        }
        return node == nullptr ? "null" : "other";
    }
    /// The log of these keys, pressed after the control got the focus.
    std::string keys(Node& control, std::initializer_list<std::pair<KeyCode, bool>> pressed)
    {
        control.requestFocus();
        frame();
        log->clear();
        for (const auto& [code, alt] : pressed)
        {
            *log += "|";
            type(code, {.alt = alt});
            frame();
        }
        return *log;
    }
    static std::pair<KeyCode, bool> k(KeyCode code) { return {code, false}; }
    static std::pair<KeyCode, bool> alt(KeyCode code) { return {code, true}; }

    std::shared_ptr<ComboBox<std::string>> combo;
    std::shared_ptr<ChoiceBox<std::string>> choice;
    std::shared_ptr<Spinner<int>> spinner;
    std::shared_ptr<DatePicker> date;
    std::shared_ptr<CheckBox> check;
    std::shared_ptr<ToggleGroup> group;
    std::shared_ptr<RadioButton> r1, r2, r3;
    std::shared_ptr<Slider> slider;
    std::shared_ptr<ToggleButton> toggle;
    std::shared_ptr<Hyperlink> link;
    std::shared_ptr<TitledPane> titled;
    std::shared_ptr<Button> button;
    std::shared_ptr<std::string> log = std::make_shared<std::string>();
    std::shared_ptr<int> life = std::make_shared<int>(0); ///< the last member, so the first to go
};

TEST_F(Keys, ComboBox)
{
    EXPECT_EQ(keys(*combo, {k(KeyCode::DOWN), k(KeyCode::DOWN), k(KeyCode::UP), k(KeyCode::SPACE), k(KeyCode::DOWN), k(KeyCode::ENTER), k(KeyCode::F4), k(KeyCode::ESCAPE), alt(KeyCode::DOWN),
                             k(KeyCode::DOWN), k(KeyCode::ESCAPE), k(KeyCode::HOME), k(KeyCode::END)}),
              "|combo value one;|combo value two;|combo value one;||combo value two;||combo showing true;|combo showing false;|combo showing true;|combo value three;|combo showing false;||");
}
TEST_F(Keys, ChoiceBox)
{
    EXPECT_EQ(keys(*choice, {k(KeyCode::SPACE), k(KeyCode::DOWN), k(KeyCode::ENTER), k(KeyCode::SPACE), k(KeyCode::UP), k(KeyCode::UP), k(KeyCode::ESCAPE), k(KeyCode::DOWN)}),
              "|choice showing true;||choice showing false;choice value two;|choice showing true;|||choice showing false;|focus Spinner;");
}
TEST_F(Keys, Spinner)
{
    EXPECT_EQ(keys(*spinner, {k(KeyCode::UP), k(KeyCode::UP), k(KeyCode::UP), k(KeyCode::DOWN), k(KeyCode::DIGIT9), k(KeyCode::ENTER), k(KeyCode::DOWN)}),
              "|spinner text 4;spinner value 4;|spinner text 5;spinner value 5;||spinner text 4;spinner value 4;|||spinner text 3;spinner value 3;");
}
TEST_F(Keys, DatePicker)
{
    // The probe could not mark the keys that went to the open calendar; they are Right, Down and Enter. JavaFX tells
    // of the value before the text of the editor.
    EXPECT_EQ(keys(*date, {k(KeyCode::F4), k(KeyCode::RIGHT), k(KeyCode::DOWN), k(KeyCode::ENTER), alt(KeyCode::DOWN), k(KeyCode::ESCAPE), k(KeyCode::DOWN)}),
              "|date showing true;|||date text;date value 2024-03-08;date showing false;|date showing true;|date showing false;|");
}
TEST_F(Keys, CheckBox)
{
    EXPECT_EQ(keys(*check, {k(KeyCode::SPACE), k(KeyCode::SPACE), k(KeyCode::SPACE), k(KeyCode::ENTER), k(KeyCode::DOWN)}),
              "|check indeterminate true;|check selected true;check indeterminate false;|check selected false;|check indeterminate true;|focus r1;");
}
TEST_F(Keys, RadioButtons)
{
    EXPECT_EQ(keys(*r1, {k(KeyCode::DOWN), k(KeyCode::DOWN), k(KeyCode::DOWN), k(KeyCode::UP), k(KeyCode::RIGHT), k(KeyCode::LEFT), k(KeyCode::SPACE)}),
              "|radio r2;focus r2;|radio r3;focus r3;|radio r1;focus r1;|radio r3;focus r3;|radio r1;focus r1;|radio r3;focus r3;|");
}
TEST_F(Keys, Slider)
{
    r3->setSelected(true);
    EXPECT_EQ(keys(*slider, {k(KeyCode::RIGHT), k(KeyCode::RIGHT), k(KeyCode::LEFT), k(KeyCode::UP)}), "|slider value 60.0;|slider value 70.0;|slider value 60.0;|focus r3;");
}
TEST_F(Keys, ButtonsAndPanes)
{
    EXPECT_EQ(keys(*toggle, {k(KeyCode::SPACE), k(KeyCode::ENTER), k(KeyCode::SPACE), k(KeyCode::RIGHT)}), "|toggle selected true;|toggle selected false;|toggle selected true;|");
    EXPECT_EQ(keys(*link, {k(KeyCode::SPACE), k(KeyCode::ENTER)}), "|link visited true;link fired;|link fired;");
    EXPECT_EQ(keys(*titled, {k(KeyCode::SPACE), k(KeyCode::ENTER), k(KeyCode::SPACE), k(KeyCode::LEFT), k(KeyCode::RIGHT)}), "|titled expanded false;||titled expanded true;||");
    EXPECT_EQ(keys(*button, {k(KeyCode::SPACE), k(KeyCode::ENTER)}), "|button fired;|button fired;");
}

#include "CNAUI/scene/control/ListView.hpp"
#include "CNAUI/scene/control/MenuButton.hpp"
#include "CNAUI/scene/control/TabPane.hpp"
#include "CNAUI/scene/control/TextArea.hpp"
#include "CNAUI/scene/control/TextField.hpp"
#include "CNAUI/scene/control/TreeView.hpp"

// The state after each key, from the log of tools/javafx-probes/KeyLab2.java in JavaFX 21 on Linux.
class KeyStates : public cnaui::test::UiTest
{
protected:
    struct Key
    {
        KeyCode code;
        bool shift = false, control = false;
        const char* text = nullptr; ///< what the key writes
    };
    static Key k(KeyCode code) { return {code}; }
    static Key shift(KeyCode code) { return {code, true}; }
    static Key ctrl(KeyCode code) { return {code, false, true}; }
    static Key ctrlShift(KeyCode code) { return {code, true, true}; }
    /// The states after each of the keys, one a line.
    std::string after(Node& control, std::initializer_list<Key> keys, const std::function<std::string()>& state)
    {
        control.requestFocus();
        frame();
        std::string result;
        for (const Key& key : keys)
        {
            if (key.text != nullptr)
                type(std::string(key.text));
            else
                type(key.code, {.shift = key.shift, .control = key.control});
            frame();
            result += state() + "\n";
        }
        return result;
    }
    static std::string text(const TextInputControl& input)
    {
        std::string shown = input.getText();
        std::ranges::replace(shown, '\n', '/');
        std::ranges::replace(shown, '\t', '>');
        return std::format("'{}' {} {}-{}", shown, input.getCaretPosition(), input.getSelection().getStart(), input.getSelection().getEnd());
    }
};

TEST_F(KeyStates, TextField)
{
    auto field = std::make_shared<TextField>("hello world foo");
    show(std::make_shared<VBox>(field), 300, 100);
    field->requestFocus();
    field->positionCaret(0);
    EXPECT_EQ(after(*field,
                    {k(KeyCode::END), k(KeyCode::HOME), ctrl(KeyCode::RIGHT), ctrlShift(KeyCode::RIGHT), k(KeyCode::DELETE), ctrl(KeyCode::RIGHT), ctrl(KeyCode::BACK_SPACE), shift(KeyCode::HOME),
                     k(KeyCode::BACK_SPACE), ctrl(KeyCode::A), Key{KeyCode::X, false, false, "x"}, ctrl(KeyCode::Z), ctrl(KeyCode::Z), ctrl(KeyCode::Y)},
                    [&] { return text(*field); }),
              "'hello world foo' 15 15-15\n"
              "'hello world foo' 0 0-0\n"
              "'hello world foo' 5 5-5\n"
              "'hello world foo' 11 5-11\n"
              "'hello foo' 5 5-5\n"
              "'hello foo' 9 9-9\n"
              "'hello ' 6 6-6\n"
              "'hello ' 0 0-6\n"
              "'' 0 0-0\n"
              "'' 0 0-0\n"
              "'x' 1 1-1\n"
              "'' 0 0-0\n"
              "'hello ' 6 0-6\n"
              "'hello ' 6 0-6\n"); // Ctrl+Y is not redo on Linux
}

TEST_F(KeyStates, TextArea)
{
    auto area = std::make_shared<TextArea>("one two\nthree four\nfive");
    show(std::make_shared<VBox>(area), 300, 200);
    area->requestFocus();
    area->positionCaret(0);
    EXPECT_EQ(after(*area,
                    {k(KeyCode::END), ctrl(KeyCode::END), ctrl(KeyCode::HOME), k(KeyCode::DOWN), shift(KeyCode::DOWN), ctrl(KeyCode::RIGHT), k(KeyCode::ENTER), k(KeyCode::TAB), ctrl(KeyCode::A),
                     k(KeyCode::BACK_SPACE)},
                    [&] { return text(*area); }),
              "'one two/three four/five' 7 7-7\n"
              "'one two/three four/five' 23 23-23\n"
              "'one two/three four/five' 0 0-0\n"
              "'one two/three four/five' 8 8-8\n"
              "'one two/three four/five' 19 8-19\n"
              "'one two/three four/five' 23 23-23\n"
              "'one two/three four/five/' 24 24-24\n"
              "'one two/three four/five/>' 25 25-25\n"
              "'one two/three four/five/>' 25 0-25\n"
              "'' 0 0-0\n");
}

TEST_F(KeyStates, ListWithManySelected)
{
    auto list = std::make_shared<ListView<std::string>>(FXCollections::observableArrayList<std::string>("a", "b", "c", "d", "e"));
    list->getSelectionModel()->setSelectionMode(SelectionMode::MULTIPLE);
    show(std::make_shared<VBox>(list), 300, 200);
    const auto state = [&] {
        std::string selected;
        for (const int index : list->getSelectionModel()->getSelectedIndices())
            selected += std::to_string(index);
        return selected + " at " + std::to_string(list->getFocusModel()->getFocusedIndex());
    };
    EXPECT_EQ(after(*list,
                    {k(KeyCode::DOWN), k(KeyCode::DOWN), shift(KeyCode::DOWN), ctrl(KeyCode::DOWN), ctrl(KeyCode::DOWN), k(KeyCode::SPACE), ctrl(KeyCode::A), k(KeyCode::HOME), shift(KeyCode::END),
                     ctrl(KeyCode::SPACE), k(KeyCode::UP)},
                    state),
              "1 at 1\n2 at 2\n23 at 3\n23 at 4\n23 at 4\n234 at 4\n01234 at 4\n0 at 0\n01234 at 4\n0123 at 4\n3 at 3\n");
}

TEST_F(KeyStates, TreeWithNothingSelected)
{
    using Item = TreeItem<std::string>;
    auto root = std::make_shared<Item>("root"), a = std::make_shared<Item>("a");
    a->getChildren().add(std::make_shared<Item>("a1"));
    root->getChildren().addAll(a, std::make_shared<Item>("b"));
    auto tree = std::make_shared<TreeView<std::string>>(root);
    show(std::make_shared<VBox>(tree), 300, 200);
    const auto state = [&] { return std::to_string(tree->getSelectionModel()->getSelectedIndex()) + " of " + std::to_string(tree->getExpandedItemCount()); };
    // Without a selected row the keys that open and close do nothing. (End, which does nothing in JavaFX while the
    // only row is not selected, selects that row here and is left out.)
    EXPECT_EQ(after(*tree, {k(KeyCode::RIGHT), k(KeyCode::RIGHT), k(KeyCode::DOWN), k(KeyCode::LEFT), k(KeyCode::HOME), k(KeyCode::RIGHT), k(KeyCode::RIGHT)}, state),
              "-1 of 1\n-1 of 1\n-1 of 1\n-1 of 1\n0 of 1\n0 of 3\n1 of 3\n");
}

TEST_F(KeyStates, Tabs)
{
    auto tabs = std::make_shared<TabPane>(std::make_shared<Tab>("one", std::make_shared<Label>("1")), std::make_shared<Tab>("two", std::make_shared<Label>("2")),
                                          std::make_shared<Tab>("three", std::make_shared<Label>("3")));
    show(std::make_shared<VBox>(tabs), 300, 200);
    const auto state = [&] { return std::to_string(tabs->getSelectionModel()->getSelectedIndex()); };
    EXPECT_EQ(after(*tabs,
                    {k(KeyCode::RIGHT), k(KeyCode::RIGHT), k(KeyCode::RIGHT), k(KeyCode::LEFT), ctrl(KeyCode::TAB), ctrlShift(KeyCode::TAB), ctrl(KeyCode::PAGE_DOWN), ctrl(KeyCode::PAGE_UP), k(KeyCode::END),
                     k(KeyCode::HOME), k(KeyCode::DOWN)},
                    state),
              "1\n2\n0\n2\n0\n2\n0\n2\n2\n0\n1\n");
}

TEST_F(KeyStates, MenuButton)
{
    auto menu = std::make_shared<MenuButton>("menu");
    auto first = std::make_shared<MenuItem>("first"), second = std::make_shared<MenuItem>("second");
    menu->getItems().addAll(first, second);
    std::string fired;
    first->setOnAction([&] { fired += "first "; });
    second->setOnAction([&] { fired += "second "; });
    show(std::make_shared<VBox>(menu), 300, 200);
    const auto state = [&] { return std::string(menu->isShowing() ? "open " : "closed ") + std::exchange(fired, std::string()); };
    EXPECT_EQ(after(*menu, {k(KeyCode::SPACE), k(KeyCode::DOWN), k(KeyCode::ENTER), k(KeyCode::ENTER), k(KeyCode::DOWN), k(KeyCode::ESCAPE), k(KeyCode::DOWN), k(KeyCode::UP)}, state),
              "open \nopen \nclosed first \nopen \nopen \nclosed \nopen \nopen \n");
}

#include "CNAUI/scene/control/TableView.hpp"

// What the mouse does, from the log of tools/javafx-probes/MouseLab.java, where a robot clicked in JavaFX 21.
class MouseStates : public cnaui::test::UiTest
{
protected:
    /// The cell of a row, of whatever kind.
    static std::shared_ptr<Node> row(Node& view, const char* selector, int index)
    {
        for (const auto& node : view.lookupAll(selector))
            if (const auto* cell = dynamic_cast<CellBase*>(node.get()); cell != nullptr && cell->getIndex() == index && node->isVisible())
                return node;
        ADD_FAILURE() << selector << " " << index;
        return nullptr;
    }
};

TEST_F(MouseStates, ListWithManySelected)
{
    auto list = std::make_shared<ListView<std::string>>(FXCollections::observableArrayList<std::string>("a", "b", "c", "d", "e"));
    list->getSelectionModel()->setSelectionMode(SelectionMode::MULTIPLE);
    list->setPrefHeight(150);
    show(std::make_shared<VBox>(list), 300, 200);
    frame();
    const auto state = [&] {
        std::string selected;
        for (const int index : list->getSelectionModel()->getSelectedIndices())
            selected += std::to_string(index);
        return selected + " at " + std::to_string(list->getFocusModel()->getFocusedIndex());
    };
    const auto at = [&](int index, bool shift = false, bool control = false) {
        click(*row(*list, ".list-cell", index), MouseButton::PRIMARY, {.shift = shift, .control = control});
        frame();
        return state();
    };
    EXPECT_EQ(at(1), "1 at 1");
    EXPECT_EQ(at(3, false, true), "13 at 3");
    EXPECT_EQ(at(4, true), "34 at 4"); // from the row that was clicked last
    EXPECT_EQ(at(3, false, true), "4 at 3");
    EXPECT_EQ(at(0), "0 at 0");
    const auto bounds = list->localToScene(list->getBoundsInLocal());
    click(Point2D(bounds.getMinX() + bounds.getWidth() / 2, bounds.getMinY() + bounds.getHeight() * 0.95)); // below the rows
    EXPECT_EQ(state(), "0 at 0");
}

TEST_F(MouseStates, TableSortedByItsHeaders)
{
    struct Row
    {
        std::string name, group;
    };
    using RowPtr = std::shared_ptr<Row>;
    auto table = std::make_shared<TableView<RowPtr>>(FXCollections::observableArrayList<RowPtr>(std::make_shared<Row>("b", "1"), std::make_shared<Row>("a", "2"), std::make_shared<Row>("c", "1")));
    auto name = std::make_shared<TableColumn<RowPtr, std::string>>("name"), group = std::make_shared<TableColumn<RowPtr, std::string>>("group");
    name->setCellValueFactory([](auto& data) { return data.getValue()->name; });
    group->setCellValueFactory([](auto& data) { return data.getValue()->group; });
    table->getColumns().addAll(name, group);
    table->setPrefHeight(130);
    show(std::make_shared<VBox>(table), 300, 200);
    frame();
    const auto state = [&] {
        std::string text;
        for (const auto& item : table->getItems())
            text += item->name;
        text += " selected " + std::to_string(table->getSelectionModel()->getSelectedIndex()) + " by";
        for (const auto& column : table->getSortOrder())
            text += " " + column->getText() + (column->getSortType() == TableColumn<RowPtr, std::string>::SortType::ASCENDING ? " up" : " down");
        return text;
    };
    const auto header = [&](const std::string& title, bool shift = false) {
        for (const auto& node : table->lookupAll(".column-header"))
            if (const auto label = std::dynamic_pointer_cast<Labeled>(node->lookup(".label")); label && label->getText() == title)
            {
                click(*node, MouseButton::PRIMARY, {.shift = shift});
                frame();
                return state();
            }
        return std::string("no header ") + title;
    };
    click(*row(*table, ".table-row-cell", 1));
    EXPECT_EQ(state(), "bac selected 1 by");
    EXPECT_EQ(header("name"), "abc selected 0 by name up"); // the selection goes with its item
    EXPECT_EQ(header("name"), "cba selected 2 by name down");
    EXPECT_EQ(header("group", true), "cba selected 2 by name down group up");
    EXPECT_EQ(header("name"), "abc selected 0 by name up");
    EXPECT_EQ(header("group"), "bca selected 2 by group up");
}

TEST_F(MouseStates, Tree)
{
    using Item = TreeItem<std::string>;
    auto root = std::make_shared<Item>("root"), a = std::make_shared<Item>("a");
    a->getChildren().add(std::make_shared<Item>("a1"));
    root->getChildren().addAll(a, std::make_shared<Item>("b"));
    auto tree = std::make_shared<TreeView<std::string>>(root);
    tree->setPrefHeight(120);
    show(std::make_shared<VBox>(tree), 300, 200);
    frame();
    const auto state = [&] { return std::to_string(tree->getSelectionModel()->getSelectedIndex()) + " of " + std::to_string(tree->getExpandedItemCount()); };
    const auto arrow = [&](int index) {
        const auto arrowNode = row(*tree, ".tree-cell", index)->lookup(".tree-disclosure-node");
        if (!arrowNode)
            return std::string("no arrow");
        click(*arrowNode);
        frame();
        return state();
    };
    const auto at = [&](int index, int clicks = 1) {
        const auto cell = row(*tree, ".tree-cell", index);
        const auto bounds = cell->localToScene(cell->getBoundsInLocal());
        for (int i = 0; i < clicks; ++i)
            click(Point2D(bounds.getMinX() + bounds.getWidth() / 2, bounds.getMinY() + bounds.getHeight() / 2));
        frame();
        return state();
    };
    EXPECT_EQ(arrow(0), "-1 of 3"); // opens without selecting
    EXPECT_EQ(at(1), "1 of 3");
    EXPECT_EQ(at(1, 2), "1 of 4"); // a double click opens
    EXPECT_EQ(at(3), "3 of 4");
    EXPECT_EQ(arrow(1), "2 of 3"); // the selection stays with b
}

// Enter and Escape with a default and a cancel button, from the log of KeyLab3.java in JavaFX 21.
TEST_F(KeyStates, DefaultAndCancelButtons)
{
    std::string log;
    auto field = std::make_shared<TextField>("text"), plain = std::make_shared<TextField>("plain");
    field->setOnAction([&] { log += "field action;"; });
    auto area = std::make_shared<TextArea>("area");
    auto ok = std::make_shared<Button>("OK"), cancel = std::make_shared<Button>("Cancel"), other = std::make_shared<Button>("_Other");
    ok->setDefaultButton(true);
    cancel->setCancelButton(true);
    ok->setOnAction([&] { log += "ok fired;"; });
    cancel->setOnAction([&] { log += "cancel fired;"; });
    other->setOnAction([&] { log += "other fired;"; });
    show(std::make_shared<VBox>(4, field, plain, area, ok, cancel, other), 300, 320);
    const auto keys = [&](Node& control, std::initializer_list<Key> pressed) {
        control.requestFocus();
        frame();
        log.clear();
        for (const Key& key : pressed)
        {
            log += "|";
            type(key.code, {.shift = key.shift, .control = key.control, .alt = key.text != nullptr});
            frame();
        }
        return log;
    };
    EXPECT_EQ(keys(*field, {k(KeyCode::ENTER), k(KeyCode::ESCAPE)}), "|field action;|cancel fired;"); // a field with a handler keeps Enter
    EXPECT_EQ(keys(*plain, {k(KeyCode::ENTER), k(KeyCode::ESCAPE)}), "|ok fired;|cancel fired;");
    EXPECT_EQ(keys(*area, {k(KeyCode::ENTER), k(KeyCode::ESCAPE), ctrl(KeyCode::ENTER)}), "||cancel fired;|");
    EXPECT_EQ(area->getText(), "\narea"); // Enter was a new line
    EXPECT_EQ(keys(*other, {k(KeyCode::ENTER), k(KeyCode::ESCAPE), k(KeyCode::SPACE), Key{KeyCode::O, false, false, "alt"}}), "|other fired;|cancel fired;|other fired;|other fired;");
}

// The keyboard in a table whose rows or cells are selected, from the log of KeyLab4.java in JavaFX 21.
namespace
{
    struct Line
    {
        cnaui::beans::property::SimpleStringProperty a, b, c;
        Line(std::string x, std::string y, std::string z) : a(std::move(x)), b(std::move(y)), c(std::move(z)) {}
    };
    using LinePtr = std::shared_ptr<Line>;
    std::shared_ptr<TableView<LinePtr>> lines(bool cells, bool multiple)
    {
        auto table = std::make_shared<TableView<LinePtr>>(
            FXCollections::observableArrayList<LinePtr>(std::make_shared<Line>("a0", "b0", "c0"), std::make_shared<Line>("a1", "b1", "c1"), std::make_shared<Line>("a2", "b2", "c2"),
                                                        std::make_shared<Line>("a3", "b3", "c3")));
        auto a = std::make_shared<TableColumn<LinePtr, std::string>>("A"), b = std::make_shared<TableColumn<LinePtr, std::string>>("B"), c = std::make_shared<TableColumn<LinePtr, std::string>>("C");
        a->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->a; });
        b->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->b; });
        c->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->c; });
        table->getColumns().addAll(a, b, c);
        table->getSelectionModel()->setCellSelectionEnabled(cells);
        table->getSelectionModel()->setSelectionMode(multiple ? SelectionMode::MULTIPLE : SelectionMode::SINGLE);
        table->setPrefHeight(150);
        return table;
    }
    std::string tableState(TableView<LinePtr>& table)
    {
        std::string text;
        for (const auto& p : table.getSelectionModel()->getSelectedCells())
            text += std::to_string(p.getRow()) + (p.getTableColumn() ? p.getTableColumn()->getText() : std::string()) + " ";
        if (!text.empty())
            text.pop_back();
        const auto f = table.getFocusModel()->getFocusedCell();
        text += " at " + std::to_string(f.getRow()) + (f.getTableColumn() ? f.getTableColumn()->getText() : std::string());
        if (const auto editing = table.getEditingCell(); editing.getRow() >= 0)
            text += " editing " + std::to_string(editing.getRow()) + editing.getTableColumn()->getText();
        return text;
    }
}

TEST_F(KeyStates, TableRows)
{
    auto table = lines(false, true);
    show(std::make_shared<VBox>(table), 300, 200);
    EXPECT_EQ(after(*table,
                    {k(KeyCode::DOWN), k(KeyCode::DOWN), shift(KeyCode::DOWN), ctrl(KeyCode::DOWN), k(KeyCode::SPACE), ctrl(KeyCode::A), k(KeyCode::HOME), shift(KeyCode::END), k(KeyCode::UP), k(KeyCode::RIGHT),
                     k(KeyCode::LEFT), k(KeyCode::PAGE_DOWN), k(KeyCode::PAGE_UP), k(KeyCode::END), ctrl(KeyCode::UP), ctrl(KeyCode::SPACE)},
                    [&] { return tableState(*table); }),
              "1 at 1\n2 at 2\n2 3 at 3\n2 3 at 3\n2 3 at 3\n0 1 2 3 at 3\n0 at 0\n0 1 2 3 at 3\n2 at 2\n2 at 2\n2 at 2\n3 at 3\n0 at 0\n3 at 3\n3 at 2\n2 3 at 2\n");
}

// Cells: not as in JavaFX. There no cell has the focus at first and the first Down selects all cells of the first row,
// and Shift with an arrow key switches the cells along the way on and off (0B 1B, then 0B 1B 1C, then 0B 0C 1B 1C,
// then 0C 1B 1C). Here the first cell has the focus and Shift selects the rectangle between where it began and where
// the focus is.
TEST_F(KeyStates, TableCells)
{
    auto table = lines(true, true);
    show(std::make_shared<VBox>(table), 300, 200);
    EXPECT_EQ(after(*table,
                    {k(KeyCode::DOWN), k(KeyCode::RIGHT), k(KeyCode::RIGHT), k(KeyCode::RIGHT), k(KeyCode::LEFT), shift(KeyCode::DOWN), shift(KeyCode::RIGHT), ctrl(KeyCode::RIGHT), ctrl(KeyCode::SPACE),
                     k(KeyCode::HOME), k(KeyCode::END)},
                    [&] { return tableState(*table); }),
              "1A at 1A\n1B at 1B\n1C at 1C\n1C at 1C\n1B at 1B\n1B 2B at 2B\n1B 1C 2B 2C at 2C\n1B 1C 2B 2C at 2C\n1B 1C 2B at 2C\n0C at 0C\n3C at 3C\n");
}

#include "CNAUI/scene/control/ScrollBar.hpp"
#include "CNAUI/scene/control/ScrollPane.hpp"
#include "CNAUI/scene/layout/Pane.hpp"

// How far the wheel, keys and clicks scroll, as measured in JavaFX 21 (tools/javafx-probes/ScrollLab.java): a pane
// of 200 by 100 with a content of 400 by 300, whose viewport is 184 by 84 there.
TEST_F(KeyStates, ScrollingLikeJavaFX)
{
    auto content = std::make_shared<Region>();
    content->setPrefSize(400, 300);
    auto pane = std::make_shared<ScrollPane>(content);
    pane->setPrefSize(200, 100);
    pane->setMinSize(200, 100);
    pane->setMaxSize(200, 100);
    pane->relocate(10, 10);
    auto bar = std::make_shared<ScrollBar>();
    bar->setMax(100);
    bar->setPrefWidth(200);
    bar->relocate(10, 130);
    auto root = std::make_shared<Pane>(pane, bar);
    show(root, 300, 200);
    frame();
    const auto viewport = pane->getViewportBounds();
    const double across = viewport.getWidth() / 400, down = viewport.getHeight() / 300; // the share that is seen
    const double rangeY = 300 - viewport.getHeight();
    const auto state = [&] { return std::format("h {:.3f} v {:.3f}", pane->getHvalue(), pane->getVvalue()); };
    const auto expected = [](double h, double v) { return std::format("h {:.3f} v {:.3f}", h, v); };
    const auto middle = [](const Node& node, double fx, double fy) {
        const auto b = node.localToScreen(node.getBoundsInLocal());
        return Point2D(b.getMinX() + b.getWidth() * fx, b.getMinY() + b.getHeight() * fy);
    };
    const auto wheel = [&](const Node& node, int notches) {
        host.mouseMoved(middle(node, 0.5, 0.5));
        host.scrolled(middle(node, 0.5, 0.5), 0, -40.0 * notches);
        frame();
    };
    // A notch of the wheel is 40 units of the content.
    wheel(*pane, 1);
    EXPECT_EQ(state(), expected(0, 40 / rangeY));
    wheel(*pane, 3);
    EXPECT_EQ(state(), expected(0, 160 / rangeY));
    wheel(*pane, -1);
    EXPECT_EQ(state(), expected(0, 120 / rangeY));
    wheel(*pane, -10);
    EXPECT_EQ(state(), expected(0, 0));
    // An arrow key moves by a tenth of the share that is seen. Page Down and the space bar move by nine tenths here; in
    // JavaFX they do no more than Down (0.084 and 0.112 after the keys below).
    pane->requestFocus();
    double h = 0, v = 0;
    const auto key = [&](KeyCode code) {
        type(code);
        return state();
    };
    EXPECT_EQ(key(KeyCode::DOWN), expected(h, v += 0.1 * down));
    EXPECT_EQ(key(KeyCode::DOWN), expected(h, v += 0.1 * down));
    EXPECT_EQ(key(KeyCode::RIGHT), expected(h += 0.1 * across, v));
    EXPECT_EQ(key(KeyCode::PAGE_DOWN), expected(h, v += 0.9 * down));
    EXPECT_EQ(key(KeyCode::SPACE), expected(h, v += 0.9 * down));
    EXPECT_EQ(key(KeyCode::END), expected(h = 1, v = 1));
    EXPECT_EQ(key(KeyCode::UP), expected(h, v -= 0.1 * down));
    EXPECT_EQ(key(KeyCode::LEFT), expected(h -= 0.1 * across, v));
    EXPECT_EQ(key(KeyCode::PAGE_UP), expected(h, v -= 0.9 * down));
    EXPECT_EQ(key(KeyCode::HOME), expected(0, 0));
    // A click on the track moves by nine tenths of what is seen, one on an arrow by a tenth.
    std::shared_ptr<Node> vertical;
    for (const auto& node : pane->lookupAll(".scroll-bar"))
        if (const auto* found = dynamic_cast<ScrollBar*>(node.get()); found != nullptr && found->getOrientation() == cnaui::geometry::Orientation::VERTICAL)
            vertical = node;
    ASSERT_TRUE(vertical);
    click(middle(*vertical, 0.5, 0.8));
    EXPECT_EQ(state(), expected(0, 0.9 * down));
    ASSERT_TRUE(vertical->lookup(".increment-button"));
    click(middle(*vertical->lookup(".increment-button"), 0.5, 0.5));
    EXPECT_EQ(state(), expected(0, 0.9 * down + 0.1 * down));
    // A scroll bar of its own: a block for the track, a unit for an arrow and for the wheel.
    click(middle(*bar, 0.75, 0.5));
    EXPECT_EQ(bar->getValue(), 10);
    click(middle(*bar->lookup(".increment-button"), 0.5, 0.5));
    EXPECT_EQ(bar->getValue(), 11);
    click(middle(*bar->lookup(".decrement-button"), 0.5, 0.5));
    EXPECT_EQ(bar->getValue(), 10);
    wheel(*bar, 1);
    EXPECT_EQ(bar->getValue(), 11);
    EXPECT_EQ(viewport.getWidth(), 184);
    EXPECT_EQ(viewport.getHeight(), 84);
}

// JavaFX 21 on Linux, tools/javafx-probes/KeyTextLab.java (keytext-fx.txt), found with KeyPressedReleased of Learn JavaFX
// 17: the text of a key that is pressed or released is the character that it makes, not the name of the key.
TEST(KeyText, LikeJavaFX)
{
    using cnaui::scene::input::KeyCode;
    using cnaui::scene::input::Modifiers;
    const auto text = [](KeyCode code, Modifiers modifiers = {}) {
        std::string out;
        for (const char c : cnaui::detail::keyText(code, modifiers))
            out += static_cast<unsigned char>(c) < 32 || c == 127 ? std::format("\\u{:04x}", static_cast<int>(static_cast<unsigned char>(c))) : std::string(1, c);
        return "\"" + out + "\"";
    };
    const Modifiers shift{.shift = true}, control{.control = true}, alt{.alt = true};
    std::string seen;
    for (const auto& [name, value] : std::vector<std::pair<std::string, std::string>>{
             {"A", text(KeyCode::A)},
             {"Shift", text(KeyCode::SHIFT, shift)},
             {"Shift+A", text(KeyCode::A, shift)},
             {"1", text(KeyCode::DIGIT1)},
             {"Shift+1", text(KeyCode::DIGIT1, shift)},
             {"Space", text(KeyCode::SPACE)},
             {"Enter", text(KeyCode::ENTER)},
             {"Tab", text(KeyCode::TAB)},
             {"Backspace", text(KeyCode::BACK_SPACE)},
             {"Esc", text(KeyCode::ESCAPE)},
             {"Delete", text(KeyCode::DELETE)},
             {"F1", text(KeyCode::F1)},
             {"Home", text(KeyCode::HOME)},
             {"Left", text(KeyCode::LEFT)},
             {"Ctrl", text(KeyCode::CONTROL, control)},
             {"Ctrl+A", text(KeyCode::A, control)},
             {"Alt+A", text(KeyCode::A, alt)},
             {"Minus", text(KeyCode::MINUS)},
             {"Shift+Minus", text(KeyCode::MINUS, shift)},
             {"Slash", text(KeyCode::SLASH)},
             {"Semicolon", text(KeyCode::SEMICOLON)},
         })
        seen += name + " " + value + "\n";
    // keytext-fx.txt, the text of each KEY_PRESSED
    EXPECT_EQ(seen, R"(A "a"
Shift ""
Shift+A "A"
1 "1"
Shift+1 "!"
Space " "
Enter ""
Tab "\u0009"
Backspace "\u0008"
Esc "\u001b"
Delete "\u007f"
F1 ""
Home ""
Left ""
Ctrl ""
Ctrl+A "\u0001"
Alt+A "a"
Minus "-"
Shift+Minus "_"
Slash "/"
Semicolon ";"
)");
}

// The events that the scene makes carry that text.
TEST_F(Keys, EventsCarryTheTextOfTheKeyLikeJavaFX)
{
    auto field = std::make_shared<TextField>();
    show(field, 200, 40);
    field->requestFocus();
    std::string seen;
    using cnaui::scene::input::KeyEvent;
    field->addEventFilter(KeyEvent::ANY, [&](KeyEvent& e) { seen += std::string(e.getEventType().getName()) + " " + e.getText() + "|"; });
    type(KeyCode::A, {.shift = true});
    type(KeyCode::SHIFT);
    EXPECT_EQ(seen, "KEY_PRESSED A|KEY_RELEASED A|KEY_PRESSED |KEY_RELEASED |");
}

#include "CNAUI/scene/control/ToolBar.hpp"
#include "CNAUI/scene/layout/HBox.hpp"

// Where Tab and Shift+Tab take the focus through many kinds of nodes, as tools/javafx-probes/TraversalLab.java finds in
// JavaFX 21: disabled, invisible and untraversable nodes and labels are passed, a group of radio buttons is one stop (its
// selected button), the content of a closed titled pane is passed, an editable combo box and spinner are one stop each.
TEST_F(Keys, TraversalLikeJavaFX)
{
    using cnaui::scene::layout::HBox;
    const auto id = []<typename T>(std::shared_ptr<T> node, const char* name) {
        node->setId(name);
        return node;
    };
    auto disabled = id(std::make_shared<Button>("disabled"), "disabled");
    disabled->setDisable(true);
    auto hidden = id(std::make_shared<Button>("hidden"), "hidden");
    hidden->setVisible(false);
    auto skipped = id(std::make_shared<Button>("skipped"), "skipped");
    skipped->setFocusTraversable(false);
    auto radios = std::make_shared<ToggleGroup>();
    auto radio1 = id(std::make_shared<RadioButton>("r1"), "r1"), radio2 = id(std::make_shared<RadioButton>("r2"), "r2"), radio3 = id(std::make_shared<RadioButton>("r3"), "r3");
    for (const auto& r : {radio1, radio2, radio3})
        r->setToggleGroup(radios);
    radio2->setSelected(true);
    auto tabs = id(std::make_shared<TabPane>(std::make_shared<Tab>("a", id(std::make_shared<TextField>("in a"), "inTabA")), std::make_shared<Tab>("b", id(std::make_shared<TextField>("in b"), "inTabB"))), "tabs");
    tabs->setPrefHeight(80);
    auto scroll = id(std::make_shared<ScrollPane>(id(std::make_shared<Button>("in scroll"), "inScroll")), "scroll");
    scroll->setPrefHeight(50);
    auto open = id(std::make_shared<TitledPane>("open", id(std::make_shared<Button>("in open"), "inOpen")), "open");
    auto closed = id(std::make_shared<TitledPane>("closed", id(std::make_shared<Button>("in closed"), "inClosed")), "closed");
    closed->setExpanded(false);
    auto editable = id(std::make_shared<ComboBox<std::string>>(cnaui::collections::FXCollections::observableArrayList<std::string>("x")), "combo");
    editable->setEditable(true);
    auto numbers = id(std::make_shared<Spinner<int>>(0, 9, 1), "spinner");
    numbers->setEditable(true);
    auto list = id(std::make_shared<ListView<std::string>>(cnaui::collections::FXCollections::observableArrayList<std::string>("one")), "list");
    list->setPrefHeight(50);
    auto bar = id(std::make_shared<ToolBar>(id(std::make_shared<Button>("t1"), "t1"), id(std::make_shared<Button>("t2"), "t2")), "bar");
    auto first = id(std::make_shared<TextField>("first"), "first");
    auto root = std::make_shared<VBox>(first, std::make_shared<HBox>(disabled, id(std::make_shared<Button>("b"), "b"), hidden, skipped, id(std::make_shared<Label>("label"), "label")),
                                       std::make_shared<HBox>(radio1, radio2, radio3), tabs, scroll, open, closed, std::make_shared<HBox>(editable, numbers), list, bar,
                                       id(std::make_shared<Hyperlink>("link"), "link"), id(std::make_shared<Slider>(), "slider"));
    show(root, 500, 700);
    first->requestFocus();
    frame();
    const auto owner = [this] {
        for (Node* at = scene->getFocusOwner(); at != nullptr; at = at->getParent())
            if (!at->getId().empty())
                return at->getId() + (at == scene->getFocusOwner() ? "" : " (inside)");
        return std::string("null");
    };
    std::string forward, back;
    for (int i = 0; i < 22; ++i)
    {
        type(KeyCode::TAB);
        forward += (forward.empty() ? "" : ", ") + owner();
    }
    for (int i = 0; i < 22; ++i)
    {
        type(KeyCode::TAB, {.shift = true});
        back += (back.empty() ? "" : ", ") + owner();
    }
    // As in JavaFX, but the editor of an editable combo box or spinner has the focus where JavaFX gives it to the control
    // (differences.md, Editors): JavaFX's lines say "combo" and "spinner" for "combo (inside)" and "spinner (inside)".
    EXPECT_EQ("Tab: " + forward, "Tab: b, r2, tabs, inTabA, inScroll, open, inOpen, closed, combo (inside), spinner (inside), list, t1, t2, link, slider, first, b, r2, tabs, inTabA, inScroll, open");
    EXPECT_EQ("Shift+Tab: " + back, "Shift+Tab: inScroll, inTabA, tabs, r2, b, first, slider, link, t2, t1, list, spinner (inside), combo (inside), closed, inOpen, open, inScroll, inTabA, tabs, r2, b, first");
}

#include "CNAUI/scene/layout/GridPane.hpp"

// Where the arrow keys take the focus, and the selection of a group of radio or toggle buttons, as
// tools/javafx-probes/ArrowLab.java finds in JavaFX 21: in a group they move round and select; between buttons they go the way
// of the arrow; in a tool bar they stop at its end.
TEST_F(Keys, ArrowsLikeJavaFX)
{
    const auto id = []<typename T>(std::shared_ptr<T> node, const char* name) {
        node->setId(name);
        return node;
    };
    auto radios = std::make_shared<ToggleGroup>(), toggles = std::make_shared<ToggleGroup>();
    auto radio1 = id(std::make_shared<RadioButton>("r1"), "r1"), radio2 = id(std::make_shared<RadioButton>("r2"), "r2"), radio3 = id(std::make_shared<RadioButton>("r3"), "r3");
    for (const auto& r : {radio1, radio2, radio3})
        r->setToggleGroup(radios);
    radio2->setSelected(true);
    auto toggle1 = id(std::make_shared<ToggleButton>("t1"), "t1"), toggle2 = id(std::make_shared<ToggleButton>("t2"), "t2"), toggle3 = id(std::make_shared<ToggleButton>("t3"), "t3");
    for (const auto& t : {toggle1, toggle2, toggle3})
        t->setToggleGroup(toggles);
    auto grid = std::make_shared<cnaui::scene::layout::GridPane>();
    grid->add(id(std::make_shared<Button>("g00"), "g00"), 0, 0);
    grid->add(id(std::make_shared<Button>("g10"), "g10"), 1, 0);
    grid->add(id(std::make_shared<Button>("g01"), "g01"), 0, 1);
    grid->add(id(std::make_shared<Button>("g11"), "g11"), 1, 1);
    auto bar = std::make_shared<ToolBar>(id(std::make_shared<Button>("b1"), "b1"), id(std::make_shared<Button>("b2"), "b2"));
    auto column = std::make_shared<ToolBar>(id(std::make_shared<Button>("v1"), "v1"), id(std::make_shared<Button>("v2"), "v2"));
    column->setOrientation(cnaui::geometry::Orientation::VERTICAL);
    auto root = std::make_shared<VBox>(10, std::make_shared<cnaui::scene::layout::HBox>(radio1, radio2, radio3), std::make_shared<cnaui::scene::layout::HBox>(toggle1, toggle2, toggle3), grid, bar,
                                       std::make_shared<cnaui::scene::layout::HBox>(10, column, id(std::make_shared<CheckBox>("check"), "check")));
    show(root, 400, 400);
    const std::vector<std::vector<std::string>> runs = {{"r2", "RIGHT", "RIGHT", "RIGHT", "LEFT", "DOWN", "UP", "UP"},
                                                        {"t1", "RIGHT", "RIGHT", "RIGHT", "LEFT", "DOWN"},
                                                        {"g00", "RIGHT", "DOWN", "LEFT", "UP", "UP"},
                                                        {"b1", "RIGHT", "RIGHT", "LEFT", "DOWN"},
                                                        {"b2", "DOWN"},
                                                        {"b2", "UP"},
                                                        {"b1", "UP"},
                                                        {"b1", "LEFT"},
                                                        {"v1", "DOWN", "DOWN", "UP", "RIGHT", "RIGHT"},
                                                        {"v2", "LEFT"}};
    std::string journal;
    for (const auto& run : runs)
    {
        journal += run[0] + ":";
        scene->lookup("#" + run[0])->requestFocus();
        frame();
        for (std::size_t i = 1; i < run.size(); ++i)
        {
            type(run[i] == "RIGHT" ? KeyCode::RIGHT : run[i] == "LEFT" ? KeyCode::LEFT : run[i] == "UP" ? KeyCode::UP : KeyCode::DOWN);
            const auto owner = scene->getFocusOwner();
            journal += " " + run[i] + " -> " + (owner ? owner->getId() : std::string("null"));
            if (const auto* asToggle = dynamic_cast<const Toggle*>(owner); asToggle != nullptr && asToggle->getToggleGroup())
            {
                const auto* selected = dynamic_cast<const Node*>(asToggle->getToggleGroup()->getSelectedToggle());
                journal += " (selected " + (selected ? selected->getId() : std::string("none")) + ")";
            }
            journal += ";";
        }
        journal += "\n";
    }
    EXPECT_EQ(journal, R"(r2: RIGHT -> r3 (selected r3); RIGHT -> r1 (selected r1); RIGHT -> r2 (selected r2); LEFT -> r1 (selected r1); DOWN -> r2 (selected r2); UP -> r1 (selected r1); UP -> r3 (selected r3);
t1: RIGHT -> t2 (selected t2); RIGHT -> t3 (selected t3); RIGHT -> t1 (selected t1); LEFT -> t3 (selected t3); DOWN -> t1 (selected t1);
g00: RIGHT -> g10; DOWN -> g11; LEFT -> g01; UP -> g00; UP -> t1 (selected t1);
b1: RIGHT -> b2; RIGHT -> b2; LEFT -> b1; DOWN -> b2;
b2: DOWN -> check;
b2: UP -> b1;
b1: UP -> g11;
b1: LEFT -> b1;
v1: DOWN -> v2; DOWN -> v2; UP -> v1; RIGHT -> v2; RIGHT -> check;
v2: LEFT -> v1;
)");
}
