// SPDX-License-Identifier: MIT
// javafx.collections and javafx.collections.transformation: lists, maps, sets and arrays that tell what changed, and lists
// that filter and sort another one.
#include <format>
#include <random>

#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/collections/MapChangeListener.hpp>
#include <CNAUI/collections/ObservableIntegerArray.hpp>
#include <CNAUI/collections/SetChangeListener.hpp>
#include <CNAUI/collections/transformation/FilteredList.hpp>
#include <CNAUI/collections/transformation/TransformationList.hpp>
#include <CNAUI/collections/transformation/SortedList.hpp>
#include <CNAUI/scene/control/Button.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/control/ListView.hpp>
#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/layout/FlowPane.hpp>
#include <CNAUI/scene/layout/HBox.hpp>
#include <CNAUI/scene/layout/VBox.hpp>

#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::control;
using collections::FXCollections;
using collections::ObservableList;

namespace
{
    std::shared_ptr<Button> button(const std::string& text, std::function<void()> action)
    {
        auto made = std::make_shared<Button>(text);
        made->setOnAction(std::move(action));
        return made;
    }
    std::shared_ptr<layout::FlowPane> buttons(std::vector<NodePtr> nodes)
    {
        auto pane = std::make_shared<layout::FlowPane>(6, 6);
        for (auto& node : nodes)
            pane->getChildren().add(std::move(node));
        return pane;
    }
    std::string joined(const std::vector<std::string>& items)
    {
        std::string text;
        for (const auto& item : items)
            text += (text.empty() ? "" : ",") + item;
        return text;
    }
}

CNAUI_SAMPLE("javafx.collections", "ObservableList",
             "A list that tells its listeners what changed, as a series of changes: added, removed, replaced (removed and added at one place) or "
             "permutated. The list view shows the same list.",
             [](samples::Context& context) -> NodePtr {
                 struct State
                 {
                     std::shared_ptr<ObservableList<std::string>> list = FXCollections::observableArrayList<std::string>("pear", "apple", "plum");
                     util::ScopedSubscription listening;
                     int next = 1;
                     std::mt19937 random{7};
                 };
                 auto root = std::make_shared<layout::VBox>(10);
                 auto state = samples::keep(*root, std::make_shared<State>());
                 state->listening = state->list->addListener([&context](ObservableList<std::string>::Change& c) {
                     while (c.next())
                     {
                         std::string what = c.wasPermutated() ? "permutated" : c.wasReplaced() ? "replaced" : c.wasAdded() ? "added" : c.wasRemoved() ? "removed" : "updated";
                         context.log(std::format("{} from {} to {}: removed [{}], added [{}]", what, c.getFrom(), c.getTo(), joined(c.getRemoved()), joined(c.getAddedSubList())));
                     }
                 });
                 auto view = std::make_shared<ListView<std::string>>(state->list);
                 view->setPrefHeight(170);
                 auto& list = *state->list;
                 root->getChildren().addAll(
                     view, buttons({button("add", [state] { state->list->add("fruit " + std::to_string(state->next++)); }),
                                    button("add at 0", [state] { state->list->add(0, "first " + std::to_string(state->next++)); }),
                                    button("addAll two", [state] { state->list->addAll(std::vector<std::string>{"fig", "kiwi"}); }),
                                    button("set(0)", [state] { if (!state->list->isEmpty()) state->list->set(0, "replaced " + std::to_string(state->next++)); }),
                                    button("remove last", [state] { if (!state->list->isEmpty()) state->list->remove(state->list->size() - 1, state->list->size()); }),
                                    button("removeAll fig, kiwi", [state] { state->list->removeAll("fig", "kiwi"); }),
                                    button("sort", [state] { state->list->sort(); }),
                                    button("reverse", [state] { FXCollections::reverse(*state->list); }),
                                    button("shuffle", [state] { FXCollections::shuffle(*state->list, state->random); }),
                                    button("rotate by 1", [state] { FXCollections::rotate(*state->list, 1); }),
                                    button("setAll", [state] { state->list->setAll(std::vector<std::string>{"one", "two", "three"}); }),
                                    button("clear", [state] { state->list->clear(); })}));
                 context.log(std::format("size() = {}", list.size()));
                 return root;
             })

