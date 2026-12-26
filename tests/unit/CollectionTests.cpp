// SPDX-License-Identifier: MIT
// The change sequences were observed on OpenJFX 21.0.5.
#include <format>
#include <set>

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
    sizes.addAll(5); // one item as Java's varargs take it, not a place either
    EXPECT_EQ(sizes.size(), 5);
    EXPECT_EQ(sizes.get(4), 5);
    sizes.addAll(std::vector<int>{1, 2}); // a vector is still the items, and an index and a vector a place
    sizes.addAll(0, std::vector<int>{7});
    EXPECT_EQ(sizes.size(), 8);
    EXPECT_EQ(sizes.get(0), 7);
    ObservableList<std::shared_ptr<const void>> pointers;
    std::string changes;
    pointers.addListener([&changes](ObservableList<std::shared_ptr<const void>>::Change& c) {
        while (c.next())
            changes += std::to_string(c.getAddedSize());
    });
    pointers.addAll(std::make_shared<int>(1)); // one item of a type that converts, in one change
    const std::vector<std::shared_ptr<const void>> more{std::make_shared<int>(2), std::make_shared<int>(3)};
    pointers.addAll(more);
    EXPECT_EQ(changes, "12");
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

#include "CNAUI/beans/property/SimpleIntegerProperty.hpp"
#include "CNAUI/beans/property/SimpleStringProperty.hpp"

// The changes that lists, their views, bindings and properties report, as JavaFX 21 reports them for the same steps
// (tools/javafx-probes/BeansLab.java).
namespace
{
    std::string listed(const std::vector<std::string>& items)
    {
        std::string text = "[";
        for (std::size_t i = 0; i < items.size(); ++i)
            text += (i > 0 ? ", " : "") + items[i];
        return text + "]";
    }
    /// Writes what a list reports into a text that is shared, so that it may outlive the test's variables.
    void watch(ObservableList<std::string>& list, const std::shared_ptr<std::string>& log, const std::string& tag = {})
    {
        list.addListener([log, tag](ObservableList<std::string>::Change& c) {
            while (c.next())
            {
                *log += tag + "[";
                if (c.wasPermutated())
                {
                    *log += std::format("perm {}-{}:", c.getFrom(), c.getTo());
                    for (int i = c.getFrom(); i < c.getTo(); ++i)
                        *log += std::to_string(c.getPermutation(i)) + (i + 1 < c.getTo() ? "," : "");
                }
                else if (c.wasUpdated())
                    *log += std::format("upd {}-{}", c.getFrom(), c.getTo());
                else
                {
                    *log += std::format("{} {}-{}", c.wasReplaced() ? "repl" : c.wasAdded() ? "add" : "rem", c.getFrom(), c.getTo());
                    if (c.wasRemoved())
                        *log += " -" + listed(c.getRemoved());
                    if (c.wasAdded())
                        *log += " +" + listed(c.getAddedSubList());
                }
                *log += "] ";
            }
        });
    }
    std::string taken(const std::shared_ptr<std::string>& log)
    {
        std::string text = std::exchange(*log, {});
        while (!text.empty() && text.back() == ' ')
            text.pop_back();
        return text;
    }
}

