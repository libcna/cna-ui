// SPDX-License-Identifier: MIT
// The change sequences were observed on OpenJFX 21.0.5.
#include <format>

#include <gtest/gtest.h>

#include "CNAUI/collections/FXCollections.hpp"

using namespace cnaui::collections;

namespace
{
    std::string joined(const std::vector<std::string>& items)
    {
        std::string text;
        for (const auto& item : items)
            text += item;
        return text;
    }

    struct Recorder
    {
        explicit Recorder(ObservableList<std::string>& list)
        {
            list.addListener([this](ObservableList<std::string>::Change& c) {
                while (c.next())
                    log += std::format("[{}-{}{}{}{}{} -{} +{}]", c.getFrom(), c.getTo(), c.wasAdded() ? " add" : "",
                                       c.wasRemoved() ? " rem" : "", c.wasReplaced() ? " repl" : "",
                                       c.wasPermutated() ? " perm" : "", joined(c.getRemoved()), joined(c.getAddedSubList()));
                log += ";";
            });
        }
        std::string take() { return std::exchange(log, {}); }
        std::string log;
    };
}

TEST(ObservableList, ReportsLikeJavaFx)
{
    ObservableList<std::string> list{"a", "b", "c", "d", "e"};
    Recorder r(list);
    list.removeAll({"b", "d"});
    EXPECT_EQ(r.take(), "[1-1 rem -b +][2-2 rem -d +];");
    list.set(0, "z");
    EXPECT_EQ(r.take(), "[0-1 add rem repl -a +z];");
    list.setAll("1", "2");
    EXPECT_EQ(r.take(), "[0-2 add rem repl -zce +12];");
    list.setAll("1", "2");
    EXPECT_EQ(r.take(), "[0-2 add rem repl -12 +12];");
    list.setAll("3", "1", "2");
    r.take();
    FXCollections::sort(list);
    EXPECT_EQ(r.take(), "[0-3 perm - +];");
    list.clear();
    EXPECT_EQ(r.take(), "[0-0 rem -123 +];");
    list.clear();
    list.addAll(std::vector<std::string>{});
    EXPECT_EQ(r.take(), "");
    list.addAll("x", "y");
    list.add(1, "w");
    EXPECT_EQ(r.take(), "[0-2 add - +xy];[1-2 add - +w];");
}

TEST(ObservableList, PermutationAndBounds)
{
    ObservableList<int> list{3, 1, 2};
    std::vector<int> moved;
    list.addListener([&](ObservableList<int>::Change& c) {
        while (c.next())
            for (int i = 0; c.wasPermutated() && i < 3; ++i)
                moved.push_back(c.getPermutation(i));
    });
    list.sort();
    EXPECT_EQ(list.asVector(), (std::vector{1, 2, 3}));
    EXPECT_EQ(moved, (std::vector{2, 0, 1}));
    EXPECT_THROW((void)list.get(3), std::out_of_range);
    EXPECT_THROW((void)list.get(-1), std::out_of_range);
    EXPECT_THROW(list.add(5, 1), std::out_of_range);
    EXPECT_THROW(list.permute({0, 0, 1}), std::invalid_argument);
    EXPECT_EQ(list.removeAt(0), 1);
    EXPECT_TRUE(list.remove(3));
    EXPECT_FALSE(list.remove(99));
    EXPECT_EQ(list.indexOf(2), 0);
}

TEST(ObservableList, EachListenerGetsItsOwnCursor)
{
    ObservableList<int> list;
    int a = 0, b = 0;
    list.addListener([&](ObservableList<int>::Change& c) { while (c.next()) a += c.getAddedSize(); });
    list.addListener([&](ObservableList<int>::Change& c) { while (c.next()) b += c.getAddedSize(); });
    list.addAll({1, 2, 3});
    EXPECT_EQ(a, 3);
    EXPECT_EQ(b, 3);
}

TEST(ObservableMap, Changes)
{
    ObservableMap<std::string, int> map;
    std::string log;
    map.addListener([&](const ObservableMap<std::string, int>::Change& c) {
        log += c.getKey() + (c.wasRemoved() ? "-" + std::to_string(c.getValueRemoved()) : "") +
               (c.wasAdded() ? "+" + std::to_string(c.getValueAdded()) : "") + ";";
    });
    map.put("a", 1);
    map.put("a", 1);
    map.put("a", 2);
    map.remove("a");
    EXPECT_FALSE(map.remove("zz"));
    EXPECT_EQ(log, "a+1;a-1+2;a-2;");
}

TEST(ObservableSet, Changes)
{
    auto set = FXCollections::observableSet<int>(1, 2);
    int added = 0, removed = 0;
    set->addListener([&](const ObservableSet<int>::Change& c) { ++(c.wasAdded() ? added : removed); });
    EXPECT_FALSE(set->add(1));
    EXPECT_TRUE(set->add(3));
    set->clear();
    EXPECT_EQ(added, 1);
    EXPECT_EQ(removed, 3);
}

