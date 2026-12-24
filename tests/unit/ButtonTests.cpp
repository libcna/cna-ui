// SPDX-License-Identifier: MIT
#include "UiFixture.hpp"

#include <functional>
#include <stdexcept>
#include <string>

#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/CheckBox.hpp"
#include "CNAUI/scene/control/Hyperlink.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/control/RadioButton.hpp"
#include "CNAUI/scene/control/ToggleGroup.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;
using cnaui::scene::input::MouseEvent;

class Buttons : public cnaui::test::UiTest
{
};

TEST_F(Buttons, FiresOnReleaseInside)
{
    auto button = std::make_shared<Button>("OK");
    int fired = 0, reachedParent = 0;
    button->setOnAction([&] { ++fired; });
    auto root = std::make_shared<VBox>(button);
    root->setOnMousePressed([&] { ++reachedParent; });
    show(root);
    EXPECT_GT(button->getWidth(), 20);
    press(center(*button));
    EXPECT_TRUE(button->isArmed());
    EXPECT_TRUE(button->isFocused());
    EXPECT_EQ(fired, 0);
    release(center(*button));
    EXPECT_EQ(fired, 1);
    EXPECT_FALSE(button->isArmed());
    EXPECT_EQ(reachedParent, 0); // controls consume mouse events
    press(center(*button));
    host.mouseMoved({390, 290});
    EXPECT_FALSE(button->isArmed());
    release({390, 290});
    EXPECT_EQ(fired, 1);
    button->setDisable(true);
    click(*button);
    EXPECT_EQ(fired, 1);
}

TEST_F(Buttons, Keyboard)
{
    auto a = std::make_shared<Button>("A"), b = std::make_shared<Button>("B"), ok = std::make_shared<Button>("_OK");
    std::string log;
    a->setOnAction([&] { log += "a"; });
    b->setOnAction([&] { log += "b"; });
    ok->setOnAction([&] { log += "o"; });
    ok->setDefaultButton(true);
    auto plain = std::make_shared<Pane>();
    plain->setFocusTraversable(true);
    show(std::make_shared<HBox>(a, b, ok, plain));
    EXPECT_TRUE(a->isFocused());
    host.keyPressed(KeyCode::SPACE);
    EXPECT_EQ(log, "");
    host.keyReleased(KeyCode::SPACE);
    EXPECT_EQ(log, "a");
    type(KeyCode::TAB);
    type(KeyCode::ENTER);
    EXPECT_EQ(log, "ab");
    plain->requestFocus();
    type(KeyCode::ENTER); // nobody uses it, so it is for the default button
    EXPECT_EQ(log, "abo");
}

TEST_F(Buttons, ActionMayRemoveTheButton)
{
    auto button = std::make_shared<Button>("Bye");
    auto root = std::make_shared<VBox>(button);
    button->setOnAction([&] {
        root->getChildren().clear();
        button.reset();
    });
    show(root);
    click(*button);
    EXPECT_EQ(button, nullptr);
}

TEST_F(Buttons, CheckBoxStates)
{
    auto box = std::make_shared<CheckBox>("Check");
    show(std::make_shared<VBox>(box));
    click(*box);
    EXPECT_TRUE(box->isSelected());
    click(*box);
    EXPECT_FALSE(box->isSelected());
    box->setAllowIndeterminate(true); // then, as in JavaFX: unchecked, undefined, checked
    click(*box);
    EXPECT_TRUE(box->isIndeterminate());
    EXPECT_FALSE(box->isSelected());
    EXPECT_TRUE(box->hasPseudoClass(cnaui::css::PseudoClass::getPseudoClass("indeterminate")));
    click(*box);
    EXPECT_FALSE(box->isIndeterminate());
    EXPECT_TRUE(box->isSelected());
    click(*box);
    EXPECT_FALSE(box->isIndeterminate());
    EXPECT_FALSE(box->isSelected());
}