TEST(LikeJavaFX, ListChanges)
{
    const auto log = std::make_shared<std::string>();
    auto list = FXCollections::observableArrayList<std::string>("b", "a", "d", "c");
    watch(*list, log);
    list->add("e");
    EXPECT_EQ(taken(log), "[add 4-5 +[e]]");
    list->add(1, "x");
    EXPECT_EQ(taken(log), "[add 1-2 +[x]]");
    list->addAll("p", "q");
    EXPECT_EQ(taken(log), "[add 6-8 +[p, q]]");
    list->remove("x");
    EXPECT_EQ(taken(log), "[rem 1-1 -[x]]");
    list->removeAt(0);
    EXPECT_EQ(taken(log), "[rem 0-0 -[b]]");
    list->set(1, "D");
    EXPECT_EQ(taken(log), "[repl 1-2 -[d] +[D]]");
    list->removeAll("p", "c", "zz");
    EXPECT_EQ(taken(log), "[rem 2-2 -[c]] [rem 3-3 -[p]]");
    list->retainAll("a", "e", "q");
    EXPECT_EQ(taken(log), "[rem 1-1 -[D]]");
    list->setAll("m", "k", "l", "k");
    EXPECT_EQ(taken(log), "[repl 0-4 -[a, e, q] +[m, k, l, k]]");
    FXCollections::sort(*list);
    EXPECT_EQ(taken(log), "[perm 0-4:3,0,2,1]");
    FXCollections::sort(*list);
    EXPECT_EQ(taken(log), "[perm 0-4:0,1,2,3]");
    FXCollections::reverse(*list);
    EXPECT_EQ(taken(log), "[repl 0-4 -[k, k, l, m] +[m, l, k, k]]");
    list->remove(1, 3);
    EXPECT_EQ(taken(log), "[rem 1-1 -[l, k]]");
    list->addAll(0, std::vector<std::string>{"u", "v"});
    EXPECT_EQ(taken(log), "[add 0-2 +[u, v]]");
    list->remove(0, 2);
    EXPECT_EQ(taken(log), "[rem 0-0 -[u, v]]");
    list->setAll(std::vector<std::string>{});
    EXPECT_EQ(taken(log), "[rem 0-0 -[m, k]]");
    list->clear();
    EXPECT_EQ(taken(log), "");
    list->addAll(std::vector<std::string>{});
    EXPECT_EQ(taken(log), "");
    list->setAll(std::vector<std::string>{"one"});
    EXPECT_EQ(taken(log), "[add 0-1 +[one]]");
    list->set(0, "one");
    EXPECT_EQ(taken(log), "[repl 0-1 -[one] +[one]]");
    list->setAll("3", "1", "2");
    taken(log);
    list->sort([](const std::string& a, const std::string& b) { return a > b; });
    EXPECT_EQ(taken(log), "[perm 0-3:0,2,1]");
    list->removeIf([](const std::string& s) { return s >= "2"; });
    EXPECT_EQ(taken(log), "[rem 0-0 -[3]] [rem 0-0 -[2]]"); // one after the other

    list->setAll("a", "b", "c", "d", "e", "f");
    taken(log);
    list->removeAll("b", "c");
    EXPECT_EQ(taken(log), "[rem 1-1 -[b, c]]"); // neighbours in one report
    list->retainAll("a", "f");
    EXPECT_EQ(taken(log), "[rem 1-1 -[d, e]]");
    list->setAll("a", "b", "c", "d", "e", "f");
    taken(log);
    list->removeIf([](const std::string& s) { return s == "b" || s == "c" || s == "e"; });
    EXPECT_EQ(taken(log), "[rem 1-1 -[b]] [rem 1-1 -[c]] [rem 2-2 -[e]]");
    list->setAll("a", "b", "c", "d");
    taken(log);
    list->removeAll("a", "b", "c", "d");
    EXPECT_EQ(taken(log), "[rem 0-0 -[a, b, c, d]]");
    list->setAll("d", "c", "b", "a");
    taken(log);
    list->remove(1, 1);
    EXPECT_EQ(taken(log), "");
    FXCollections::rotate(*list, 1);
    EXPECT_EQ(taken(log), "[repl 0-4 -[d, c, b, a] +[a, d, c, b]]");
    FXCollections::fill(*list, std::string("z"));
    EXPECT_EQ(taken(log), "[repl 0-4 -[a, d, c, b] +[z, z, z, z]]");
    FXCollections::replaceAll(*list, std::string("z"), std::string("y"));
    EXPECT_EQ(taken(log), "[repl 0-4 -[z, z, z, z] +[y, y, y, y]]");
}

