// SPDX-License-Identifier: MIT
// The rules of the scene graph next to JavaFX 21 (tools/javafx-probes/GraphLab.java): where a node may be, what
// a parent tells its children, and where the focus goes. Every step has a frame of its own; what comes with the frames
// after it stands behind "||". The output of JavaFX stands below.
#include "UiFixture.hpp"

#include <functional>
#include <map>
#include <stdexcept>

#include "CNAUI/beans/property/Property.hpp"
#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/TextField.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"

using namespace cnaui::scene;
using cnaui::scene::control::Button;
using cnaui::scene::control::TextField;
using cnaui::scene::layout::Pane;
using cnaui::scene::layout::VBox;
using cnaui::scene::shape::Rectangle;

namespace
{
    const char* const JAVAFX = R"fx(
focus owner: null || one.focused=true owner null->one
# places
add r to a: r.parent null->a r.scene null->set
add r to a again: !IllegalArgumentException
children of a: [r]
add r to b: r.parent a->null r.scene set->null r.parent null->b r.scene null->set | a [] b [r]
add r to the group: r.parent b->null r.scene set->null r.parent null->g r.scene null->set | b [] g [r]
add a to itself: !IllegalArgumentException
add root to a: !IllegalArgumentException
add b to a, a to b: b.parent root->null b.scene set->null b.parent null->a b.scene null->set | !IllegalArgumentException
children: root [a g one two three field] a [b] b []
b back to the root: b.parent a->null b.scene set->null b.parent null->root b.scene null->set
setAll with a duplicate: !IllegalArgumentException
children of a after it: []
add null: !NullPointerException
clip r with s: !IllegalArgumentException
clip r with itself: !IllegalArgumentException
s as clip of two: s.scene null->set | !IllegalArgumentException
add a clip to a parent: !IllegalArgumentException
clear clips: s.scene set->null
root of another scene: other.parent null->a other.scene set->set | root of second otherother.parent a->null other.scene set->null
a child as the root of a scene: !IllegalArgumentException
children of the root: [a b g one two three field]
scene root to null: !NullPointerException
toFront, toBack: [one a b g two three field] [a b g two three field one] one.parent root->null one.scene set->null one.parent null->root one.scene null->set [a b one g two three field]
toFront of the last: nothing
# disabled
disable the root: a.disabled=true b.disabled=true one.disabled=true r.disabled=true g.disabled=true two.disabled=true three.disabled=true field.disabled=true root.disabled=true || one.focused=false owner one->null
states: root true/true one false/true owner null
disable one under a disabled root: nothing
enable the root: a.disabled=false b.disabled=false r.disabled=false g.disabled=false two.disabled=false three.disabled=false field.disabled=false root.disabled=false || two.focused=true owner null->two
enable one: one.disabled=false
add a node to a disabled parent: r.parent g->null r.scene set->null r.disabled=true r.parent null->a r.scene null->set | r truer.disabled=false r.parent a->null r.scene set->null  then falsea.disabled=false
# focus
request one: two.focused=false one.focused=true owner two->one
request one again: nothing
request two: one.focused=false two.focused=true owner one->two
disable the focused: two.disabled=true || two.focused=false owner two->null three.focused=true owner null->three
enable it: two.disabled=false
request a disabled node: three.disabled=false
request an invisible node: nothing
request a node that is not traversable: nothing
request a shape: three.focused=false r.focused=true owner three->r
request a pane: r.focused=false a.focused=true owner r->a
hide the focused: nothing || two.focused=false owner two->null three.focused=true owner null->three
show it: nothing
remove the focused: two.parent root->null two.scene set->null || two.focused=false owner two->null one.focused=true owner null->one
states: two focused false owner one
add it again: two.parent null->root two.scene null->set
request before the scene: | lone.parent null->root lone.scene null->set | owner one
disable the parent of the focused: r.disabled=true a.disabled=true b.disabled=true one.disabled=true g.disabled=true three.disabled=true field.disabled=true two.disabled=true lone.disabled=true root.disabled=true || field.focused=false owner field->null
enable the parent: r.disabled=false a.disabled=false b.disabled=false one.disabled=false g.disabled=false three.disabled=false field.disabled=false two.disabled=false lone.disabled=false root.disabled=false || one.focused=true owner null->one
focus within: field true root false one false visible false
)fx";

    /// The line of a step; @p which counts the steps of that name, from 0.
    std::string javafx(const std::string& name, int which)
    {
        const std::string all = JAVAFX;
        auto at = all.find("\n" + name + ": ");
        for (; which > 0 && at != std::string::npos; --which)
            at = all.find("\n" + name + ": ", at + 1);
        if (at == std::string::npos)
            return "(JavaFX has no line " + name + ")";
        const auto from = at + name.size() + 3;
        return all.substr(from, all.find('\n', from) - from);
    }
    std::string id(const Node* node) { return node == nullptr ? "null" : node->getId(); }
    std::string kids(const Parent& parent)
    {
        std::string text = "[";
        for (const auto& child : parent.getChildrenUnmodifiable())
            text += (text.size() > 1 ? " " : "") + child->getId();
        return text + "]";
    }
    const char* truth(bool value) { return value ? "true" : "false"; }
    std::string trimmed(std::string text)
    {
        while (!text.empty() && text.back() == ' ')
            text.pop_back();
        return text;
    }
}