CNAUI_SAMPLE("javafx.collections", "ObservableMap",
             "A map tells each change of a key: a value added, a value removed, or both when a key gets another value. Putting the value that is "
             "there already changes nothing.",
             [](samples::Context& context) -> NodePtr {
                 struct State
                 {
                     std::shared_ptr<collections::ObservableMap<std::string, int>> map = FXCollections::observableHashMap<std::string, int>();
                     util::ScopedSubscription listening;
                 };
                 auto root = std::make_shared<layout::VBox>(10);
                 auto state = samples::keep(*root, std::make_shared<State>());
                 // A MapChangeListener: JavaFX's interface is a function here, of a MapChangeListener::Change.
                 using Listener = collections::MapChangeListener<std::string, int>;
                 const Listener::Function listener = [&context](const Listener::Change& c) {
                     context.log(c.getKey() + (c.wasRemoved() ? std::format(": removed {}", c.getValueRemoved()) : "") + (c.wasAdded() ? std::format(": added {}", c.getValueAdded()) : ""));
                 };
                 state->listening = state->map->addListener(listener);
                 auto key = std::make_shared<TextField>("apples"), value = std::make_shared<TextField>("3");
                 const auto number = [value] {
                     try
                     {
                         return std::stoi(value->getText());
                     }
                     catch (const std::exception&)
                     {
                         return 0;
                     }
                 };
                 root->getChildren().addAll(
                     std::make_shared<layout::HBox>(6, std::make_shared<Label>("key"), key, std::make_shared<Label>("value"), value),
                     buttons({button("put", [state, key, number] { state->map->put(key->getText(), number()); }),
                              button("remove", [state, key, &context] { if (!state->map->remove(key->getText())) context.log("no such key"); }),
                              button("containsKey", [state, key, &context] { context.log(std::format("containsKey({}) = {}", key->getText(), state->map->containsKey(key->getText()))); }),
                              button("get", [state, key, &context] {
                                  const auto* found = state->map->get(key->getText());
                                  context.log(found ? std::format("get({}) = {}", key->getText(), *found) : std::format("get({}): none", key->getText()));
                              }),
                              button("size", [state, &context] { context.log(std::format("size() = {}", state->map->size())); }),
                              button("clear", [state] { state->map->clear(); })}));
                 return root;
             })

CNAUI_SAMPLE("javafx.collections", "ObservableSet",
             "A set tells each element that was added or removed; adding an element that is there changes nothing.",
             [](samples::Context& context) -> NodePtr {
                 struct State
                 {
                     std::shared_ptr<collections::ObservableSet<std::string>> set = FXCollections::observableSet<std::string>("red", "green");
                     util::ScopedSubscription listening;
                 };
                 auto root = std::make_shared<layout::VBox>(10);
                 auto state = samples::keep(*root, std::make_shared<State>());
                 // A SetChangeListener: a function of a SetChangeListener::Change, which names one element.
                 using Listener = collections::SetChangeListener<std::string>;
                 const Listener::Function listener = [&context](const Listener::Change& c) {
                     context.log(c.wasAdded() ? "added " + *c.getElementAdded() : "removed " + *c.getElementRemoved());
                 };
                 state->listening = state->set->addListener(listener);
                 auto element = std::make_shared<TextField>("blue");
                 root->getChildren().addAll(element, buttons({button("add", [state, element, &context] { context.log(std::format("add() = {}", state->set->add(element->getText()))); }),
                                                              button("remove", [state, element, &context] { context.log(std::format("remove() = {}", state->set->remove(element->getText()))); }),
                                                              button("contains", [state, element, &context] { context.log(std::format("contains() = {}", state->set->contains(element->getText()))); })}));
                 return root;
             })

