// SPDX-License-Identifier: MIT
// Expected values come from running the same steps with JavaFX 21.
#include "UiFixture.hpp"

#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/PasswordField.hpp"
#include "CNAUI/scene/control/ScrollBar.hpp"
#include "CNAUI/scene/control/ScrollPane.hpp"
#include "CNAUI/scene/control/TextArea.hpp"
#include "CNAUI/scene/input/Clipboard.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;

class TextInput : public cnaui::test::UiTest
{
protected:
    static std::string state(const TextInputControl& c)
    {
        return c.getText() + "|" + std::to_string(c.getAnchor()) + "," + std::to_string(c.getCaretPosition()) + (c.isUndoable() ? " u" : "") + (c.isRedoable() ? " r" : "");
    }
    static constexpr Modifiers ctrl() { return {.control = true}; }
    static constexpr Modifiers shift() { return {.shift = true}; }
};

TEST_F(TextInput, SelectionAndWords)
{
    TextField f("hello big world");
    f.selectRange(5, 2);
    EXPECT_EQ(f.getSelection(), IndexRange(2, 5));
    EXPECT_EQ(f.getSelectedText(), "llo");
    f.selectRange(-3, 99);
    EXPECT_EQ(state(f), "hello big world|0,15");
    f.home();
    f.nextWord();
    EXPECT_EQ(f.getCaretPosition(), 6);
    f.nextWord();
    EXPECT_EQ(f.getCaretPosition(), 10);
    f.endOfNextWord();
    EXPECT_EQ(f.getCaretPosition(), 15);
    f.previousWord();
    EXPECT_EQ(f.getCaretPosition(), 10);
    f.home();
    f.selectNextWord();
    f.selectEndOfNextWord();
    EXPECT_EQ(state(f), "hello big world|0,9");
    f.end();
    f.selectPreviousWord();
    f.replaceSelection("XY");
    EXPECT_EQ(state(f), "hello big XY|12,12 u");
    f.undo();
    EXPECT_EQ(state(f), "hello big world|10,15 r");
    f.redo();
    EXPECT_EQ(state(f), "hello big XY|12,12 u");
    f.selectRange(2, 4);
    f.backward();
    EXPECT_EQ(f.getCaretPosition(), 2);
    f.selectRange(2, 4);
    f.forward();
    EXPECT_EQ(f.getCaretPosition(), 4);
    f.appendText("!!");
    EXPECT_EQ(state(f), "hello big XY!!|14,14 u");
    EXPECT_THROW(f.replaceText(2, 99, "x"), std::out_of_range);
    f.setText("a\nb\tc");
    EXPECT_EQ(state(f), "abc|0,0");
}

TEST_F(TextInput, TypingAndKeys)
{
    auto f = std::make_shared<TextField>("abc");
    show(std::make_shared<VBox>(f));
    EXPECT_EQ(state(*f), "abc|3,0"); // focus from the keyboard selects everything
    f->end();
    type("d");
    type("e");
    type(" f");
    EXPECT_EQ(state(*f), "abcde f|7,7 u");
    type(KeyCode::Z, ctrl());
    EXPECT_EQ(state(*f), "abcde|5,5 u r");
    f->undo();
    EXPECT_EQ(state(*f), "abc|3,3 r");
    f->setText("one two three");
    f->end();
    type(KeyCode::LEFT, ctrl());
    EXPECT_EQ(state(*f), "one two three|8,8");
    type(KeyCode::LEFT, shift());
    type(KeyCode::HOME, shift());
    EXPECT_EQ(state(*f), "one two three|8,0");
    type(KeyCode::END);
    type(KeyCode::BACK_SPACE, ctrl());
    EXPECT_EQ(state(*f), "one two |8,8 u");
    type(KeyCode::HOME);
    type(KeyCode::RIGHT, ctrl());
    EXPECT_EQ(state(*f), "one two |3,3 u");
    type(KeyCode::DELETE, ctrl());
    EXPECT_EQ(state(*f), "one |3,3 u");
    type(KeyCode::A, ctrl());
    type(KeyCode::X, ctrl());
    EXPECT_EQ(f->getText(), "");
    type(KeyCode::V, ctrl());
    type(KeyCode::V, ctrl());
    EXPECT_EQ(f->getText(), "one one ");
    f->setEditable(false);
    type("zzz");
    type(KeyCode::BACK_SPACE);
    EXPECT_EQ(f->getText(), "one one ");
}

TEST_F(TextInput, EnterIsForTheFieldOrForTheDefaultButton)
{
    auto f = std::make_shared<TextField>();
    auto ok = std::make_shared<Button>("OK");
    std::string log;
    ok->setDefaultButton(true);
    ok->setOnAction([&] { log += "button "; });
    f->setOnAction([&] { log += "field "; });
    show(std::make_shared<VBox>(f, ok));
    type(KeyCode::ENTER);
    f->setOnAction(nullptr);
    type(KeyCode::ENTER);
    EXPECT_EQ(log, "field button ");
}

