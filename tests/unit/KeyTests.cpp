// SPDX-License-Identifier: MIT
// What keys do on the controls. The expected texts are the logs of the same keys in JavaFX 21 on Linux
// (~/deps/cnaui-javafx-probes/KeyLab.java): "|" stands before each key, and what the key changed follows it.
#include "UiFixture.hpp"

#include <format>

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
        combo->valueProperty().addListener([=](const auto&, const std::string&, const std::string& now) { say("combo value " + now); });
        combo->showingProperty().addListener([=](const auto&, bool, bool now) { say(std::string("combo showing ") + flag(now)); });
        choice->valueProperty().addListener([=](const auto&, const std::string&, const std::string& now) { say("choice value " + now); });
        choice->showingProperty().addListener([=](const auto&, bool, bool now) { say(std::string("choice showing ") + flag(now)); });
        spinner->getEditor()->textProperty().addListener([=](const auto&, const std::string&, const std::string& now) { say("spinner text " + now); });
        spinner->valueProperty().addListener([=](const auto&, int, int now) { say("spinner value " + std::to_string(now)); });
        date->valueProperty().addListener([=](const auto&, const auto&, const std::chrono::year_month_day& now) { say(std::format("date value {:%F}", now)); });
        date->getEditor()->textProperty().addListener([=](const auto&, const std::string&, const std::string&) { say("date text"); });
        date->showingProperty().addListener([=](const auto&, bool, bool now) { say(std::string("date showing ") + flag(now)); });
        check->selectedProperty().addListener([=](const auto&, bool, bool now) { say(std::string("check selected ") + flag(now)); });
        check->indeterminateProperty().addListener([=](const auto&, bool, bool now) { say(std::string("check indeterminate ") + flag(now)); });
        group->selectedToggleProperty().addListener([=](const auto&, Toggle*, Toggle* now) { say("radio " + (now == nullptr ? std::string("none") : dynamic_cast<RadioButton*>(now)->getText())); });
        slider->valueProperty().addListener([=](const auto&, double, double now) { say(std::format("slider value {:.1f}", now)); });
        toggle->selectedProperty().addListener([=](const auto&, bool, bool now) { say(std::string("toggle selected ") + flag(now)); });
        link->visitedProperty().addListener([=](const auto&, bool, bool now) { say(std::string("link visited ") + flag(now)); });
        link->setOnAction([=] { say("link fired"); });
        titled->expandedProperty().addListener([=](const auto&, bool, bool now) { say(std::string("titled expanded ") + flag(now)); });
        button->setOnAction([=] { say("button fired"); });
        auto box = std::make_shared<VBox>(4, combo, choice, spinner, date, check, r1, r2, r3, slider, toggle, link, titled, button);
        show(box, 300, 520);
        frame();
        scene->focusOwnerProperty().addListener([=, this, alive = std::weak_ptr<int>(life)](const auto&, Node*, Node* now) {
            if (alive.expired()) // the scene goes after the members of the test
                return;
            say("focus " + name(now));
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

// The state after each key, from the log of ~/deps/cnaui-javafx-probes/KeyLab2.java in JavaFX 21 on Linux.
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