class SceneGraphLikeJavaFX : public cnaui::test::UiTest
{
protected:
    std::shared_ptr<std::string> shared = std::make_shared<std::string>();
    std::string& log = *shared;
    std::vector<cnaui::util::Subscription> kept;
    std::map<std::string, int> seen;
    std::map<std::string, std::string> known;
    void TearDown() override
    {
        for (auto& subscription : kept)
            subscription.unsubscribe();
        kept.clear();
        UiTest::TearDown();
    }
    template <typename T>
    std::shared_ptr<T> named(std::shared_ptr<T> node, const std::string& name)
    {
        node->setId(name);
        const auto out = shared;
        kept.push_back(node->parentProperty().subscribe([out, name](Parent* const& a, Parent* const& b) { *out += name + ".parent " + id(a) + "->" + id(b) + " "; }));
        kept.push_back(node->sceneProperty().subscribe([out, name](Scene* const& a, Scene* const& b) { *out += name + ".scene " + (a ? "set" : "null") + "->" + (b ? "set" : "null") + " "; }));
        kept.push_back(node->disabledProperty().subscribe([out, name](const bool&, const bool& value) { *out += name + ".disabled=" + truth(value) + " "; }));
        kept.push_back(node->focusedProperty().subscribe([out, name](const bool&, const bool& value) { *out += name + ".focused=" + truth(value) + " "; }));
        return node;
    }
    void step(const std::string& name, const std::function<void()>& action)
    {
        log.clear();
        try
        {
            action();
        }
        catch (const std::exception&)
        {
            log += "!Exception ";
        }
        const std::string first = trimmed(log);
        log.clear();
        for (int i = 0; i < 3; ++i)
            frame();
        const std::string later = trimmed(log);
        const std::string ours = (first.empty() ? "nothing" : first) + (later.empty() ? "" : " || " + later);
        std::string expected = javafx(name, seen[name]++);
        for (const char* error : {"!IllegalArgumentException", "!NullPointerException"})
            if (const auto at = expected.find(error); at != std::string::npos)
                expected.replace(at, std::string(error).size(), "!Exception");
        if (const auto different = known.find(name); different != known.end())
            EXPECT_EQ(ours, different->second) << name << ", where JavaFX has: " << expected;
        else
            EXPECT_EQ(ours, expected) << name;
    }
};