CNAUI_SAMPLE("javafx.collections", "ObservableIntegerArray",
             "An array of numbers that tells which range changed and whether its size changed, without copies of the old values.",
             [](samples::Context& context) -> NodePtr {
                 struct State
                 {
                     std::shared_ptr<collections::ObservableIntegerArray> array = FXCollections::observableIntegerArray(1, 2, 3);
                     util::ScopedSubscription listening;
                 };
                 auto root = std::make_shared<layout::VBox>(10);
                 auto state = samples::keep(*root, std::make_shared<State>());
                 auto shown = std::make_shared<Label>();
                 const auto show = [state, shown] {
                     // Through ObservableArray, the base of the arrays of every kind of number.
                     const collections::ObservableArray<int>& array = *state->array;
                     std::string text;
                     for (int i = 0; i < array.size(); ++i)
                         text += (i ? " " : "") + std::to_string(array.get(i));
                     shown->setText("[" + text + "]");
                 };
                 show();
                 state->listening = state->array->addListener([&context, show](const auto&, bool sizeChanged, int from, int to) {
                     context.log(std::format("changed from {} to {}, size changed: {}", from, to, sizeChanged));
                     show();
                 });
                 root->getChildren().addAll(shown, buttons({button("set(0, 9)", [state] { state->array->set(0, 9); }), button("addAll(4, 5)", [state] { state->array->addAll(4, 5); }),
                                                            button("resize(2)", [state] { state->array->resize(2); }), button("clear", [state] { state->array->clear(); })}));
                 return root;
             })

CNAUI_SAMPLE("javafx.collections.transformation", "FilteredList",
             "Lists that follow another: a FilteredList shows the items that its predicate lets through, a SortedList the items in the order of its "
             "comparator. Both change when the list below them does. Both are TransformationLists: select a shown name to see where it is "
             "in the lists below.",
             [](samples::Context& context) -> NodePtr {
                 struct State
                 {
                     std::shared_ptr<ObservableList<std::string>> names = FXCollections::observableArrayList<std::string>("Oak", "Birch", "Maple", "Ash", "Beech", "Willow", "Alder");
                     std::shared_ptr<collections::transformation::FilteredList<std::string>> filtered;
                     std::shared_ptr<collections::transformation::SortedList<std::string>> sorted;
                 };
                 auto root = std::make_shared<layout::VBox>(10);
                 auto state = samples::keep(*root, std::make_shared<State>());
                 state->filtered = std::make_shared<collections::transformation::FilteredList<std::string>>(state->names);
                 state->sorted = std::make_shared<collections::transformation::SortedList<std::string>>(state->filtered);
                 auto filter = std::make_shared<TextField>();
                 filter->setPromptText("letters the name contains");
                 filter->textProperty().addListener([state, &context](const auto&, const std::string&, const std::string& text) {
                     state->filtered->setPredicate([text](const std::string& name) { return name.find(text) != std::string::npos; });
                     context.log(std::format("{} of {} pass", state->filtered->size(), state->names->size()));
                 });
                 auto order = std::make_shared<CheckBox>("sorted");
                 order->selectedProperty().addListener([state](const auto&, bool, bool on) {
                     state->sorted->setComparator(on ? util::Comparator<std::string>([](const std::string& a, const std::string& b) { return a < b; }) : nullptr);
                 });
                 auto all = std::make_shared<ListView<std::string>>(state->names), shown = std::make_shared<ListView<std::string>>(state->sorted);
                 // Both are TransformationLists: a row of the shown list knows its place in the list below, and in the names at the bottom.
                 shown->getSelectionModel()->selectedIndexProperty().addListener([state, &context](const auto&, int, int index) {
                     if (index < 0)
                         return;
                     const collections::transformation::TransformationList<std::string>& top = *state->sorted;
                     context.log(std::format("row {} '{}': index {} in the filtered list (getSourceIndex), {} in the names (getSourceIndexFor)", index, top.get(index),
                                             top.getSourceIndex(index), top.getSourceIndexFor(*state->names, index)));
                 });
                 all->setPrefHeight(180);
                 shown->setPrefHeight(180);
                 root->getChildren().addAll(std::make_shared<layout::HBox>(8, filter, order), std::make_shared<layout::HBox>(8, all, shown),
                                            button("add Elm to the list below", [state] { state->names->add("Elm"); }));
                 return root;
             })