#include "CNAUI/beans/binding/Bindings.hpp"
#include "CNAUI/collections/transformation/FilteredList.hpp"
#include "CNAUI/collections/transformation/SortedList.hpp"

TEST(TransformationListTest, FilterFollowsSourceAndPredicate)
{
    using namespace cnaui::collections;
    auto source = FXCollections::observableArrayList<int>(1, 2, 3, 4, 5, 6);
    transformation::FilteredList<int> even(source, [](int i) { return i % 2 == 0; });
    EXPECT_EQ(even.asVector(), (std::vector<int>{2, 4, 6}));
    int reports = 0;
    even.addListener([&](ObservableList<int>::Change& change) {
        ++reports;
        ASSERT_TRUE(change.next());
        EXPECT_EQ(change.getFrom(), 1);
        EXPECT_EQ(change.getRemoved(), std::vector<int>{4});
    });
    source->remove(4);
    EXPECT_EQ(reports, 1);
    source->add(7);
    EXPECT_EQ(reports, 1);
    EXPECT_EQ(even.getSourceIndex(1), 4);
    EXPECT_EQ(even.getViewIndex(0), -1);
    EXPECT_THROW(even.add(8), std::logic_error);
    EXPECT_THROW(even.sort(), std::logic_error);
    transformation::FilteredList<int> all(source);
    EXPECT_EQ(all.size(), 6);
    all.setPredicate([](int i) { return i > 5; });
    EXPECT_EQ(all.asVector(), (std::vector<int>{6, 7}));
}

TEST(TransformationListTest, SortFollowsSourceAndComparator)
{
    using namespace cnaui::collections;
    auto source = FXCollections::observableArrayList<std::string>("pear", "fig", "apple");
    transformation::SortedList<std::string> sorted(source, std::less<>());
    EXPECT_EQ(sorted.getFirst(), "apple");
    source->add("banana");
    EXPECT_EQ(sorted.asVector(), (std::vector<std::string>{"apple", "banana", "fig", "pear"}));
    sorted.setComparator([](const std::string& a, const std::string& b) { return static_cast<int>(a.size()) - static_cast<int>(b.size()); });
    EXPECT_EQ(sorted.asVector(), (std::vector<std::string>{"fig", "pear", "apple", "banana"}));
    EXPECT_EQ(sorted.getSourceIndex(0), 1);
    sorted.setComparator(nullptr);
    EXPECT_EQ(sorted.asVector(), source->asVector());
}

TEST(FXCollectionsTest, RotateAndReplace)
{
    using namespace cnaui::collections;
    auto list = FXCollections::observableArrayList<int>(1, 2, 3, 1);
    FXCollections::rotate(*list, 1);
    EXPECT_EQ(list->asVector(), (std::vector<int>{1, 1, 2, 3}));
    EXPECT_TRUE(FXCollections::replaceAll(*list, 1, 9));
    EXPECT_EQ(list->asVector(), (std::vector<int>{9, 9, 2, 3}));
}

TEST(BindingsTest, FlatMapFollowsTheInnerValue)
{
    using namespace cnaui::beans::property;
    struct Person
    {
        StringProperty name;
        explicit Person(const char* n) : name(nullptr, "name", n) {}
    };
    auto ann = std::make_shared<Person>("Ann"), bob = std::make_shared<Person>("Bob");
    ObjectProperty<std::shared_ptr<Person>> selected(nullptr, "selected", ann);
    auto name = selected.flatMap([](const std::shared_ptr<Person>& p) { return p ? &p->name : nullptr; });
    StringProperty shown;
    shown.bind(name);
    int changes = 0;
    shown.subscribe([&](const std::string&, const std::string&) { ++changes; });
    EXPECT_EQ(shown.get(), "Ann");
    ann->name.set("Anna");
    EXPECT_EQ(shown.get(), "Anna");
    selected.set(bob);
    EXPECT_EQ(shown.get(), "Bob");
    ann->name.set("Nobody");
    EXPECT_EQ(shown.get(), "Bob");
    selected.set(nullptr);
    EXPECT_EQ(shown.get(), "");
    EXPECT_EQ(changes, 3);
}

TEST(BindingsTest, WhenFormatAndCollections)
{
    using namespace cnaui::beans::property;
    using cnaui::beans::binding::Bindings;
    IntegerProperty value(nullptr, "value", 1);
    BooleanProperty active(nullptr, "active", true);
    auto shown = value.when(active);
    EXPECT_EQ(shown->get(), 1);
    active.set(false);
    value.set(2);
    EXPECT_EQ(shown->get(), 1);
    active.set(true);
    EXPECT_EQ(shown->get(), 2);
    auto text = Bindings::format("{:03} {}", value, "items");
    EXPECT_EQ(text->get(), "002 items");
    value.set(40);
    EXPECT_EQ(text->get(), "040 items");
    cnaui::collections::ObservableList<int> list{5, 6};
    auto size = Bindings::size(list);
    auto second = Bindings::valueAt(list, 1);
    EXPECT_EQ(second->get(), 6);
    list.remove(0, 1);
    EXPECT_EQ(size->get(), 1);
    EXPECT_EQ(second->get(), std::nullopt);
    EXPECT_FALSE(Bindings::isEmpty(list)->get());
}