TEST_F(Buttons, RadioGroup)
{
    auto group = std::make_shared<ToggleGroup>();
    std::vector<std::shared_ptr<RadioButton>> r;
    auto root = std::make_shared<VBox>();
    for (const char* name : {"one", "two", "three"})
    {
        r.push_back(std::make_shared<RadioButton>(name));
        r.back()->setToggleGroup(group);
        root->getChildren().add(r.back());
    }
    show(root);
    click(*r[1]);
    EXPECT_EQ(group->getSelectedToggle(), r[1].get());
    click(*r[1]);
    EXPECT_TRUE(r[1]->isSelected());
    type(KeyCode::DOWN);
    EXPECT_TRUE(r[2]->isSelected());
    EXPECT_TRUE(r[2]->isFocused());
    EXPECT_FALSE(r[1]->isSelected());
    r[2]->setSelected(false);
    EXPECT_EQ(group->getSelectedToggle(), nullptr);
    r[2]->setToggleGroup(nullptr);
    EXPECT_EQ(group->getToggles().size(), 2);
}

TEST_F(Buttons, LabelTruncatesAndWraps)
{
    auto label = std::make_shared<Label>("A rather long text for a small label");
    show(std::make_shared<VBox>(label), 100, 200);
    EXPECT_TRUE(label->isTextTruncated());
    const double line = label->getHeight();
    label->setWrapText(true);
    frame();
    EXPECT_FALSE(label->isTextTruncated());
    EXPECT_GT(label->getHeight(), 2 * line);
    label->setText("short");
    frame();
    EXPECT_EQ(label->getHeight(), line);
}

TEST_F(Buttons, GraphicPlaces)
{
    auto graphic = std::make_shared<shape::Rectangle>(20, 10);
    auto label = std::make_shared<Label>("x", graphic);
    show(std::make_shared<HBox>(label));
    const double beside = label->getWidth();
    label->setContentDisplay(ContentDisplay::TOP);
    frame();
    EXPECT_LT(label->getWidth(), beside);
    EXPECT_EQ(graphic->getBoundsInParent().getMinY(), 0);
    label->setContentDisplay(ContentDisplay::GRAPHIC_ONLY);
    frame();
    EXPECT_EQ(label->getWidth(), 20);
    label->setGraphic(nullptr);
    EXPECT_EQ(graphic->getParent(), nullptr);
}

TEST_F(Buttons, StylesOfThePseudoClasses)
{
    auto button = std::make_shared<Button>("OK");
    show(std::make_shared<HBox>(button));
    const auto normal = button->getBackground();
    host.mouseMoved(center(*button));
    frame();
    EXPECT_NE(button->getBackground(), normal);
    button->setStyle("-fx-base: black");
    frame();
    EXPECT_GT(button->getTextFill().asColor()->getBrightness(), 0.9); // light text on a dark button
}

TEST_F(Buttons, HandlerIsAProperty)
{
    Button a("a"), b("b");
    int fired = 0;
    EXPECT_FALSE(a.getOnAction());
    a.setOnAction([&] { ++fired; });
    EXPECT_EQ(a.onActionProperty().getName(), "onAction");
    b.onActionProperty().bind(a.onActionProperty());
    b.fire();
    EXPECT_EQ(fired, 1);
    EXPECT_TRUE(b.getOnAction() == a.getOnAction());
    a.setOnAction(nullptr);
    b.fire();
    EXPECT_EQ(fired, 1);
}

TEST_F(Buttons, DefaultsGiveWayToStyleSheets)
{
    auto button = std::make_shared<Button>("Text");
    show(std::make_shared<VBox>(button));
    EXPECT_EQ(button->getAlignment(), cnaui::geometry::Pos::CENTER);
    scene->getStylesheets().add("data:text/css,.button { -fx-alignment: center-left; -fx-focus-traversable: false; }");
    frame();
    EXPECT_EQ(button->getAlignment(), cnaui::geometry::Pos::CENTER_LEFT);
    EXPECT_FALSE(button->isFocusTraversable());
    scene->getStylesheets().clear();
    frame();
    EXPECT_EQ(button->getAlignment(), cnaui::geometry::Pos::CENTER);
    EXPECT_TRUE(button->isFocusTraversable());
}

