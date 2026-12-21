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