TEST_F(SceneGraphLikeJavaFX, PlacesDisablingAndFocus)
{
    auto a = named(std::make_shared<Pane>(), "a"), b = named(std::make_shared<Pane>(), "b");
    auto g = named(std::make_shared<Group>(), "g");
    auto r = named(std::make_shared<Rectangle>(10, 10), "r"), s = named(std::make_shared<Rectangle>(5, 5), "s");
    auto one = named(std::make_shared<Button>("1"), "one"), two = named(std::make_shared<Button>("2"), "two"), three = named(std::make_shared<Button>("3"), "three");
    auto field = named(std::make_shared<TextField>(), "field");
    auto root = named(std::make_shared<VBox>(), "root");
    root->getChildren().addAll({a, b, g, one, two, three, field});
    show(root, 300, 300);
    const auto out = shared;
    kept.push_back(scene->focusOwnerProperty().subscribe([out](Node* const& x, Node* const& y) { *out += "owner " + id(x) + "->" + id(y) + " "; }));
    for (int i = 0; i < 3; ++i)
        frame();
    EXPECT_EQ(scene->getFocusOwner(), one.get()); // the first node that the focus may go to

    step("add r to a", [&] { a->getChildren().add(r); });
    step("add r to a again", [&] { a->getChildren().add(r); });
    step("children of a", [&] { log += kids(*a); });
    step("add r to b", [&] {
        b->getChildren().add(r);
        log += "| a " + kids(*a) + " b " + kids(*b);
    });
    step("add r to the group", [&] {
        g->getChildren().add(r);
        log += "| b " + kids(*b) + " g " + kids(*g);
    });
    step("add a to itself", [&] { a->getChildren().add(a); });
    step("add root to a", [&] { a->getChildren().add(root); });
    step("add b to a, a to b", [&] {
        a->getChildren().add(b);
        log += "| ";
        b->getChildren().add(a);
    });
    step("children", [&] { log += "root " + kids(*root) + " a " + kids(*a) + " b " + kids(*b); });
    step("b back to the root", [&] { root->getChildren().add(1, b); });
    step("setAll with a duplicate", [&] { a->getChildren().setAll({s, s}); });
    step("children of a after it", [&] { log += kids(*a); });
    step("add null", [&] { a->getChildren().add(nullptr); });
    step("clip r with s", [&] {
        a->getChildren().setAll({s});
        log.clear();
        r->setClip(s);
        log += "| a " + kids(*a) + " clip " + id(r->getClip().get()) + " parent of s " + id(s->getParent());
    });
    step("clip r with itself", [&] { r->setClip(r); });
    step("s as clip of two", [&] {
        a->getChildren().clear();
        log.clear();
        r->setClip(s);
        log += "| ";
        one->setClip(s);
        log += "| r " + id(r->getClip().get()) + " one " + id(one->getClip().get());
    });
    step("add a clip to a parent", [&] {
        a->getChildren().add(s);
        log += "| " + kids(*a) + " clip of r " + id(r->getClip().get());
    });
    step("clear clips", [&] {
        r->setClip(nullptr);
        one->setClip(nullptr);
        a->getChildren().clear();
    });
    step("a child as the root of a scene", [&] {
        Scene second(std::make_shared<Pane>());
        log.clear();
        second.setRoot(b);
        log += "| root " + kids(*root) + " second " + id(second.getRoot().get());
    });
    step("children of the root", [&] { log += kids(*root); });
    step("scene root to null", [&] {
        Scene lone(std::make_shared<Pane>());
        lone.setRoot(nullptr);
    });
    step("toFront, toBack", [&] {
        one->toBack();
        log += kids(*root) + " ";
        one->toFront();
        log += kids(*root) + " ";
        root->getChildren().remove(one);
        root->getChildren().add(2, one);
        log += kids(*root);
    });
    step("toFront of the last", [&] { root->getChildren().get(root->getChildren().size() - 1)->toFront(); });

    step("disable the root", [&] { root->setDisable(true); });
    step("states", [&] {
        log += std::string("root ") + truth(root->isDisable()) + "/" + truth(root->isDisabled()) + " one " + truth(one->isDisable()) + "/" + truth(one->isDisabled()) + " owner " +
               id(scene->getFocusOwner());
    });
    step("disable one under a disabled root", [&] { one->setDisable(true); });
    step("enable the root", [&] { root->setDisable(false); });
    step("enable one", [&] { one->setDisable(false); });
    step("add a node to a disabled parent", [&] {
        a->setDisable(true);
        log.clear();
        a->getChildren().add(r);
        log += std::string("| r ") + truth(r->isDisabled());
        a->getChildren().clear();
        log += std::string(" then ") + truth(r->isDisabled());
        a->setDisable(false);
    });

    step("request one", [&] { one->requestFocus(); });
    step("request one again", [&] { one->requestFocus(); });
    step("request two", [&] { two->requestFocus(); });
    step("disable the focused", [&] { two->setDisable(true); });
    step("enable it", [&] { two->setDisable(false); });
    step("request a disabled node", [&] {
        three->setDisable(true);
        log.clear();
        three->requestFocus();
        three->setDisable(false);
    });
    step("request an invisible node", [&] {
        three->setVisible(false);
        log.clear();
        three->requestFocus();
        three->setVisible(true);
    });
    step("request a node that is not traversable", [&] {
        three->setFocusTraversable(false);
        log.clear();
        three->requestFocus();
        three->setFocusTraversable(true);
    });
    step("request a shape", [&] {
        a->getChildren().add(r);
        log.clear();
        r->requestFocus();
    });
    step("request a pane", [&] { a->requestFocus(); });
    step("hide the focused", [&] {
        two->requestFocus();
        log.clear();
        two->setVisible(false);
    });
    step("show it", [&] { two->setVisible(true); });
    step("remove the focused", [&] {
        two->requestFocus();
        log.clear();
        root->getChildren().remove(two);
    });
    step("states", [&] { log += std::string("two focused ") + truth(two->isFocused()) + " owner " + id(scene->getFocusOwner()); });
    step("add it again", [&] { root->getChildren().add(two); });
    step("request before the scene", [&] {
        auto lone = named(std::make_shared<Button>("l"), "lone");
        lone->requestFocus();
        log += "| ";
        root->getChildren().add(lone);
        log += "| owner " + id(scene->getFocusOwner());
    });
    step("disable the parent of the focused", [&] {
        field->requestFocus();
        log.clear();
        root->setDisable(true);
    });
    step("enable the parent", [&] { root->setDisable(false); });
    field->requestFocus();
    EXPECT_TRUE(field->isFocusWithin());
    EXPECT_FALSE(one->isFocusWithin());
}