// JavaFX 21, tools/javafx-probes/ToggleListLab.java (togglelist-fx.txt): the list of toggles of a group changed itself, and
// the reports of the list, the selection and the groups of the toggles. Every scenario starts with new groups g, h and new
// radio buttons a, b, c. Different on purpose: JavaFX takes the same toggle twice in one change and then has it twice in
// the list, CNAUI refuses it; a toggle that moves by setToggleGroup(h) reports its group once, g -> h, after both groups,
// where JavaFX reports g -> null while g reports and null -> h before h does.
TEST(ToggleGroupLikeJavaFX, TheListOfToggles)
{
    const std::string javafx = R"fx(adding, selecting, removing
  g.addAll(a, b, c)
    a.group null -> g (g has it true, h has it false)
    b.group null -> g (g has it true, h has it false)
    c.group null -> g (g has it true, h has it false)
    g reports added a b c
  g [ a b c ] h [ ] groups ggg selected --- g.selected null h.selected null
  b.setSelected(true)
    g.selected null -> b
    b.selected false -> true
  g [ a b c ] h [ ] groups ggg selected -b- g.selected b h.selected null
  g.remove(b)
    g.selected b -> null
    b.selected true -> false
    b.group g -> null (g has it false, h has it false)
    g reports removed b
  g [ a c ] h [ ] groups gnullg selected --- g.selected null h.selected null
  c.setSelected(true)
    g.selected null -> c
    c.selected false -> true
  g [ a c ] h [ ] groups gnullg selected --c g.selected c h.selected null
  g.clear()
    a.group g -> null (g has it false, h has it false)
    g.selected c -> null
    c.selected true -> false
    c.group g -> null (g has it false, h has it false)
    g reports removed a c
  g [ ] h [ ] groups nullnullnull selected --- g.selected null h.selected null
moving to another group
  g.addAll(a, b)
    a.group null -> g (g has it true, h has it false)
    b.group null -> g (g has it true, h has it false)
    g reports added a b
  g [ a b ] h [ ] groups ggnull selected --- g.selected null h.selected null
  a.setSelected(true)
    g.selected null -> a
    a.selected false -> true
  g [ a b ] h [ ] groups ggnull selected a-- g.selected a h.selected null
  h.add(a)
    g.selected a -> null
    a.selected true -> false
    a.group g -> null (g has it false, h has it true)
    g reports removed a
    a.group null -> h (g has it false, h has it true)
    h reports added a
  g [ b ] h [ a ] groups hgnull selected --- g.selected null h.selected null
  b.setToggleGroup(h)
    b.group g -> null (g has it false, h has it false)
    g reports removed b
    b.group null -> h (g has it false, h has it true)
    h reports added b
  g [ ] h [ a b ] groups hhnull selected --- g.selected null h.selected null
selected toggles that join
  a.setSelected(true); b.setSelected(true)
    a.selected false -> true
    b.selected false -> true
  g [ ] h [ ] groups nullnullnull selected ab- g.selected null h.selected null
  g.add(a)
    a.group null -> g (g has it true, h has it false)
    g.selected null -> a
    g reports added a
  g [ a ] h [ ] groups gnullnull selected ab- g.selected a h.selected null
  g.add(b)
    b.group null -> g (g has it true, h has it false)
    a.selected true -> false
    g.selected a -> b
    g reports added b
  g [ a b ] h [ ] groups ggnull selected -b- g.selected b h.selected null
duplicates
  g.addAll(a, b)
    a.group null -> g (g has it true, h has it false)
    b.group null -> g (g has it true, h has it false)
    g reports added a b
  g [ a b ] h [ ] groups ggnull selected --- g.selected null h.selected null
  g.add(a)
    IllegalArgumentException: Duplicate toggles are not allow in a ToggleGroup.
  g [ a b ] h [ ] groups ggnull selected --- g.selected null h.selected null
  g.set(0, a)
    IllegalArgumentException: Duplicate toggles are not allow in a ToggleGroup.
  g [ a b ] h [ ] groups ggnull selected --- g.selected null h.selected null
  g.set(0, b)
    IllegalArgumentException: Duplicate toggles are not allow in a ToggleGroup.
  g [ a b ] h [ ] groups ggnull selected --- g.selected null h.selected null
  g.setAll(b, a)
    g reports removed a b added b a
  g [ b a ] h [ ] groups ggnull selected --- g.selected null h.selected null
  g.setAll(c)
    b.group g -> null (g has it false, h has it false)
    a.group g -> null (g has it false, h has it false)
    c.group null -> g (g has it true, h has it false)
    g reports removed b a added c
  g [ c ] h [ ] groups nullnullg selected --- g.selected null h.selected null
the same toggle twice in one change
  g.addAll(a, a)
    a.group null -> g (g has it true, h has it false)
    g reports added a a
  g [ a a ] h [ ] groups gnullnull selected --- g.selected null h.selected null
replacing
  g.addAll(a, b)
    a.group null -> g (g has it true, h has it false)
    b.group null -> g (g has it true, h has it false)
    g reports added a b
  g [ a b ] h [ ] groups ggnull selected --- g.selected null h.selected null
  a.setSelected(true)
    g.selected null -> a
    a.selected false -> true
  g [ a b ] h [ ] groups ggnull selected a-- g.selected a h.selected null
  g.set(0, c)
    g.selected a -> null
    a.selected true -> false
    a.group g -> null (g has it false, h has it false)
    c.group null -> g (g has it true, h has it false)
    g reports removed a added c
  g [ c b ] h [ ] groups nullgg selected --- g.selected null h.selected null
a selected toggle that leaves by setToggleGroup
  g.addAll(a, b)
    a.group null -> g (g has it true, h has it false)
    b.group null -> g (g has it true, h has it false)
    g reports added a b
  g [ a b ] h [ ] groups ggnull selected --- g.selected null h.selected null
  a.setSelected(true)
    g.selected null -> a
    a.selected false -> true
  g [ a b ] h [ ] groups ggnull selected a-- g.selected a h.selected null
  a.setToggleGroup(h)
    g.selected a -> null
    a.group g -> null (g has it false, h has it false)
    g reports removed a
    a.group null -> h (g has it false, h has it true)
    h.selected null -> a
    h reports added a
  g [ b ] h [ a ] groups hgnull selected a-- g.selected null h.selected a
  a.setSelected(true)
  g [ b ] h [ a ] groups hgnull selected a-- g.selected null h.selected a
  a.setToggleGroup(null)
    h.selected a -> null
    h reports removed a
    a.group h -> null (g has it false, h has it false)
  g [ b ] h [ ] groups nullgnull selected a-- g.selected null h.selected null
the one toggle replaced by itself
  g.add(a)
    a.group null -> g (g has it true, h has it false)
    g reports added a
  g [ a ] h [ ] groups gnullnull selected --- g.selected null h.selected null
  g.set(0, a)
    g reports removed a added a
  g [ a ] h [ ] groups gnullnull selected --- g.selected null h.selected null
  g.setAll(a)
    g reports removed a added a
  g [ a ] h [ ] groups gnullnull selected --- g.selected null h.selected null
)fx";
    std::string expected = javafx;
    const auto replace = [&expected](const std::string& from, const std::string& to) {
        const auto at = expected.find(from);
        ASSERT_NE(at, std::string::npos) << from;
        expected.replace(at, from.size(), to);
    };
    replace("  g.addAll(a, a)\n    a.group null -> g (g has it true, h has it false)\n    g reports added a a\n  g [ a a ] h [ ] groups gnullnull",
            "  g.addAll(a, a)\n    IllegalArgumentException: Duplicate toggles are not allow in a ToggleGroup.\n  g [ ] h [ ] groups nullnullnull");
    replace("  a.setToggleGroup(h)\n    g.selected a -> null\n    a.group g -> null (g has it false, h has it false)\n    g reports removed a\n"
            "    a.group null -> h (g has it false, h has it true)\n    h.selected null -> a\n    h reports added a\n",
            "  a.setToggleGroup(h)\n    g.selected a -> null\n    g reports removed a\n    h.selected null -> a\n    h reports added a\n"
            "    a.group g -> h (g has it false, h has it true)\n");
    replace("  b.setToggleGroup(h)\n    b.group g -> null (g has it false, h has it false)\n    g reports removed b\n    b.group null -> h (g has it false, h has it true)\n"
            "    h reports added b\n",
            "  b.setToggleGroup(h)\n    g reports removed b\n    h reports added b\n    b.group g -> h (g has it false, h has it true)\n");

    std::string log;
    bool quiet = false; // while the objects of the last scenario go away, which JavaFX leaves to its collector
    std::shared_ptr<ToggleGroup> g, h;
    std::shared_ptr<RadioButton> a, b, c;
    const auto name = [&](const void* o) -> std::string {
        return o == nullptr ? "null" : o == g.get() ? "g" : o == h.get() ? "h" : o == a.get() ? "a" : o == b.get() ? "b" : o == c.get() ? "c" : "?";
    };
    const auto toggle = [&](Toggle* t) { return name(dynamic_cast<RadioButton*>(t)); };
    const auto state = [&] {
        log += "  g [";
        for (Toggle* t : g->getToggles())
            log += " " + toggle(t);
        log += " ] h [";
        for (Toggle* t : h->getToggles())
            log += " " + toggle(t);
        log += " ] groups " + name(a->getToggleGroup().get()) + name(b->getToggleGroup().get()) + name(c->getToggleGroup().get()) + " selected " +
               (a->isSelected() ? "a" : "-") + (b->isSelected() ? "b" : "-") + (c->isSelected() ? "c" : "-") + " g.selected " + toggle(g->getSelectedToggle()) +
               " h.selected " + toggle(h->getSelectedToggle()) + "\n";
    };
    const auto fresh = [&](const std::string& scenario) {
        log += scenario + "\n";
        quiet = true;
        a = b = c = nullptr; // the toggles first: they keep the groups
        g = h = nullptr;
        quiet = false;
        g = std::make_shared<ToggleGroup>();
        h = std::make_shared<ToggleGroup>();
        a = std::make_shared<RadioButton>("a");
        b = std::make_shared<RadioButton>("b");
        c = std::make_shared<RadioButton>("c");
        for (ToggleGroup* group : {g.get(), h.get()})
        {
            group->getToggles().addListener([&, group](cnaui::collections::ObservableList<Toggle*>::Change& ch) {
                if (quiet)
                    return;
                std::string s = "    " + name(group) + " reports";
                while (ch.next())
                {
                    if (ch.wasRemoved())
                    {
                        s += " removed";
                        for (Toggle* t : ch.getRemoved())
                            s += " " + toggle(t);
                    }
                    if (ch.wasAdded())
                    {
                        s += " added";
                        for (Toggle* t : ch.getAddedSubList())
                            s += " " + toggle(t);
                    }
                }
                log += s + "\n";
            });
            group->selectedToggleProperty().addListener([&, group](const auto&, Toggle* was, Toggle* now) {
                if (!quiet)
                    log += "    " + name(group) + ".selected " + toggle(was) + " -> " + toggle(now) + "\n";
            });
        }
        for (RadioButton* t : {a.get(), b.get(), c.get()})
            t->selectedProperty().addListener([&, t](const auto&, bool was, bool now) {
                if (!quiet)
                    log += "    " + name(t) + ".selected " + (was ? "true" : "false") + " -> " + (now ? "true" : "false") + "\n";
            });
        for (RadioButton* t : {a.get(), b.get(), c.get()})
            t->toggleGroupProperty().addListener([&, t](const auto&, const std::shared_ptr<ToggleGroup>& was, const std::shared_ptr<ToggleGroup>& now) {
                if (quiet)
                    return;
                log += "    " + name(t) + ".group " + name(was.get()) + " -> " + name(now.get()) + " (g has it " + (g->getToggles().contains(t) ? "true" : "false") +
                       ", h has it " + (h->getToggles().contains(t) ? "true" : "false") + ")\n";
            });
    };
    const auto attempt = [&](const std::string& what, const std::function<void()>& run) {
        log += "  " + what + "\n";
        try
        {
            run();
        }
        catch (const std::invalid_argument& e)
        {
            log += std::string("    IllegalArgumentException: ") + e.what() + "\n";
        }
        state();
    };
    const auto ga = [&] { return static_cast<Toggle*>(a.get()); };
    const auto gb = [&] { return static_cast<Toggle*>(b.get()); };
    const auto gc = [&] { return static_cast<Toggle*>(c.get()); };

    fresh("adding, selecting, removing");
    attempt("g.addAll(a, b, c)", [&] { g->getToggles().addAll(ga(), gb(), gc()); });
    attempt("b.setSelected(true)", [&] { b->setSelected(true); });
    attempt("g.remove(b)", [&] { g->getToggles().remove(gb()); });
    attempt("c.setSelected(true)", [&] { c->setSelected(true); });
    attempt("g.clear()", [&] { g->getToggles().clear(); });

    fresh("moving to another group");
    attempt("g.addAll(a, b)", [&] { g->getToggles().addAll(ga(), gb()); });
    attempt("a.setSelected(true)", [&] { a->setSelected(true); });
    attempt("h.add(a)", [&] { h->getToggles().add(ga()); });
    attempt("b.setToggleGroup(h)", [&] { b->setToggleGroup(h); });

    fresh("selected toggles that join");
    attempt("a.setSelected(true); b.setSelected(true)", [&] {
        a->setSelected(true);
        b->setSelected(true);
    });
    attempt("g.add(a)", [&] { g->getToggles().add(ga()); });
    attempt("g.add(b)", [&] { g->getToggles().add(gb()); });

    fresh("duplicates");
    attempt("g.addAll(a, b)", [&] { g->getToggles().addAll(ga(), gb()); });
    attempt("g.add(a)", [&] { g->getToggles().add(ga()); });
    attempt("g.set(0, a)", [&] { g->getToggles().set(0, ga()); });
    attempt("g.set(0, b)", [&] { g->getToggles().set(0, gb()); });
    attempt("g.setAll(b, a)", [&] { g->getToggles().setAll(gb(), ga()); });
    attempt("g.setAll(c)", [&] { g->getToggles().setAll(gc()); });

    fresh("the same toggle twice in one change");
    attempt("g.addAll(a, a)", [&] { g->getToggles().addAll(ga(), ga()); });

    fresh("replacing");
    attempt("g.addAll(a, b)", [&] { g->getToggles().addAll(ga(), gb()); });
    attempt("a.setSelected(true)", [&] { a->setSelected(true); });
    attempt("g.set(0, c)", [&] { g->getToggles().set(0, gc()); });

    fresh("a selected toggle that leaves by setToggleGroup");
    attempt("g.addAll(a, b)", [&] { g->getToggles().addAll(ga(), gb()); });
    attempt("a.setSelected(true)", [&] { a->setSelected(true); });
    attempt("a.setToggleGroup(h)", [&] { a->setToggleGroup(h); });
    attempt("a.setSelected(true)", [&] { a->setSelected(true); });
    attempt("a.setToggleGroup(null)", [&] { a->setToggleGroup(nullptr); });

    fresh("the one toggle replaced by itself");
    attempt("g.add(a)", [&] { g->getToggles().add(ga()); });
    attempt("g.set(0, a)", [&] { g->getToggles().set(0, ga()); });
    attempt("g.setAll(a)", [&] { g->getToggles().setAll(ga()); });

    EXPECT_EQ(log, expected);
}

