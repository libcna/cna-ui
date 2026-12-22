// SPDX-License-Identifier: MIT
// Roles, answers and actions are those that JavaFX 21 gives for the same nodes.
#include "UiFixture.hpp"

#include "CNAUI/collections/FXCollections.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/CheckBox.hpp"
#include "CNAUI/scene/control/Hyperlink.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/control/ListView.hpp"
#include "CNAUI/scene/control/PasswordField.hpp"
#include "CNAUI/scene/control/ProgressBar.hpp"
#include "CNAUI/scene/control/RadioButton.hpp"
#include "CNAUI/scene/control/ScrollBar.hpp"
#include "CNAUI/scene/control/Slider.hpp"
#include "CNAUI/scene/control/Spinner.hpp"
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
        EXPECT_TRUE(value.has_value()) << static_cast<int>(attribute);
        const T* typed = std::any_cast<T>(&value);
        EXPECT_NE(typed, nullptr) << static_cast<int>(attribute);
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