TEST(LikeJavaFX, FilteredAndSortedViews)
{
    using namespace cnaui::collections::transformation;
    const auto log = std::make_shared<std::string>();
    auto source = FXCollections::observableArrayList<std::string>("pear", "apple", "fig", "plum", "kiwi");
    auto filtered = std::make_shared<FilteredList<std::string>>(source, [](const std::string& s) { return s.size() == 4; });
    auto sorted = std::make_shared<SortedList<std::string>>(filtered, [](const std::string& a, const std::string& b) { return a < b ? -1 : a > b ? 1 : 0; });
    watch(*filtered, log, "F");
    watch(*sorted, log, "S");
    EXPECT_EQ(listed(filtered->asVector()) + " " + listed(sorted->asVector()), "[pear, plum, kiwi] [kiwi, pear, plum]");
    source->add("lime");
    EXPECT_EQ(taken(log), "S[add 1-2 +[lime]] F[add 3-4 +[lime]]");
    source->add("banana");
    EXPECT_EQ(taken(log), "");
    source->remove("pear");
    EXPECT_EQ(taken(log), "S[rem 2-2 -[pear]] F[rem 0-0 -[pear]]");
    source->set(0, "date");
    EXPECT_EQ(taken(log), "S[add 0-1 +[date]] F[add 0-1 +[date]]");
    filtered->setPredicate([](const std::string& s) { return s.size() <= 4; });
    EXPECT_EQ(taken(log), "S[repl 0-5 -[date, kiwi, lime, plum] +[date, fig, kiwi, lime, plum]] F[repl 0-5 -[date, plum, kiwi, lime] +[date, fig, plum, kiwi, lime]]");
    sorted->setComparator([](const std::string& a, const std::string& b) { return a > b ? -1 : a < b ? 1 : 0; });
    EXPECT_EQ(taken(log), "S[perm 0-5:4,3,2,1,0]");
    FXCollections::sort(*source);
    EXPECT_EQ(taken(log), "F[perm 0-5:0,1,4,2,3]"); // the sorted view stays as it is and reports nothing
    source->clear();
    EXPECT_EQ(taken(log), "S[rem 0-0 -[plum, lime, kiwi, fig, date]] F[rem 0-0 -[date, fig, kiwi, lime, plum]]");
}

TEST(LikeJavaFX, BindingsAndProperties)
{
    using namespace cnaui::beans;
    using namespace cnaui::beans::binding;
    using namespace cnaui::beans::property;
    std::string log;
    const auto take = [&] {
        std::string text = std::exchange(log, {});
        while (!text.empty() && text.back() == ' ')
            text.pop_back();
        return text;
    };
    SimpleIntegerProperty a(1), b(2);
    auto sum = a.add(b);
    int computed = 0;
    auto counted = Bindings::createIntegerBinding(
        [&] {
            ++computed;
            return a.get() * 10;
        },
        a);
    sum->addListener([&](const Observable&) { log += "sum invalid; "; });
    a.set(5);
    a.set(6);
    EXPECT_EQ(take(), "sum invalid;"); // once: nobody asked for the value in between
    (void)sum->getValue();
    a.set(7);
    EXPECT_EQ(take(), "sum invalid;");
    counted->addListener([&](const Observable&) { log += "counted invalid; "; });
    a.set(8);
    a.set(9);
    log += "computed " + std::to_string(computed) + "; ";
    (void)counted->get();
    (void)counted->get();
    log += "computed " + std::to_string(computed);
    EXPECT_EQ(take(), "counted invalid; computed 1; computed 2");
    counted->addListener([&](const auto&, const int& old, const int& now) { log += std::format("counted {}->{}; ", old, now); });
    a.set(10);
    a.set(10);
    a.set(11);
    log += "computed " + std::to_string(computed);
    EXPECT_EQ(take(), "counted invalid; counted 90->100; counted invalid; counted 100->110; computed 4");

    SimpleStringProperty s1("one"), s2("two");
    s1.addListener([&](const auto&, const std::string& old, const std::string& now) { log += "s1 " + old + "->" + now + "; "; });
    s2.addListener([&](const auto&, const std::string& old, const std::string& now) { log += "s2 " + old + "->" + now + "; "; });
    s1.bindBidirectional(s2);
    EXPECT_EQ(take(), "s1 one->two;");
    s1.set("x");
    s2.set("y");
    EXPECT_EQ(take(), "s2 two->x; s1 two->x; s1 x->y; s2 x->y;");
    s1.unbindBidirectional(s2);
    s1.set("z");
    EXPECT_EQ(take(), "s1 y->z;");
    s1.bind(s2);
    EXPECT_EQ(take(), "s1 z->y;");
    EXPECT_THROW(s1.set("w"), std::runtime_error);
    s2.set("y");
    EXPECT_EQ(take(), "");
    s1.unbind();
    s2.set("v");
    EXPECT_EQ(take(), "s2 y->v;");

    // Invalidation listeners hear first, in their order, then the change listeners in theirs.
    SimpleIntegerProperty p(1);
    p.addListener([&](const auto&, const int&, const int&) { log += "change1 "; });
    p.addListener([&](const Observable&) { log += "invalid1 "; });
    p.addListener([&](const auto&, const int&, const int&) { log += "change2 "; });
    p.addListener([&](const Observable&) { log += "invalid2 "; });
    p.set(2);
    EXPECT_EQ(take(), "invalid1 invalid2 change1 change2");

    // Three properties in a chain: the one that is furthest away hears first.
    SimpleIntegerProperty x(1), y(2), z(3);
    x.addListener([&](const auto&, const int& old, const int& now) { log += std::format("x {}->{} ", old, now); });
    y.addListener([&](const auto&, const int& old, const int& now) { log += std::format("y {}->{} ", old, now); });
    z.addListener([&](const auto&, const int& old, const int& now) { log += std::format("z {}->{} ", old, now); });
    x.bindBidirectional(y);
    y.bindBidirectional(z);
    EXPECT_EQ(take(), "x 1->2 x 2->3 y 2->3");
    z.set(9);
    EXPECT_EQ(take(), "x 3->9 y 3->9 z 3->9");
    x.set(4);
    EXPECT_EQ(take(), "z 9->4 y 9->4 x 9->4");
    auto fresh = x.add(y);
    EXPECT_FALSE(fresh->isValid());
    fresh->addListener([](const Observable&) {});
    EXPECT_TRUE(fresh->isValid());
}