// A group that no std::shared_ptr holds cannot be given to a toggle; nothing changes then.
TEST(ToggleGroupLikeJavaFX, OnlyASharedGroupTakesToggles)
{
    ToggleGroup group;
    RadioButton radio("r");
    EXPECT_THROW(group.getToggles().add(&radio), std::logic_error);
    EXPECT_TRUE(group.getToggles().isEmpty());
    EXPECT_EQ(radio.getToggleGroup(), nullptr);
    EXPECT_THROW(group.getToggles().add(nullptr), std::invalid_argument);
}

// JavaFX 21, tools/javafx-probes/MarkTargetLab.java (marktarget-fx.txt), found with MouseEnteredExitedTarget of Learn JavaFX
// 17: the box of a check box and of a radio button and the mark inside it are StackPanes that the mouse finds, so that
// the mark is the target of what the mouse does over the box. CNAUI's box let the mouse through to the button.
TEST_F(Buttons, TheMouseFindsTheMarkLikeJavaFX)
{
    auto check = std::make_shared<CheckBox>("Check");
    auto radio = std::make_shared<RadioButton>("Radio");
    show(std::make_shared<VBox>(10, check, radio), 200, 100);
    std::string log;
    const auto name = [](cnaui::event::EventTarget* target) {
        auto* node = dynamic_cast<Node*>(target);
        if (node == nullptr)
            return std::string("?");
        std::string classes;
        for (const auto& c : node->getStyleClass())
            classes += (classes.empty() ? "" : " ") + c;
        return "[" + classes + "]";
    };
    for (ButtonBase* button : {static_cast<ButtonBase*>(check.get()), static_cast<ButtonBase*>(radio.get())})
        button->addEventFilter(MouseEvent::ANY, [&](MouseEvent& e) {
            if (e.getEventType() != MouseEvent::MOUSE_MOVED)
                log += std::string(e.getEventType().getName()) + " target " + name(e.getTarget()) + "\n";
        });
    for (ButtonBase* button : {static_cast<ButtonBase*>(check.get()), static_cast<ButtonBase*>(radio.get())})
    {
        const auto box = button->lookup(button == check.get() ? ".box" : ".radio");
        ASSERT_NE(box, nullptr);
        EXPECT_NE(dynamic_cast<StackPane*>(box.get()), nullptr);
        EXPECT_NE(dynamic_cast<StackPane*>(box->lookup(button == check.get() ? ".mark" : ".dot").get()), nullptr);
        log += "box\n";
        click(center(*box));
        host.mouseMoved({100, 95});
        frame();
    }
    // marktarget-fx.txt, the box parts; JavaFX names the classes of the targets, here their style classes stand
    EXPECT_EQ(log, R"(box
MOUSE_ENTERED target [check-box]
MOUSE_ENTERED_TARGET target [box]
MOUSE_ENTERED_TARGET target [mark]
MOUSE_PRESSED target [mark]
MOUSE_RELEASED target [mark]
MOUSE_CLICKED target [mark]
MOUSE_EXITED target [check-box]
MOUSE_EXITED_TARGET target [box]
MOUSE_EXITED_TARGET target [mark]
box
MOUSE_ENTERED target [radio-button]
MOUSE_ENTERED_TARGET target [radio]
MOUSE_ENTERED_TARGET target [dot]
MOUSE_PRESSED target [dot]
MOUSE_RELEASED target [dot]
MOUSE_CLICKED target [dot]
MOUSE_EXITED target [radio-button]
MOUSE_EXITED_TARGET target [radio]
MOUSE_EXITED_TARGET target [dot]
)");
    EXPECT_TRUE(check->isSelected());
    EXPECT_TRUE(radio->isSelected());
}
