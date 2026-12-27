// SPDX-License-Identifier: MIT
// Bindings of one's own (javafx.beans.binding): a subclass of DoubleBinding with bind, unbind, computeValue, isValid and dispose; object,
// boolean and string bindings; and the properties of collections (javafx.beans.property ListProperty and MapProperty).
#include <algorithm>
#include <cctype>
#include <format>

#include <CNAUI/beans/binding/Bindings.hpp>
#include <CNAUI/beans/property/Properties.hpp>
#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/scene/control/ListView.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::beans;
using namespace cnaui::scene;
using collections::FXCollections;
using control::Label;
using samples::button;
using samples::group;
using samples::row;

namespace
{
    /// The area of a rectangle, computed only when it is read after a change, as every binding is lazy.
    class Area : public binding::DoubleBinding
    {
    public:
        Area(const property::DoubleProperty& width, const property::DoubleProperty& height, int& computed) : width_(width), height_(height), computed_(computed) { bind(width, height); }
        void forgetHeight() { unbind(height_); }

    protected:
        double computeValue() const override
        {
            ++computed_;
            return width_.get() * height_.get();
        }

    private:
        const property::DoubleProperty& width_;
        const property::DoubleProperty& height_;
        int& computed_;
    };
}

CNAUI_SAMPLE("javafx.beans.binding", "DoubleBinding",
             "A binding of one's own: a subclass of DoubleBinding that binds the width and the height and computes the area in computeValue. "
             "It is lazy: moving a slider only makes it invalid, and it computes when it is read. unbind stops hearing the height alone; "
             "dispose stops it for good. An ObjectBinding gives the color, a BooleanBinding tells whether it is a square.",
             [](samples::Context& context) -> NodePtr {
                 struct State
                 {
                     property::SimpleDoubleProperty width{120}, height{60};
                     int computed = 0;
                     std::shared_ptr<Area> area;
                 };
                 auto state = std::make_shared<State>();
                 state->area = std::make_shared<Area>(state->width, state->height, state->computed);
                 auto width = std::make_shared<control::Slider>(20, 240, 120), height = std::make_shared<control::Slider>(20, 120, 60);
                 width->valueProperty().addListener([state](const auto&, double, double now) { state->width.set(now); });
                 height->valueProperty().addListener([state](const auto&, double, double now) { state->height.set(now); });
                 auto rectangle = std::make_shared<shape::Rectangle>();
                 rectangle->widthProperty().bind(state->width);
                 rectangle->heightProperty().bind(state->height);
                 auto color = binding::Bindings::createObjectBinding(
                     [state] { return paint::Color::hsb(std::fmod(state->width.get() + state->height.get(), 360.0), 0.6, 0.9); }, state->width, state->height);
                 rectangle->fillProperty().bind(color);
                 auto square = binding::Bindings::equal(state->width, state->height, 5.0);
                 auto shape = std::make_shared<Label>();
                 shape->textProperty().bind(binding::Bindings::when(square).then("nearly a square").otherwise("not a square"));
                 auto status = std::make_shared<Label>();
                 const auto show = [state, status] {
                     status->setText(std::format("valid: {}, computed {} times", state->area->isValid(), state->computed));
                 };
                 show();
                 auto watching = samples::keep(*status, std::make_shared<util::ScopedSubscription>(state->area->subscribe([show] { show(); })));
                 auto read = button("read the area", [state, show, &context] {
                     context.log(std::format("area {:.0f}", state->area->get()));
                     show();
                 });
                 auto forget = button("unbind the height", [state, show, &context] {
                     state->area->forgetHeight();
                     context.log("the area no longer hears the height");
                     show();
                 });
                 auto dispose = button("dispose", [state, show, &context] {
                     state->area->dispose();
                     context.log("disposed: the area keeps its last value");
                     show();
                 });
                 samples::keep(*rectangle, state);
                 samples::keep(*rectangle, color);
                 return std::make_shared<layout::VBox>(10, row({std::make_shared<Label>("width"), width, std::make_shared<Label>("height"), height}), rectangle, shape,
                                                       row({read, forget, dispose}), status);
             })

namespace
{
    // Bindings of one's own of every kind, over one text: each binds the text and computes from it.
    class Letters : public binding::IntegerBinding
    {
    public:
        explicit Letters(const property::StringProperty& text) : text_(text) { bind(text); }

    protected:
        int computeValue() const override { return static_cast<int>(std::ranges::count_if(text_.get(), [](unsigned char c) { return std::isalpha(c) != 0; })); }

    private:
        const property::StringProperty& text_;
    };
    class Bits : public binding::LongBinding
    {
    public:
        explicit Bits(const property::StringProperty& text) : text_(text) { bind(text); }

    protected:
        long long computeValue() const override { return static_cast<long long>(text_.get().size()) * 8; }

    private:
        const property::StringProperty& text_;
    };
    class Vowels : public binding::FloatBinding
    {
    public:
        explicit Vowels(const property::StringProperty& text) : text_(text) { bind(text); }

    protected:
        float computeValue() const override
        {
            const auto& t = text_.get();
            const auto vowels = std::ranges::count_if(t, [](char c) { return std::string_view("aeiouAEIOU").find(c) != std::string_view::npos; });
            return t.empty() ? 0.0F : static_cast<float>(vowels) / static_cast<float>(t.size());
        }

    private:
        const property::StringProperty& text_;
    };
    class Shout : public binding::StringBinding
    {
    public:
        explicit Shout(const property::StringProperty& text) : text_(text) { bind(text); }