// JavaFX 21, tools/javafx-probes/SceneRootLab.java (sceneroot-fx.txt): what a scene does with a root that is null, the root
// of another scene or a child elsewhere, what a parent does with the root of a scene as a new child, and a bound root that
// becomes such a node. The exceptions and their messages are those of JavaFX (NullPointerException is std::invalid_argument
// here). Different on purpose: where JavaFX keeps the root that it refused, so that the scene and its old root disagree,
// the scene keeps its old root.
TEST_F(SceneGraphLikeJavaFX, RootsOfScenes)
{
    const char* const javafx = R"fx(new Scene(null)
  NullPointerException: Root cannot be null
new Scene(null, 100, 100)
  NullPointerException: Root cannot be null
x.setRoot(null)
  NullPointerException: Scene's root cannot be null
  after: x.root null, y.root b, a.scene x, a.parent null, b.scene y, b.parent null, c.scene null, c.parent null, root style a true b true
x.setRoot(b), b the root of y
  IllegalArgumentException: Group@…[styleClass=root]is already set as root of another scene
  after: x.root b, y.root b, a.scene x, a.parent null, b.scene y, b.parent null, c.scene null, c.parent null, root style a true b true
new Scene(b), b the root of y
  IllegalArgumentException: Group@…[styleClass=root]is already set as root of another scene
  after: x.root a, y.root b, a.scene x, a.parent null, b.scene y, b.parent null, c.scene null, c.parent null, root style a true b true
y.setRoot(c), c a child of a
  IllegalArgumentException: Group@…is already inside a scene-graph and cannot be set as root
  after: x.root a, y.root c, a.scene x, a.parent null, b.scene y, b.parent null, c.scene x, c.parent a, root style a true b true
b.getChildren().add(a), a the root of x
  no exception
  after: x.root a, y.root b, a.scene y, a.parent b, b.scene y, b.parent null, c.scene null, c.parent null, root style a true b true
c.getChildren().add(a), a the root of x, c in no scene
  no exception
  after: x.root a, y.root b, a.scene null, a.parent c, b.scene y, b.parent null, c.scene null, c.parent null, root style a true b true
bound root, source set to b, the root of y
  no exception
  bound false
  after: x.root b, y.root b, a.scene x, a.parent null, b.scene y, b.parent null, c.scene null, c.parent null, root style a true b true
bound root, source set to null
  no exception
  bound false
  after: x.root null, y.root b, a.scene x, a.parent null, b.scene y, b.parent null, c.scene null, c.parent null, root style a true b true
then x.getRoot()
  root null
  no exception
)fx";
    const char* const cnaui = R"fx(new Scene(null)
  NullPointerException: Root cannot be null
