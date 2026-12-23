// SPDX-License-Identifier: MIT
// What lookup() and lookupAll() find, next to JavaFX 21 (~/deps/cnaui-javafx-probes/LookupLab.java). Its output stands
// below: for every selector the first node, all nodes in the order of the tree, and what the scene finds.
#include "UiFixture.hpp"

#include <algorithm>
#include <map>

#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/CheckBox.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/control/ListView.hpp"
#include "CNAUI/scene/control/TextField.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/scene/text/Text.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;

namespace
{
    const char* const JAVAFX = R"fx(
# root.lookup / lookupAll / scene.lookup
'#ok': Button#ok | 11 [Button#ok] | Button#ok
'#nothing': null | 2 [] | null
'.button': Button#ok | 27 [Button#ok, Button'Cancel'] | Button#ok
'.primary': Button#ok | 11 [Button#ok] | Button#ok
'.secondary.wide': Button'Cancel' | 16 [Button'Cancel'] | Button'Cancel'
'.wide.secondary': Button'Cancel' | 16 [Button'Cancel'] | Button'Cancel'
'.bar': HBox#buttons | 29 [HBox#buttons, VBoxbar inner] | HBox#buttons
'.bar .button': Button#ok | 27 [Button#ok, Button'Cancel'] | Button#ok
'.bar > .button': Button#ok | 27 [Button#ok, Button'Cancel'] | Button#ok
'#root > .button': null | 2 [] | null
'#root .button': Button#ok | 27 [Button#ok, Button'Cancel'] | Button#ok
'VBox': VBox#root | 26 [VBox#root, VBoxbar inner] | VBox#root
'HBox': HBox#buttons | 14 [HBox#buttons] | HBox#buttons
'Button': Button#ok | 27 [Button#ok, Button'Cancel'] | Button#ok
'Button.primary': Button#ok | 11 [Button#ok] | Button#ok
'Label': Label#title | 26 [Label#title, Label'Deep'] | Label#title
'Text': Text'text' | 28 [Text'text', Text'in group'] | Text'text'
'.label': Label#title | 26 [Label#title, Label'Deep'] | Label#title
'.text': LabeledText'Title' | 186 [LabeledText'Title', LabeledText'OK', LabeledText'Cancel', Text'text', LabeledText'Deep', LabeledText'Check', LabeledText'a', LabeledText'b', LabeledText'', LabeledText'', LabeledText''] | LabeledText'Title'
'#buttons Button': Button#ok | 27 [Button#ok, Button'Cancel'] | Button#ok
'#buttons > #ok': Button#ok | 11 [Button#ok] | Button#ok
'.bar .label': Label'Deep' | 13 [Label'Deep'] | Label'Deep'
'.inner > .label': Label'Deep' | 13 [Label'Deep'] | Label'Deep'
'.check-box': CheckBox'Check' | 17 [CheckBox'Check'] | CheckBox'Check'
'.check-box:selected': CheckBox'Check' | 17 [CheckBox'Check'] | CheckBox'Check'
'.check-box:hover': CheckBox'Check' | 17 [CheckBox'Check'] | CheckBox'Check'
':selected': VBox#root | 941 [VBox#root, Label#title, LabeledText'Title', HBox#buttons, Button#ok, LabeledText'OK', Button'Cancel', LabeledText'Cancel', TextField#field, Pane, Path, Text'text', Group, Path, Groupholder, Rectangle#rect, Text'in group', VBoxbar inner, Label'Deep', LabeledTe... | VBox#root
':disabled': VBox#root | 941 [VBox#root, Label#title, LabeledText'Title', HBox#buttons, Button#ok, LabeledText'OK', Button'Cancel', LabeledText'Cancel', TextField#field, Pane, Path, Text'text', Group, Path, Groupholder, Rectangle#rect, Text'in group', VBoxbar inner, Label'Deep', LabeledTe... | VBox#root
'.text-field:disabled': TextField#field | 17 [TextField#field] | TextField#field
'#field': TextField#field | 17 [TextField#field] | TextField#field
'*': VBox#root | 941 [VBox#root, Label#title, LabeledText'Title', HBox#buttons, Button#ok, LabeledText'OK', Button'Cancel', LabeledText'Cancel', TextField#field, Pane, Path, Text'text', Group, Path, Groupholder, Rectangle#rect, Text'in group', VBoxbar inner, Label'Deep', LabeledTe... | VBox#root
'.holder > *': Rectangle#rect | 32 [Rectangle#rect, Text'in group'] | Rectangle#rect
'Group': Group | 39 [Group, Groupholder, Groupsheet, Group] | Group
'Rectangle': Rectangle#rect | 16 [Rectangle#rect] | Rectangle#rect
'.shape': Rectangle#rect | 16 [Rectangle#rect] | Rectangle#rect
'#rect': Rectangle#rect | 16 [Rectangle#rect] | Rectangle#rect
'.list-view': ListView#list | 15 [ListView#list] | ListView#list
'.list-cell': 'a' | 97 ['a', 'b', cell indexed-cell list-cell, cell indexed-cell list-cell, cell indexed-cell list-cell] | 'a'
'.list-view .list-cell': 'a' | 97 ['a', 'b', cell indexed-cell list-cell, cell indexed-cell list-cell, cell indexed-cell list-cell] | 'a'
'#list .text': LabeledText'a' | 77 [LabeledText'a', LabeledText'b', LabeledText'', LabeledText'', LabeledText''] | LabeledText'a'
'.root': VBox#root | 11 [VBox#root] | VBox#root
'#root': VBox#root | 11 [VBox#root] | VBox#root
'.button, .label': null | 2 [] | null
' .button ': Button#ok | 27 [Button#ok, Button'Cancel'] | Button#ok
'.BUTTON': null | 2 [] | null
'button': null | 2 [] | null
'#OK': null | 2 [] | null
'.bar  >  .button': Button#ok | 27 [Button#ok, Button'Cancel'] | Button#ok
'.bar>.button': Button#ok | 27 [Button#ok, Button'Cancel'] | Button#ok
'#buttons.bar': HBox#buttons | 14 [HBox#buttons] | HBox#buttons
'HBox#buttons': null | 2 [] | null
'HBox.bar#buttons': null | 2 [] | null
'.bar .button .text': LabeledText'OK' | 38 [LabeledText'OK', LabeledText'Cancel'] | LabeledText'OK'
'VBox > HBox > Button': Button#ok | 27 [Button#ok, Button'Cancel'] | Button#ok
'#title .text': LabeledText'Title' | 20 [LabeledText'Title'] | LabeledText'Title'
'.box': StackPanebox | 14 [StackPanebox] | StackPanebox
'': null | 2 [] | null
'.': ArrayIndexOutOfBoundsException | 30 ArrayIndexOutOfBoundsException | ArrayIndexOutOfBoundsException
'#': VBox#root | 941 [VBox#root, Label#title, LabeledText'Title', HBox#buttons, Button#ok, LabeledText'OK', Button'Cancel', LabeledText'Cancel', TextField#field, Pane, Path, Text'text', Group, Path, Groupholder, Rectangle#rect, Text'in group', VBoxbar inner, Label'Deep', LabeledTe... | VBox#root
'>': null | 2 [] | null
'.a..b': null | 2 [] | null
'#ok#ok': null | 2 [] | null
# elsewhere
buttons.lookup(.button): Button#ok all [Button#ok, Button'Cancel']
buttons.lookup(.bar): HBox#buttons all [HBox#buttons]
buttons.lookup(#root): null buttons.lookup(#title): null
ok.lookup(#ok): Button#ok ok.lookup(.button): Button#ok ok.lookup(.text): LabeledText'OK' ok.lookupAll(*): [Button#ok, LabeledText'OK']
rect.lookup(#rect): Rectangle#rect rect.lookup(.shape): Rectangle#rect rect.lookup(Rectangle): Rectangle#rect rect.lookupAll(.x): []
detached.lookup(#detached): Label#detached detached.lookup(.label): Label#detached detached.lookup(.text): null
lookup(null): null lookupAll(null): []
type selectors: VBox Button Rectangle Group ListView Text Region Pane LookupLab$1
pseudo classes: check [selected, determinate] field [disabled] ok [] root [focus-within]
style classes: button primary root shape list-view     image-view
toString: Button[id=ok, styleClass=button primary]'OK' | VBox[id=root, styleClass=root] | Rectangle[id=rect, x=0.0, y=0.0, width=10.0, height=10.0, fill=0x000000ff] | Label@X[styleClass=label]'x' | Pane@X | Text[text="t", x=0.0, y=0.0, alignment=LEFT, origin=BASELINE, boundsType=LOGICAL, font=Font[name=System Regular, family=System, style=Regular, size=13.0], fontSmoothingType=GRAY, fill=0x000000ff] | Group@X[styleClass=holder]
)fx";

    /// The line of a selector: "first | count [all] | first of the scene".
    std::string javafx(const std::string& selector)
    {
        const std::string all = JAVAFX, start = "\n'" + selector + "': ";
        const auto at = all.find(start);
        if (at == std::string::npos)
            return "(JavaFX has no line for " + selector + ")";
        return all.substr(at + start.size(), all.find('\n', at + 1) - at - start.size());
    }
    std::string name(const Node* node)
    {
        if (node == nullptr)
            return "null";
        const std::string type(node->getTypeSelector());
        if (!node->getId().empty())
            return type + "#" + node->getId();
        if (const auto* labeled = dynamic_cast<const Labeled*>(node); labeled != nullptr && !labeled->getText().empty())
            return type + "'" + labeled->getText() + "'";
        if (const auto* text = dynamic_cast<const text::Text*>(node))
            return type + "'" + text->getText() + "'";
        std::string classes;
        for (const auto& one : node->getStyleClass())
            classes += (classes.empty() ? "" : " ") + one;
        return type + classes;
    }
    std::string names(const std::vector<NodePtr>& all)
    {
        std::string result = "[";
        for (const auto& node : all)
            result += (result.size() > 1 ? ", " : "") + name(node.get());
        return result + "]";
    }
}

class LookupLikeJavaFX : public cnaui::test::UiTest
{
};

TEST_F(LookupLikeJavaFX, Selectors)
{
    auto ok = std::make_shared<Button>("OK");
    ok->setId("ok");
    ok->getStyleClass().add("primary");
    auto cancel = std::make_shared<Button>("Cancel");
    cancel->getStyleClass().addAll("secondary", "wide");
    auto title = std::make_shared<Label>("Title");
    title->setId("title");
    auto check = std::make_shared<CheckBox>("Check");
    check->setSelected(true);
    auto field = std::make_shared<TextField>("text");
    field->setId("field");
    field->setDisable(true);
    auto buttons = std::make_shared<HBox>(ok, cancel);
    buttons->setId("buttons");
    buttons->getStyleClass().add("bar");
    auto rect = std::make_shared<shape::Rectangle>(10, 10);
    rect->setId("rect");
    rect->getStyleClass().add("shape");
    auto group = std::make_shared<Group>(rect, std::make_shared<text::Text>("in group"));
    group->getStyleClass().add("holder");
    auto inner = std::make_shared<VBox>(std::make_shared<Label>("Deep"), check);
    inner->getStyleClass().addAll("bar", "inner");
    auto list = std::make_shared<ListView<std::string>>();
    list->getItems().addAll("a", "b");
    list->setId("list");
    list->setPrefHeight(80);
    auto root = std::make_shared<VBox>(title, buttons, field, group, inner, list);
    root->setId("root");
    auto detached = std::make_shared<Label>("Detached");
    detached->setId("detached");
    show(root, 300, 400);
    frame();

    // Selectors whose answers are nodes of the program; the inner parts of controls have other classes here.
    for (const char* selector : {"#ok", "#nothing", ".button", ".primary", ".secondary.wide", ".wide.secondary", ".bar", ".bar .button", ".bar > .button", "#root > .button", "#root .button", "VBox", "HBox",
                                 "Button", "Button.primary", "Label", ".label", "#buttons Button", "#buttons > #ok", ".bar .label", ".inner > .label", ".check-box", ".check-box:selected",
                                 ".check-box:hover", ".text-field:disabled", "#field", ".holder > *", "Rectangle", ".shape", "#rect", ".list-view", ".root", "#root", " .button ", ".BUTTON",
                                 "button", "#OK", ".bar  >  .button", ".bar>.button", "#buttons.bar", "VBox > HBox > Button", "", ">", ".a..b"})
    {
        const std::string all = names(root->lookupAll(selector));
        EXPECT_EQ(name(root->lookup(selector).get()) + " | " + std::to_string(all.size()) + " " + all + " | " + name(scene->lookup(selector).get()), javafx(selector)) << "'" << selector << "'";
    }
    // Several selectors with commas between them find the nodes of all of them; JavaFX finds nothing then.
    EXPECT_EQ(names(root->lookupAll(".button, .label")), "[Label#title, Button#ok, Button'Cancel', Label'Deep']");
    // From other places: a node finds itself and what is inside of it, never what is around it.
    EXPECT_EQ(name(buttons->lookup(".button").get()) + " all " + names(buttons->lookupAll(".button")), "Button#ok all [Button#ok, Button'Cancel']");
    EXPECT_EQ(name(buttons->lookup(".bar").get()) + " all " + names(buttons->lookupAll(".bar")), "HBox#buttons all [HBox#buttons]");
    EXPECT_EQ(buttons->lookup("#root"), nullptr);
    EXPECT_EQ(buttons->lookup("#title"), nullptr);
    EXPECT_EQ(ok->lookup("#ok"), ok);
    EXPECT_EQ(ok->lookup(".button"), ok);
    EXPECT_NE(ok->lookup(".text"), nullptr);
    EXPECT_EQ(rect->lookup("#rect"), rect);
    EXPECT_EQ(rect->lookup(".shape"), rect);
    EXPECT_EQ(rect->lookup("Rectangle"), rect);
    EXPECT_TRUE(rect->lookupAll(".x").empty());
    EXPECT_EQ(detached->lookup("#detached"), detached); // without a scene too
    EXPECT_EQ(detached->lookup(".label"), detached);
    // A pseudo class in a selector does not narrow the search, as in JavaFX: everything is found.
    EXPECT_EQ(root->lookup(":selected"), root);
    EXPECT_EQ(root->lookup("*"), root);
    EXPECT_GT(root->lookupAll("*").size(), 15U);
    EXPECT_EQ(root->lookupAll(":disabled").size(), root->lookupAll("*").size());
    EXPECT_EQ(names(root->lookupAll(".holder > *")), "[Rectangle#rect, Text'in group']");

    // What else the nodes tell of themselves, as JavaFX prints it.
    const auto states = [](const Node& node) {
        std::vector<std::string> all;
        for (const auto& state : node.getPseudoClassStates())
            if (!state.getPseudoClassName().starts_with("focus")) // who has the focus depends on the window
                all.emplace_back(state.getPseudoClassName());
        std::ranges::sort(all);
        std::string result = "[";
        for (const auto& one : all)
            result += (result.size() > 1 ? ", " : "") + one;
        return result + "]";
    };
    EXPECT_EQ(states(*check), "[determinate, selected]"); // JavaFX: [selected, determinate]
    EXPECT_EQ(states(*field), "[disabled]");
    EXPECT_EQ(states(*ok), "[]");
    const auto classes = [](const Node& node) {
        std::string result;
        for (const auto& one : node.getStyleClass())
            result += (result.empty() ? "" : " ") + one;
        return result;
    };
    EXPECT_EQ(classes(*ok) + "|" + classes(*root) + "|" + classes(*rect) + "|" + classes(*list) + "|" + classes(text::Text()) + "|" + classes(Group()) + "|" + classes(Pane()) + "|" + classes(Region()),
              "button primary|root|shape|list-view||||");
    EXPECT_EQ(std::string(root->getTypeSelector()) + " " + std::string(ok->getTypeSelector()) + " " + std::string(rect->getTypeSelector()) + " " + std::string(group->getTypeSelector()) + " " +
                  std::string(list->getTypeSelector()) + " " + std::string(text::Text().getTypeSelector()) + " " + std::string(Region().getTypeSelector()) + " " + std::string(Pane().getTypeSelector()),
              "VBox Button Rectangle Group ListView Text Region Pane");
    // As JavaFX writes nodes; the number of a node without an identifier is its own.
    const auto plain = [](const std::string& text) {
        const auto at = text.find('@');
        if (at == std::string::npos)
            return text;
        auto end = at + 1;
        while (end < text.size() && std::isxdigit(static_cast<unsigned char>(text[end])) != 0)
            ++end;
        return text.substr(0, at) + "@X" + text.substr(end);
    };
    EXPECT_EQ(ok->toString(), "Button[id=ok, styleClass=button primary]'OK'");
    EXPECT_EQ(root->toString(), "VBox[id=root, styleClass=root]");
    EXPECT_EQ(plain(Label("x").toString()), "Label@X[styleClass=label]'x'");
    EXPECT_EQ(plain(Pane().toString()), "Pane@X");
    EXPECT_EQ(plain(group->toString()), "Group@X[styleClass=holder]");
    EXPECT_NE(Pane().toString(), plain(Pane().toString()));
}
