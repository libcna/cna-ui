// SPDX-License-Identifier: MIT
// The events of tree items, next to JavaFX 21 (~/deps/cnaui-javafx-probes/TreeItemLab.java): what is reported where,
// step by step. Its output stands below.
#include <gtest/gtest.h>

#include <functional>
#include <map>

#include "CNAUI/scene/control/TreeItem.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"

using namespace cnaui::scene::control;

namespace
{
    const char* const JAVAFX = R"fx(
state: leaf false false true expanded false parent a null siblings b null null a null a2 c a
expand root: root:expanded(root from root exp)
expand a: a:expanded(a from a exp) root:expanded(a from a exp) a.expanded true
expand a again: nothing
collapse a: a:collapsed(a from a col) root:collapsed(a from a col) a.expanded false
expand c (a leaf): nothing
collapse c: nothing
value of a1: a1:value(A1 from A1 new A1) a:value(A1 from A1 new A1) root:value(A1 from A1 new A1)
same value: nothing
value back: a1:value(a1 from a1 new a1) a:value(a1 from a1 new a1) root:value(a1 from a1 new a1)
add to a: a:children(a from a +[a3]) root:children(a from a +[a3])
add two to c: c.leaf false root:children(c from c +[c1, c2])
remove a2: a:children(a from a -[a2]) root:children(a from a -[a2])
set in a: a1.parent a->null a:children(a from a +[new] -[a1]) root:children(a from a +[new] -[a1])
put a1 back at 0: a1.parent null->a a:children(a from a +[a1]) root:children(a from a +[a1])
move a1 to b: a1.parent a->b root:children(b from b +[a1])
state: a [a1, new, a3] b [b1, a1] parent of a1 b
add a1 to b twice: root:children(b from b +[a1])
state: b [b1, a1, a1]
sort a: a:children(a from a +[z, m, k] -[a1, new, a3]) root:children(a from a +[z, m, k] -[a1, new, a3]) | a:children(a from a perm) root:children(a from a perm)
clear a: a.leaf true a:children(a from a -[k, m, z]) root:children(a from a -[k, m, z])
remove a from root: root:children(root from root -[a])
change the removed a: a.leaf false a:children(a from a +[late]) a:expanded(a from a exp) a.expanded true
graphic: root:graphic(b from b)
setAll in root: root:children(root from root +[x, y] -[b, c])
state: parent of b null parent of c null leaf root false
clear root: root:children(root from root -[x, y])
state: leaf root true expanded true
toString: TreeItem [ value: r ] | TreeItem [ value: null ]
)fx";

    using Item = TreeItem<std::string>;
    using ItemPtr = std::shared_ptr<Item>;

    /// The lines of JavaFX in their order; the states have no name of their own.
    std::vector<std::pair<std::string, std::string>> javafx()
    {
        std::vector<std::pair<std::string, std::string>> result;
        const std::string all = JAVAFX;
        for (std::size_t from = 0; from < all.size();)
        {
            auto to = all.find('\n', from);
            if (to == std::string::npos)
                to = all.size();
            const std::string line = all.substr(from, to - from);
            from = to + 1;
            if (const auto colon = line.find(": "); colon != std::string::npos)
                result.emplace_back(line.substr(0, colon), line.substr(colon + 2));
        }
        return result;
    }
    std::string name(const Item* item) { return item != nullptr ? item->getValue() : std::string("null"); }
    std::string name(const ItemPtr& item) { return name(item.get()); }
    std::string names(const std::vector<ItemPtr>& all)
    {
        std::string result = "[";
        for (const auto& item : all)
            result += (result.size() > 1 ? ", " : "") + name(item);
        return result + "]";
    }
    ItemPtr item(const std::string& value, std::initializer_list<ItemPtr> children = {})
    {
        auto result = std::make_shared<Item>(value);
        for (const auto& child : children)
            result->getChildren().add(child);
        return result;
    }
    std::string truth(bool value) { return value ? "true" : "false"; }
}

