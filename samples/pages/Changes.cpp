// SPDX-License-Identifier: MIT
// More of javafx.collections: a list with an extractor reports updates of its elements, a permutation tells where each element went, the
// helpers of FXCollections, and an ObservableFloatArray with its ArrayChangeListener.
#include <format>

#include <CNAUI/beans/property/Properties.hpp>
#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/scene/control/ListView.hpp>
#include <CNAUI/scene/control/TextField.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using collections::FXCollections;
using collections::ObservableList;
using control::Label;
using samples::button;
using samples::group;
using samples::row;

namespace
{
    struct Person
    {
        beans::property::SimpleStringProperty name;
        explicit Person(std::string n) : name(std::move(n)) {}
    };
    using PersonPtr = std::shared_ptr<Person>;

    class PersonCell : public control::ListCell<PersonPtr>
    {
    protected:
        void updateItem(const PersonPtr& person, bool empty) override
        {
            ListCell::updateItem(person, empty);
            setText(empty || !person ? "" : person->name.get());
        }
    };

    std::string joined(const auto& items)
    {
        std::string text;
        for (const auto& item : items)
            text += (text.empty() ? "" : ", ") + std::format("{}", item);
        return text;
    }
}

CNAUI_SAMPLE("javafx.collections", "ListChangeListener",
             "Changes in detail: a list made with an extractor hears the names of its people and reports an update when one changes; sorting "
             "reports a permutation that tells where each element went; FXCollections fills, replaces, copies and concatenates lists. An "
             "ObservableFloatArray reports the range that changed and whether its size did.",
             [](samples::Context& context) -> NodePtr {
                 struct State
                 {
                     std::shared_ptr<ObservableList<PersonPtr>> people =
                         FXCollections::observableArrayList<PersonPtr>([](const PersonPtr& p) { return std::vector<beans::Observable*>{&p->name}; });
                     std::shared_ptr<ObservableList<std::string>> words = FXCollections::observableArrayList<std::string>("delta", "alpha", "charlie", "bravo");
                     std::shared_ptr<collections::ObservableFloatArray> samples = FXCollections::observableFloatArray(0.5F, 1.5F, 2.5F);
                     std::vector<util::ScopedSubscription> listening;
                 };
                 auto state = std::make_shared<State>();
                 for (const char* name : {"Ada", "Grace", "Linus"})
                     state->people->add(std::make_shared<Person>(name));
                 state->listening.emplace_back(state->people->addListener([&context](ObservableList<PersonPtr>::Change& c) {
                     while (c.next())
                         if (c.wasUpdated())
                             context.log(std::format("people: updated from {} to {}", c.getFrom(), c.getTo()));
                         else
                             context.log(std::format("people: {} added, {} removed", c.getAddedSize(), c.getRemovedSize()));
                 }));
                 state->listening.emplace_back(state->words->addListener([&context](ObservableList<std::string>::Change& c) {
                     while (c.next())
                     {
                         if (!c.wasPermutated())
                         {
                             context.log(std::format("words: from {} to {} removed [{}] added [{}]", c.getFrom(), c.getTo(), joined(c.getRemoved()), joined(c.getAddedSubList())));
                             continue;
                         }
                         std::string moves;
                         for (int i = c.getFrom(); i < c.getTo(); ++i)
                             moves += std::format(" {}->{}", i, c.getPermutation(i));
                         context.log("words: permutated," + moves);
                     }
                 }));
                 state->listening.emplace_back(state->samples->addListener([&context](const collections::ObservableFloatArray& array, bool sizeChanged, int from, int to) {
                     std::vector<float> values;
                     for (int i = 0; i < array.size(); ++i)
                         values.push_back(array.get(i));
                     context.log(std::format("float array: size changed {}, from {} to {}, now [{}]", sizeChanged, from, to, joined(values)));
                 }));
                 auto people = std::make_shared<control::ListView<PersonPtr>>(state->people);
                 people->setCellFactory([](control::ListView<PersonPtr>&) { return std::make_shared<PersonCell>(); });
                 people->setPrefHeight(100);
                 auto name = std::make_shared<control::TextField>("Barbara");
                 auto rename = button("rename the selected person", [people, name] {
                     if (const auto person = people->getSelectionModel()->getSelectedItem())
                         person->name.set(name->getText());
                 });
                 auto words = std::make_shared<control::ListView<std::string>>(state->words);
                 words->setPrefHeight(100);
                 auto helpers = samples::flow({button("sort", [state] { state->words->sort(); }),
                                               button("fill with 'x'", [state] { FXCollections::fill(*state->words, std::string("x")); }),
                                               button("replaceAll 'x' with 'y'", [state] { FXCollections::replaceAll(*state->words, std::string("x"), std::string("y")); }),
                                               button("copy alpha, beta", [state] { FXCollections::copy(*state->words, std::vector<std::string>{"alpha", "beta"}); }),
                                               button("concat with itself", [state, &context] {
                                                   const auto both = FXCollections::concat(*state->words, *state->words);
                                                   context.log(std::format("concat: {} items", both->size()));
                                               })});
                 auto floats = samples::flow({button("set(1, 9.5)", [state] { state->samples->set(1, 9.5F); }),
                                              button("addAll 3.5, 4.5", [state] {
                                                  const float more[] = {3.5F, 4.5F};
                                                  state->samples->addAll(more);
                                              }),
                                              button("resize(2)", [state] { state->samples->resize(2); })});
                 samples::keep(*people, state);
                 return std::make_shared<layout::VBox>(10, group("an extractor", {people, row({name, rename})}), group("permutations and FXCollections", {words, helpers}),
                                                       group("ObservableFloatArray", {floats}));
             })