TEST_F(TextInput, MultiByteCharactersStayWhole)
{
    TextField f("že");
    f.end();
    EXPECT_EQ(f.getLength(), 3);
    f.backward();
    f.backward();
    EXPECT_EQ(f.getCaretPosition(), 0);
    f.positionCaret(1);
    EXPECT_EQ(f.getCaretPosition(), 0);
    f.end();
    f.backward();
    EXPECT_TRUE(f.deletePreviousChar());
    EXPECT_EQ(f.getText(), "e");
}

TEST_F(TextInput, MousePlacesTheCaret)
{
    auto f = std::make_shared<TextField>("one two");
    show(std::make_shared<VBox>(f));
    const auto left = f->localToScene(Point2D(2, f->getHeight() / 2)), right = f->localToScene(Point2D(f->getWidth() - 2, f->getHeight() / 2));
    click(right);
    EXPECT_EQ(f->getCaretPosition(), 7);
    EXPECT_EQ(f->getSelection().getLength(), 0);
    drag(left, right);
    EXPECT_EQ(state(*f), "one two|0,7");
    frame(std::chrono::seconds(2));
    click(left);
    click(left);
    EXPECT_EQ(f->getSelectedText(), "one");
}

TEST_F(TextInput, PasswordIsNotCopied)
{
    PasswordField p;
    p.setText("sečret");
    cnaui::scene::input::Clipboard::getSystemClipboard().clear();
    p.selectAll();
    p.copy();
    p.cut();
    EXPECT_FALSE(cnaui::scene::input::Clipboard::getSystemClipboard().hasString());
    EXPECT_EQ(p.getText(), "sečret");
    p.home();
    p.nextWord();
    EXPECT_EQ(p.getCaretPosition(), 7);
}

TEST_F(TextInput, FormatterFiltersAndConverts)
{
    auto f = std::make_shared<TextField>("abc");
    auto converter = cnaui::util::StringConverter<int>::of([](const int& i) { return std::to_string(i); }, [](const std::string& s) { return std::stoi(s); });
    auto formatter = std::make_shared<TextFormatter<int>>(converter, 5, [](TextFormatterBase::Change& c) {
        const auto text = c.getControlNewText();
        return std::ranges::all_of(text, [](char x) { return x >= '0' && x <= '9'; }) ? &c : nullptr;
    });
    f->setTextFormatter(formatter);
    show(std::make_shared<VBox>(f));
    EXPECT_EQ(f->getText(), "5");
    f->end();
    type("x7");
    EXPECT_EQ(f->getText(), "57");
    EXPECT_EQ(formatter->getValue(), 5);
    f->commitValue();
    EXPECT_EQ(formatter->getValue(), 57);
    type("8");
    f->cancelEdit();
    EXPECT_EQ(f->getText(), "57");
    formatter->setValue(12);
    EXPECT_EQ(f->getText(), "12");
    f->clear();
    f->commitValue(); // not a number: back to the value
    EXPECT_EQ(f->getText(), "12");
}

TEST_F(TextInput, BoundTextIsReadOnly)
{
    cnaui::beans::property::StringProperty source(nullptr, "source", "from outside");
    TextField f;
    f.textProperty().bind(source);
    f.appendText("x");
    EXPECT_EQ(f.getText(), "from outside");
    source.set("ab");
    EXPECT_EQ(f.getLength(), 2);
}

TEST_F(TextInput, AreaMovesByLines)
{
    auto a = std::make_shared<TextArea>("one two\nthree\n\nfour five");
    show(std::make_shared<VBox>(a));
    EXPECT_EQ(a->getParagraphs().size(), 4U);
    a->positionCaret(2);
    type(KeyCode::END);
    EXPECT_EQ(a->getCaretPosition(), 7);
    type(KeyCode::DOWN);
    EXPECT_EQ(a->getCaretPosition(), 13);
    type(KeyCode::DOWN);
    EXPECT_EQ(a->getCaretPosition(), 14);
    type(KeyCode::DOWN); // back in the column of the first line
    EXPECT_GE(a->getCaretPosition(), 21);
    type(KeyCode::DOWN);
    EXPECT_EQ(a->getCaretPosition(), 24);
    type(KeyCode::HOME);
    EXPECT_EQ(a->getCaretPosition(), 15);
    type(KeyCode::ENTER);
    type(KeyCode::TAB);
    EXPECT_EQ(a->getText(), "one two\nthree\n\n\n\tfour five");
    type(KeyCode::HOME, {.shift = true, .control = true});
    EXPECT_EQ(a->getSelection(), IndexRange(0, 17));
}

