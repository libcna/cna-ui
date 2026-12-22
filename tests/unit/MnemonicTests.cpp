// SPDX-License-Identifier: MIT
// What Alt and a letter do was observed in JavaFX 21.
#include "UiFixture.hpp"

#include "CNAUI/detail/MnemonicText.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/CheckBox.hpp"
#include "CNAUI/scene/control/ContextMenu.hpp"
#include "CNAUI/scene/control/Hyperlink.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/control/MenuBar.hpp"
#include "CNAUI/scene/control/PasswordField.hpp"
#include "CNAUI/scene/control/TextField.hpp"
#include "CNAUI/scene/input/Clipboard.hpp"
#include "CNAUI/scene/input/Mnemonic.hpp"
#include "CNAUI/scene/layout/VBox.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::control;
using cnaui::detail::MnemonicText;
using cnaui::scene::input::KeyCombination;
using cnaui::scene::input::Mnemonic;
using cnaui::scene::layout::VBox;

class Mnemonics : public cnaui::test::UiTest
{
protected:
    void alt(KeyCode key) { type(key, {.alt = true}); }
    std::string log;
};

TEST_F(Mnemonics, Texts)
{
    const MnemonicText open("_Open"), literal("a__b"), both("a__b _c_d"), last("x_"), plain("_Open", false);
    EXPECT_EQ(open.text, "Open");
    EXPECT_EQ(open.index, 0);
    EXPECT_EQ(open.key.getDisplayText(), "Alt+O");
    EXPECT_EQ(literal.text, "a_b");
    EXPECT_EQ(literal.index, -1);
    EXPECT_EQ(both.text, "a_b c_d");
    EXPECT_EQ(both.index, 4);
    EXPECT_EQ(last.text, "x_");
    EXPECT_EQ(plain.text, "_Open");
    EXPECT_FALSE(Hyperlink("_x").isMnemonicParsing());
    EXPECT_TRUE(CheckBox("_x").isMnemonicParsing());
}

TEST_F(Mnemonics, ButtonsAndLabels)
{
    auto alpha = std::make_shared<Button>("_Alpha"), again = std::make_shared<Button>("_Again"), other = std::make_shared<Button>("Al_ternative");
    alpha->setOnAction([&] { log += "alpha "; });
    again->setOnAction([&] { log += "again "; });
    other->setOnAction([&] { log += "alternative "; });
    auto label = std::make_shared<Label>("_Name");
    auto field = std::make_shared<TextField>();
    label->setMnemonicParsing(true);
    label->setLabelFor(field);
    auto root = std::make_shared<VBox>(alpha, again, other, label, field);
    show(root);
    alt(KeyCode::T);
    EXPECT_EQ(log, "alternative ");
    EXPECT_TRUE(other->isFocused());
    // Two of them only take turns with the focus.
    alt(KeyCode::A);
    EXPECT_TRUE(alpha->isFocused());
    alt(KeyCode::A);
    EXPECT_TRUE(again->isFocused());
    alt(KeyCode::A);
    EXPECT_TRUE(alpha->isFocused());
    EXPECT_EQ(log, "alternative ");
    alpha->setDisable(true);
    alt(KeyCode::A);
    EXPECT_EQ(log, "alternative again ");
    alt(KeyCode::N);
    EXPECT_TRUE(field->isFocused());
    type(KeyCode::T);
    EXPECT_EQ(log, "alternative again ");

    EXPECT_EQ(scene->getMnemonics().size(), 3U);
    again->setText("Zz");
    root->getChildren().remove(other);
    root->getChildren().remove(alpha);
    EXPECT_EQ(scene->getMnemonics().size(), 1U);
    alt(KeyCode::A);
    alt(KeyCode::T);
    EXPECT_EQ(log, "alternative again ");
}