    protected:
        std::string computeValue() const override
        {
            std::string loud = text_.get();
            std::ranges::transform(loud, loud.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
            return loud + "!";
        }

    private:
        const property::StringProperty& text_;
    };
    // Binding<T> itself: a binding of any type, here the words.
    class Words : public binding::Binding<std::vector<std::string>>
    {
    public:
        explicit Words(const property::StringProperty& text) : text_(text) { bind(text); }

    protected:
        std::vector<std::string> computeValue() const override
        {
            std::vector<std::string> words;
            std::string word;
            for (const char c : text_.get() + " ")
                if (c == ' ')
                {
                    if (!word.empty())
                        words.push_back(std::exchange(word, {}));
                }
                else
                    word += c;
            return words;
        }

    private:
        const property::StringProperty& text_;
    };
}

CNAUI_SAMPLE("javafx.beans.binding", "IntegerBinding",
             "Bindings of one's own of every kind over the text of a field: an IntegerBinding counts the letters, a LongBinding the bits, a "
             "FloatBinding the share of vowels, a StringBinding shouts, and a Binding of a list of words splits it. A When chooses between two "
             "texts by a condition.",
             [](samples::Context& context) -> NodePtr {
                 auto field = std::make_shared<control::TextField>("binding of one's own");
                 struct State
                 {
                     std::shared_ptr<Letters> letters;
                     std::shared_ptr<Bits> bits;
                     std::shared_ptr<Vowels> vowels;
                     std::shared_ptr<Shout> shout;
                     std::shared_ptr<Words> words;
                     binding::BindingPtr<bool> isLong;
                     std::shared_ptr<binding::Binding<std::string>> longOrShort;
                 };
                 auto state = samples::keep(*field, std::make_shared<State>());
                 auto& text = field->textProperty();
                 state->letters = std::make_shared<Letters>(text);
                 state->bits = std::make_shared<Bits>(text);
                 state->vowels = std::make_shared<Vowels>(text);
                 state->shout = std::make_shared<Shout>(text);
                 state->words = std::make_shared<Words>(text);
                 // A When: when(condition).then(a).otherwise(b).
                 state->isLong = binding::Bindings::greaterThan(static_cast<const value::ObservableValue<int>&>(*state->letters), 10);
                 const binding::When when(*state->isLong);
                 state->longOrShort = when.then("a long text").otherwise("a short text");
                 auto letters = std::make_shared<Label>(), bits = std::make_shared<Label>(), vowels = std::make_shared<Label>(), shout = std::make_shared<Label>(), length = std::make_shared<Label>();
                 letters->textProperty().bind(state->letters->asString("%d letters"));
                 bits->textProperty().bind(state->bits->asString("%d bits"));
                 vowels->textProperty().bind(state->vowels->asString("%.2f vowels"));
                 shout->textProperty().bind(state->shout);
                 length->textProperty().bind(state->longOrShort);
                 auto words = button("the words", [state, &context] {
                     std::string all;
                     for (const auto& w : state->words->get())
                         all += "[" + w + "]";
                     context.log(std::format("{} words: {}", state->words->get().size(), all));
                 });
                 return std::make_shared<layout::VBox>(10, field, row({letters, bits, vowels}, 20), shout, length, words);
             })

CNAUI_SAMPLE("javafx.beans.property", "ListProperty",
             "Properties that hold collections: a ListProperty tells about the items of its list and about a list put in its place, and gives "
             "its size and whether it is empty as properties to bind; the items of the list view are bound to it, so they follow a new list too. "
             "A MapProperty does the same for a map.",
             [](samples::Context& context) -> NodePtr {
                 struct State
                 {
                     property::SimpleListProperty<std::string> fruits{FXCollections::observableArrayList<std::string>("apple", "pear")};
                     property::SimpleMapProperty<std::string, int> stock{FXCollections::observableHashMap<std::string, int>()};
                 };
                 auto state = std::make_shared<State>();
                 auto list = std::make_shared<control::ListView<std::string>>();
                 list->itemsProperty().bind(state->fruits);
                 list->setPrefHeight(140);
                 auto size = std::make_shared<Label>(), empty = std::make_shared<Label>(), stock = std::make_shared<Label>();
                 size->textProperty().bind(state->fruits.sizeProperty().asString("size %d"));
                 empty->textProperty().bind(binding::Bindings::when(state->fruits.emptyProperty()).then("empty").otherwise("has items"));
                 stock->textProperty().bind(state->stock.sizeProperty().asString("%d kinds in stock"));
                 state->fruits.addListener([&context](collections::ObservableList<std::string>::Change& change) {
                     while (change.next())
                         context.log(std::format("list change: {} added, {} removed", change.getAddedSize(), change.getRemovedSize()));
                 });
                 auto field = std::make_shared<control::TextField>("plum");
                 auto add = button("add", [state, field] {
                     state->fruits.getValue()->add(field->getText());
                     state->stock.getValue()->put(field->getText(), static_cast<int>(field->getText().size()));
                 });
                 auto clear = button("clear", [state] { state->fruits.getValue()->clear(); });
                 auto other = button("put another list in its place", [state, &context] {
                     state->fruits.set(FXCollections::observableArrayList<std::string>("cherry", "fig", "kiwi"));
                     context.log("a new list");
                 });
                 samples::keep(*list, state);
                 return std::make_shared<layout::VBox>(10, row({field, add, clear, other}), row({size, empty, stock}, 20), group("ListView.itemsProperty() bound to the ListProperty", {list}));
             })