new Scene(null, 100, 100)
  NullPointerException: Root cannot be null
x.setRoot(null)
  NullPointerException: Scene's root cannot be null
  after: x.root a, y.root b, a.scene x, a.parent null, b.scene y, b.parent null, c.scene null, c.parent null, root style a true b true
x.setRoot(b), b the root of y
  IllegalArgumentException: Group@…[styleClass=root]is already set as root of another scene
  after: x.root a, y.root b, a.scene x, a.parent null, b.scene y, b.parent null, c.scene null, c.parent null, root style a true b true
new Scene(b), b the root of y
  IllegalArgumentException: Group@…[styleClass=root]is already set as root of another scene
  after: x.root a, y.root b, a.scene x, a.parent null, b.scene y, b.parent null, c.scene null, c.parent null, root style a true b true
y.setRoot(c), c a child of a
  IllegalArgumentException: Group@…is already inside a scene-graph and cannot be set as root
  after: x.root a, y.root b, a.scene x, a.parent null, b.scene y, b.parent null, c.scene x, c.parent a, root style a true b true
b.getChildren().add(a), a the root of x
  no exception
  after: x.root a, y.root b, a.scene y, a.parent b, b.scene y, b.parent null, c.scene null, c.parent null, root style a true b true
c.getChildren().add(a), a the root of x, c in no scene
  no exception
  after: x.root a, y.root b, a.scene null, a.parent c, b.scene y, b.parent null, c.scene null, c.parent null, root style a true b true
bound root, source set to b, the root of y
  no exception
  bound false
  after: x.root a, y.root b, a.scene x, a.parent null, b.scene y, b.parent null, c.scene null, c.parent null, root style a true b true
bound root, source set to null
  no exception
  bound false
  after: x.root a, y.root b, a.scene x, a.parent null, b.scene y, b.parent null, c.scene null, c.parent null, root style a true b true