// Set.addAll(), removeAll() and retainAll(), as java.util.Set has them: one change for each element that comes or
// goes, true if any did (Learn JavaFX 17, SetChangeTest); FXCollections.observableSet() of a set.
TEST(ObservableSets, AllAtOnceLikeJava)
{
    using cnaui::collections::FXCollections;
    auto set = FXCollections::observableSet(std::set<std::string>{"one", "two"});
    std::string log;
    set->addListener([&](const cnaui::collections::ObservableSet<std::string>::Change& change) { log += (change.wasAdded() ? "+" : "-") + change.getElement() + " "; });
    EXPECT_TRUE(set->addAll(std::vector<std::string>{"two", "four", "five"}));
    EXPECT_FALSE(set->addAll(std::set<std::string>{"one", "four"}));
    EXPECT_TRUE(set->removeAll(std::vector<std::string>{"one", "seven"}));
    EXPECT_FALSE(set->removeAll(std::vector<std::string>{"seven"}));
    EXPECT_TRUE(set->retainAll(std::vector<std::string>{"four"}));
    EXPECT_FALSE(set->retainAll(std::vector<std::string>{"four", "eight"}));
    EXPECT_EQ(log, "+four +five -one -five -two ");
    EXPECT_EQ(set->size(), 1);
    EXPECT_TRUE(set->contains("four"));
}

// toString() of observable collections writes what Java writes for a list, a set and a map, as Ensemble8's ObservableList
// sample shows it: "[1, 2, 3]", numbers with a decimal point as Java writes them, "{a=1, b=2}".
TEST(CollectionText, ObservableCollectionsAreWrittenAsJavaWritesThem)
{
    using cnaui::collections::FXCollections;
    EXPECT_EQ(FXCollections::observableArrayList<int>(1, 2, 3)->toString(), "[1, 2, 3]");
    EXPECT_EQ(FXCollections::observableArrayList<int>()->toString(), "[]");
    EXPECT_EQ(FXCollections::observableArrayList<std::string>("a", "b c")->toString(), "[a, b c]");
    EXPECT_EQ(FXCollections::observableArrayList<double>(1.0, 2.5)->toString(), "[1.0, 2.5]");
    ObservableSet<int> set;
    set.add(2);
    set.add(1);
    EXPECT_EQ(set.toString(), "[1, 2]");
    ObservableMap<std::string, int> map;
    map.put("b", 2);
    map.put("a", 1);
    EXPECT_EQ(map.toString(), "{a=1, b=2}");
}