TEST(ObservableList, ExtractorReportsUpdates) // JavaFX 21
{
    using Name = std::shared_ptr<cnaui::beans::property::StringProperty>;
    const auto name = [](std::string text) { return std::make_shared<cnaui::beans::property::StringProperty>(std::move(text)); };
    const auto list = FXCollections::observableArrayList<Name>([](const Name& n) { return std::vector<cnaui::beans::Observable*>{n.get()}; });
    std::string log;
    list->addListener([&](ObservableList<Name>::Change& c) {
        while (c.next())
            log += std::format("[{}-{}{}{}{}{}]", c.getFrom(), c.getTo(), c.wasUpdated() ? " upd" : "", c.wasAdded() ? " add" : "", c.wasRemoved() ? " rem" : "", c.wasPermutated() ? " perm" : "");
    });
    const auto a = name("a"), b = name("b"), d = name("d");
    list->addAll({d, a, b});
    a->set("a2");
    list->sort([](const Name& x, const Name& y) { return x->get() < y->get(); });
    a->set("a3");
    d->set("d2");
    list->remove(b);
    (void)b->get();
    b->set("not in the list any more");
    EXPECT_EQ(log, "[0-3 add][1-2 upd][0-3 perm][0-1 upd][2-3 upd][1-1 rem]");
    log.clear();
    (void)d->get();
    d->set("d3");
    EXPECT_EQ(log, "[1-2 upd]");

    const auto filled = FXCollections::observableList<Name>({a, b}, [](const Name& n) { return std::vector<cnaui::beans::Observable*>{n.get()}; });
    int updates = 0;
    filled->addListener([&](ObservableList<Name>::Change& c) {
        while (c.next())
            updates += c.wasUpdated();
    });
    (void)b->get();
    b->set("b2");
    EXPECT_EQ(updates, 1);
}

TEST(ObservableList, SeveralElementsAtOnce)
{
    const auto texts = FXCollections::observableArrayList("a", "b"); // the type as Java would infer it
    EXPECT_EQ(texts->get(1), std::string("b"));
    const auto one = std::make_shared<int>(1), two = std::make_shared<int>(2);
    const auto shared = FXCollections::observableArrayList(one, two);
    EXPECT_EQ(shared->get(1), two);
    EXPECT_EQ(FXCollections::observableArrayList(std::vector<int>{1, 2, 3})->size(), 3);
    EXPECT_EQ(FXCollections::observableArrayList<double>(1, 2)->get(0), 1.0);
    ObservableList<int> sizes;
    sizes.addAll(11, 13, 16, 20); // numbers are items, not a place
    EXPECT_EQ(sizes.size(), 4);
    EXPECT_EQ(sizes.get(0), 11);
    ObservableList<std::string> list{"a", "b", "c", "d", "b"};
    EXPECT_TRUE(list.removeAll("b", "x"));
    EXPECT_EQ(joined(list.asVector()), "acd");
    EXPECT_TRUE(list.retainAll("a", "d"));
    EXPECT_EQ(joined(list.asVector()), "ad");
    EXPECT_FALSE(list.retainAll("a", "d"));
}

TEST(ObservableArray, PartsAndValues)
{
    const auto array = FXCollections::observableIntegerArray();
    array->addAll(1, 2, 3);
    const std::vector<int> more{10, 20, 30, 40};
    array->addAll(more, 1, 2);
    std::vector<int> out(6);
    array->copyTo(1, out, 2, 4);
    EXPECT_EQ(out, (std::vector<int>{0, 0, 2, 3, 20, 30}));
    array->set(0, more, 3, 1);
    EXPECT_EQ(array->get(0), 40);
    array->setAll(7, 8);
    EXPECT_EQ(array->size(), 2);
    array->setAll(more, 0, 3);
    EXPECT_EQ(array->size(), 3);
    EXPECT_THROW(array->addAll(more, 3, 2), std::out_of_range);
    std::vector<int> copy(1);
    EXPECT_EQ(&array->toArray(copy), &copy);
    EXPECT_EQ(copy, (std::vector<int>{10, 20, 30}));
    std::vector<int> two(5, 7);
    array->toArray(1, two, 2);
    EXPECT_EQ(two, (std::vector<int>{20, 30, 7, 7, 7}));
    EXPECT_THROW(array->copyTo(0, out, 5, 3), std::out_of_range);
}