TEST(TreeItemsLikeJavaFX, Events)
{
    const auto log = std::make_shared<std::string>();
    std::vector<std::pair<std::string, std::string>> ours;
    const auto step = [&](const std::string& title, const std::function<void()>& action) {
        log->clear();
        action();
        while (!log->empty() && log->back() == ' ')
            log->pop_back();
        ours.emplace_back(title, log->empty() ? "nothing" : *log);
    };
    const auto kind = [](const auto& type) {
        const auto is = [&](const auto& other) { return static_cast<const void*>(&type) == static_cast<const void*>(&other); };
        return is(Item::branchExpandedEvent())            ? "expanded"
               : is(Item::branchCollapsedEvent())         ? "collapsed"
               : is(Item::childrenModificationEvent())    ? "children"
               : is(Item::valueChangedEvent())            ? "value"
               : is(Item::graphicChangedEvent())          ? "graphic"
               : is(Item::expandedItemCountChangeEvent()) ? "count"
                                                          : "notification";
    };
    std::vector<cnaui::util::Subscription> kept;
    const auto watch = [&](const std::string& tag, const ItemPtr& watched) {
        kept.push_back(watched->addEventHandler(Item::treeNotificationEvent(), [log, tag, kind](Item::TreeModificationEvent& e) {
            *log += tag + ":" + kind(e.getEventType()) + "(" + name(e.getTreeItem()) + " from " + name(e.getSource());
            if (e.wasAdded())
                *log += " +" + names(e.getAddedChildren());
            if (e.wasRemoved())
                *log += " -" + names(e.getRemovedChildren());
            if (e.wasPermutated())
                *log += " perm";
            if (e.wasExpanded())
                *log += " exp";
            if (e.wasCollapsed())
                *log += " col";
            if (std::string(kind(e.getEventType())) == "value")
                *log += " new " + e.getNewValue();
            *log += ") ";
        }));
    };
    const auto a1 = item("a1"), a2 = item("a2"), b1 = item("b1");
    const auto a = item("a", {a1, a2}), b = item("b", {b1}), c = item("c");
    const auto root = item("root", {a, b, c});
    watch("root", root);
    watch("a", a);
    watch("a1", a1);
    kept.push_back(a->expandedProperty().subscribe([log](const bool&, const bool& now) { *log += "a.expanded " + truth(now) + " "; }));
    kept.push_back(a->leafProperty().subscribe([log](const bool&, const bool& now) { *log += "a.leaf " + truth(now) + " "; }));
    kept.push_back(c->leafProperty().subscribe([log](const bool&, const bool& now) { *log += "c.leaf " + truth(now) + " "; }));
    kept.push_back(a1->parentProperty().subscribe([log](Item* const& old, Item* const& now) { *log += "a1.parent " + name(old) + "->" + name(now) + " "; }));
    ours.emplace_back("state", "leaf " + truth(root->isLeaf()) + " " + truth(a->isLeaf()) + " " + truth(c->isLeaf()) + " expanded " + truth(root->isExpanded()) + " parent " + name(a1->getParent()) + " " +
                                   name(root->getParent()) + " siblings " + name(a->nextSibling()) + " " + name(a->previousSibling()) + " " + name(c->nextSibling()) + " " + name(b->previousSibling()) +
                                   " " + name(root->nextSibling()) + " " + name(a2->nextSibling(a1)) + " " + name(a->nextSibling(b)) + " " + name(a->previousSibling(b)));
    step("expand root", [&] { root->setExpanded(true); });
    step("expand a", [&] { a->setExpanded(true); });
    step("expand a again", [&] { a->setExpanded(true); });
    step("collapse a", [&] { a->setExpanded(false); });
    step("expand c (a leaf)", [&] { c->setExpanded(true); });
    step("collapse c", [&] { c->setExpanded(false); });
    step("value of a1", [&] { a1->setValue("A1"); });
    step("same value", [&] { a1->setValue("A1"); });
    step("value back", [&] { a1->setValue("a1"); });
    step("add to a", [&] { a->getChildren().add(item("a3")); });
    step("add two to c", [&] { c->getChildren().addAll(item("c1"), item("c2")); });
    step("remove a2", [&] { a->getChildren().remove(a2); });
    step("set in a", [&] { a->getChildren().set(0, item("new")); });
    step("put a1 back at 0", [&] { a->getChildren().add(0, a1); });
    step("move a1 to b", [&] { b->getChildren().add(a1); });
    ours.emplace_back("state", "a " + names(a->getChildren().asVector()) + " b " + names(b->getChildren().asVector()) + " parent of a1 " + name(a1->getParent()));
    step("add a1 to b twice", [&] { b->getChildren().add(a1); });
    ours.emplace_back("state", "b " + names(b->getChildren().asVector()));
    step("sort a", [&] {
        a->getChildren().setAll({item("z"), item("m"), item("k")});
        *log += "| ";
        a->getChildren().sort([](const ItemPtr& x, const ItemPtr& y) { return x->getValue() < y->getValue(); });
    });
    step("clear a", [&] { a->getChildren().clear(); });
    step("remove a from root", [&] { root->getChildren().remove(a); });
    step("change the removed a", [&] {
        a->getChildren().add(item("late"));
        a->setExpanded(true);
    });
    step("graphic", [&] { b->setGraphic(std::make_shared<cnaui::scene::shape::Rectangle>(1, 1)); });
    step("setAll in root", [&] { root->getChildren().setAll({item("x"), item("y")}); });
    ours.emplace_back("state", "parent of b " + name(b->getParent()) + " parent of c " + name(c->getParent()) + " leaf root " + truth(root->isLeaf()));
    step("clear root", [&] { root->getChildren().clear(); });
    ours.emplace_back("state", "leaf root " + truth(root->isLeaf()) + " expanded " + truth(root->isExpanded()));

    const auto theirs = javafx();
    ASSERT_GE(theirs.size(), ours.size());
    // An item has one parent here: one that is added to another item leaves the first. JavaFX leaves it among the
    // children of both, so the lines that tell of the children of a differ.
    const std::map<std::string, std::string> known = {
        {"move a1 to b", "a1.parent a->null a:children(a from a -[a1]) root:children(a from a -[a1]) a1.parent null->b root:children(b from b +[a1])"},
        {"state 16", "a [new, a3] b [b1, a1] parent of a1 b"},
        {"sort a", "a:children(a from a +[z, m, k] -[new, a3]) root:children(a from a +[z, m, k] -[new, a3]) | a:children(a from a perm) root:children(a from a perm)"},
    };
    for (std::size_t i = 0; i < ours.size(); ++i)
    {
        EXPECT_EQ(ours[i].first, theirs[i].first) << "step " << i;
        const auto different = known.find(ours[i].first == "state" ? "state " + std::to_string(i) : ours[i].first);
        EXPECT_EQ(ours[i].second, different != known.end() ? different->second : theirs[i].second) << ours[i].first << " (" << i << "), where JavaFX has: " << theirs[i].second;
    }
    for (auto& subscription : kept)
        subscription.unsubscribe();
}