TEST_F(TextInput, AreaScrollsToTheCaret)
{
    std::string text;
    for (int i = 0; i < 100; ++i)
        text += "line " + std::to_string(i) + "\n";
    auto a = std::make_shared<TextArea>(text);
    a->setPrefRowCount(5);
    show(std::make_shared<VBox>(a));
    auto pane = a->lookup<ScrollPane>(".scroll-pane");
    ASSERT_NE(pane, nullptr);
    EXPECT_EQ(pane->getVvalue(), 0);
    a->end();
    frame();
    EXPECT_NEAR(pane->getVvalue(), 1, 0.01);
    a->home();
    frame();
    EXPECT_EQ(pane->getVvalue(), 0);
}

TEST_F(TextInput, CompositionIsShownButNotStored)
{
    auto f = std::make_shared<TextField>("ab");
    show(std::make_shared<VBox>(f));
    f->positionCaret(1);
    using input::InputMethodEvent, input::InputMethodHighlight;
    std::vector<std::pair<std::string, InputMethodHighlight>> runs;
    f->addEventFilter(InputMethodEvent::INPUT_METHOD_TEXT_CHANGED, [&](InputMethodEvent& event) {
        runs.clear();
        for (const auto& run : event.getComposed())
            runs.emplace_back(run.getText(), run.getHighlight());
    });
    scene->textComposed("xyz", 1, 1);
    EXPECT_EQ(runs, (std::vector<std::pair<std::string, InputMethodHighlight>>{
                        {"x", InputMethodHighlight::UNSELECTED_RAW}, {"y", InputMethodHighlight::SELECTED_RAW}, {"z", InputMethodHighlight::UNSELECTED_RAW}}));
    scene->textComposed("xyz", 3);
    EXPECT_EQ(runs.size(), 1U);
    frame();
    EXPECT_EQ(f->getText(), "ab");
    const double during = f->textInputArea()->getMinX();
    scene->textComposed("", 0);
    frame();
    EXPECT_LT(f->textInputArea()->getMinX(), during);
}

class Scrolling : public cnaui::test::UiTest
{
};

TEST_F(Scrolling, PaneShowsBarsWhenNeeded)
{
    auto content = std::make_shared<shape::Rectangle>(300, 1000);
    auto pane = std::make_shared<ScrollPane>(content);
    show(pane, 200, 150);
    EXPECT_LT(pane->getViewportBounds().getWidth(), 198);
    EXPECT_LT(pane->getViewportBounds().getHeight(), 148);
    host.scrolled({50, 50}, 0, -40);
    EXPECT_GT(pane->getVvalue(), 0);
    pane->setVvalue(1);
    frame();
    EXPECT_NEAR(pane->getViewportBounds().getMinY(), pane->getViewportBounds().getHeight() - 1000, 1);
    content->setWidth(50);
    content->setHeight(50);
    frame();
    EXPECT_NEAR(pane->getViewportBounds().getWidth(), 198, 1);
}

TEST_F(Scrolling, FocusedNodeIsScrolledIntoView)
{
    auto box = std::make_shared<VBox>();
    for (int i = 0; i < 30; ++i)
        box->getChildren().add(std::make_shared<Button>("Button"));
    auto pane = std::make_shared<ScrollPane>(box);
    pane->setFitToWidth(true);
    show(pane, 200, 150);
    EXPECT_EQ(box->getWidth(), pane->getViewportBounds().getWidth());
    box->getChildren().getLast()->requestFocus();
    frame();
    EXPECT_NEAR(pane->getVvalue(), 1, 0.01);
}

TEST_F(Scrolling, BarValues)
{
    ScrollBar bar;
    bar.adjustValue(0.5);
    EXPECT_EQ(bar.getValue(), 10);
    bar.increment();
    EXPECT_EQ(bar.getValue(), 11);
    bar.setValue(98);
    bar.adjustValue(1);
    EXPECT_EQ(bar.getValue(), 100);
}

TEST_F(TextInput, AreaTakesTheMouse) // also after it was disabled, as in the notes of examples/ported-notes
{
    auto area = std::make_shared<TextArea>();
    auto other = std::make_shared<TextField>();
    area->setDisable(true);
    area->setPrefSize(200, 100);
    auto box = std::make_shared<cnaui::scene::layout::VBox>(other, area);
    show(box, 300, 200);
    other->requestFocus();
    frame();
    area->setDisable(false);
    area->setText("some text");
    frame();
    const auto bounds = area->localToScreen(area->getBoundsInLocal());
    click({bounds.getMinX() + 100, bounds.getMinY() + 80}); // below the text
    frame();
    EXPECT_TRUE(area->isFocused());
    type(std::string("x"));
    EXPECT_EQ(area->getText(), "some textx"); // the caret went to the end, as the click was below the text
    const auto line = area->localToScene(Point2D(3, 12));
    click(line);
    EXPECT_EQ(area->getCaretPosition(), 0);
    drag(line, {line.getX() + 200, line.getY()});
    EXPECT_EQ(area->getSelectedText(), "some textx");
}