TEST_F(Mnemonics, UnderlineWhileAltIsHeld)
{
    auto button = std::make_shared<Button>("Sa_ve");
    show(std::make_shared<VBox>(button));
    const auto line = button->lookup(".mnemonic-underline");
    ASSERT_NE(line, nullptr);
    EXPECT_FALSE(line->isVisible());
    host.keyPressed(KeyCode::ALT, {.alt = true});
    frame();
    EXPECT_TRUE(line->isVisible());
    host.keyReleased(KeyCode::ALT);
    frame();
    EXPECT_FALSE(line->isVisible());
    button->setText("Save");
    frame();
    EXPECT_EQ(button->lookup(".mnemonic-underline"), nullptr);
}

TEST_F(Mnemonics, Menus)
{
    auto open = std::make_shared<MenuItem>("_Open"), save = std::make_shared<MenuItem>("_Save");
    save->setOnAction([&] { log += "save "; });
    auto file = std::make_shared<Menu>("_File");
    file->getItems().addAll(open, save);
    show(std::make_shared<VBox>(std::make_shared<MenuBar>(file), std::make_shared<Button>("x")));
    alt(KeyCode::F);
    ASSERT_TRUE(file->isShowing());
    alt(KeyCode::S);
    EXPECT_FALSE(file->isShowing());
    EXPECT_EQ(log, "save ");
}

TEST_F(Mnemonics, OwnOnes)
{
    auto box = std::make_shared<VBox>(std::make_shared<TextField>());
    show(box);
    box->addEventHandler(cnaui::event::ActionEvent::ACTION, [&](cnaui::event::ActionEvent&) { log += "box "; });
    const auto mnemonic = std::make_shared<Mnemonic>(box, KeyCombination(KeyCode::Q, KeyCombination::ALT_DOWN));
    scene->addMnemonic(mnemonic);
    alt(KeyCode::Q);
    EXPECT_EQ(log, "box ");
    scene->removeMnemonic(mnemonic);
    alt(KeyCode::Q);
    EXPECT_EQ(log, "box ");
}

class TextMenu : public cnaui::test::UiTest
{
protected:
    /// The rows of the open popup.
    std::vector<NodePtr> rows()
    {
        frame();
        return host.layers().empty() ? std::vector<NodePtr>() : host.layers().back()->getScene()->getRoot()->lookupAll(".menu-item");
    }
    void choose(const std::string& text)
    {
        const auto all = rows();
        for (const auto& row : all)
            if (const auto label = std::dynamic_pointer_cast<Label>(row->lookup(".label")); label && label->getText() == text)
                return click(*row);
        ADD_FAILURE() << text;
    }
};

TEST_F(TextMenu, CutPasteAndSelect)
{
    cnaui::scene::input::Clipboard::getSystemClipboard().clear();
    auto field = std::make_shared<TextField>("hello world");
    show(std::make_shared<VBox>(field));
    field->selectRange(0, 6);
    click(*field, MouseButton::SECONDARY);
    EXPECT_EQ(field->getSelectedText(), "hello ");
    EXPECT_EQ(rows().size(), 8U);
    choose("Cut");
    EXPECT_EQ(field->getText(), "world");
    EXPECT_TRUE(host.layers().empty());
    field->end();
    click(*field, MouseButton::SECONDARY);
    choose("Paste");
    EXPECT_EQ(field->getText(), "worldhello ");
    type(KeyCode::CONTEXT_MENU);
    choose("Select All");
    EXPECT_EQ(field->getSelectedText(), "worldhello ");
    field->setEditable(false);
    type(KeyCode::F10, {.shift = true});
    EXPECT_EQ(rows().size(), 3U);
}

TEST_F(TextMenu, PasswordsAreNotCopied)
{
    cnaui::scene::input::Clipboard::getSystemClipboard().clear();
    auto field = std::make_shared<PasswordField>();
    field->setText("secret");
    show(std::make_shared<VBox>(field));
    field->selectAll();
    click(*field, MouseButton::SECONDARY);
    choose("Copy");
    EXPECT_FALSE(cnaui::scene::input::Clipboard::getSystemClipboard().hasString());
}