then x.getRoot()
  root a
  no exception
)fx";
    std::shared_ptr<Group> a, b, c;
    std::shared_ptr<Scene> x, y;
    std::string out;
    const auto name = [&](const void* o) -> std::string {
        return o == nullptr ? "null" : o == a.get() ? "a" : o == b.get() ? "b" : o == c.get() ? "c" : o == x.get() ? "x" : o == y.get() ? "y" : "?";
    };
    const auto state = [&](const char* step) {
        out += std::string("  ") + step + ": x.root " + name(x->getRoot().get()) + ", y.root " + name(y ? y->getRoot().get() : nullptr) + ", a.scene " + name(a->getScene()) +
               ", a.parent " + name(a->getParent()) + ", b.scene " + name(b->getScene()) + ", b.parent " + name(b->getParent()) + ", c.scene " + name(c->getScene()) +
               ", c.parent " + name(c->getParent()) + ", root style a " + (a->getStyleClass().contains("root") ? "true" : "false") + " b " +
               (b->getStyleClass().contains("root") ? "true" : "false") + "\n";
    };
    const auto attempt = [&](const char* what, const std::function<void()>& action) {
        out += std::string(what) + "\n";
        try
        {
            action();
            out += "  no exception\n";
        }
        catch (const std::invalid_argument& e)
        {
            std::string message = e.what();
            const bool null = message.find("cannot be null") != std::string::npos;
            const auto at = message.find('@');
            if (at != std::string::npos)
                message = message.substr(0, at) + "@…" + message.substr(message.find_first_not_of("0123456789abcdef", at + 1));
            out += std::string("  ") + (null ? "NullPointerException" : "IllegalArgumentException") + ": " + message + "\n";
        }
    };
    const auto fresh = [&] {
        a = std::make_shared<Group>();
        b = std::make_shared<Group>();
        c = std::make_shared<Group>();
        x = std::make_shared<Scene>(a);
        y = std::make_shared<Scene>(b);
    };
    a = std::make_shared<Group>();
    b = std::make_shared<Group>();
    c = std::make_shared<Group>();
    attempt("new Scene(null)", [] { Scene s(nullptr); });
    attempt("new Scene(null, 100, 100)", [] { Scene s(nullptr, 100, 100); });
    fresh();
    attempt("x.setRoot(null)", [&] { x->setRoot(nullptr); });
    state("after");
    fresh();
    attempt("x.setRoot(b), b the root of y", [&] { x->setRoot(b); });
    state("after");
    fresh();
    attempt("new Scene(b), b the root of y", [&] { Scene s(b); });
    state("after");
    fresh();
    a->getChildren().add(c);
    attempt("y.setRoot(c), c a child of a", [&] { y->setRoot(c); });
    state("after");
    fresh();
    attempt("b.getChildren().add(a), a the root of x", [&] { b->getChildren().add(a); });
    state("after");
    fresh();
    attempt("c.getChildren().add(a), a the root of x, c in no scene", [&] { c->getChildren().add(a); });
    state("after");
    fresh();
    cnaui::beans::property::Property<std::shared_ptr<Parent>> source(a);
    x->rootProperty().bind(source);
    attempt("bound root, source set to b, the root of y", [&] { source.set(b); });
    out += std::string("  bound ") + (x->rootProperty().isBound() ? "true" : "false") + "\n";
    state("after");
    fresh();
    cnaui::beans::property::Property<std::shared_ptr<Parent>> nothing(a);
    x->rootProperty().bind(nothing);
    attempt("bound root, source set to null", [&] { nothing.set(nullptr); });
    out += std::string("  bound ") + (x->rootProperty().isBound() ? "true" : "false") + "\n";
    state("after");
    attempt("then x.getRoot()", [&] { out += "  root " + name(x->getRoot().get()) + "\n"; });
    EXPECT_EQ(out, cnaui);
    EXPECT_NE(std::string(cnaui), std::string(javafx)); // the differences are on purpose, see above
}

// A scene that goes away leaves alone its former root when that has become the child of another parent since, as it
// is then in the scene of that parent; a parent that goes away leaves its children as if they had been removed.
TEST_F(SceneGraphLikeJavaFX, WhatGoesAwayLeavesConsistent)
{
    auto a = std::make_shared<Group>(), b = std::make_shared<Group>();
    Scene y(b);
    {
        Scene x(a);
        b->getChildren().add(a);
        EXPECT_EQ(a->getScene(), &y);
    }
    EXPECT_EQ(a->getParent(), b.get());
    EXPECT_EQ(a->getScene(), &y);
    {
        auto replaced = std::make_shared<Group>(), next = std::make_shared<Group>();
        Scene x(replaced);
        b->getChildren().add(replaced); // now in y, while x still names it as root
        x.setRoot(next);
        EXPECT_EQ(replaced->getScene(), &y);
        EXPECT_EQ(replaced->getParent(), b.get());
    }

    auto child = std::make_shared<Group>();
    {
        auto parent = std::make_shared<Group>(child);
        parent->setDisable(true);
        parent->setNodeOrientation(cnaui::geometry::NodeOrientation::RIGHT_TO_LEFT);
        Scene z(parent);
        EXPECT_TRUE(child->isDisabled());
        EXPECT_EQ(child->getEffectiveNodeOrientation(), cnaui::geometry::NodeOrientation::RIGHT_TO_LEFT);
        z.setRoot(std::make_shared<Group>());
    }
    EXPECT_EQ(child->getParent(), nullptr);
    EXPECT_EQ(child->getScene(), nullptr);
    EXPECT_FALSE(child->isDisable());
    EXPECT_FALSE(child->isDisabled());
    EXPECT_EQ(child->getEffectiveNodeOrientation(), cnaui::geometry::NodeOrientation::LEFT_TO_RIGHT);
}
