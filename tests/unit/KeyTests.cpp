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
