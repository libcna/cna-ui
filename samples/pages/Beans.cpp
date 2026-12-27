// SPDX-License-Identifier: MIT
// javafx.beans.property and javafx.beans.binding: properties, listeners, bindings in one and both directions.
#include <format>

#include <CNAUI/beans/InvalidationListener.hpp>
#include <CNAUI/beans/binding/Bindings.hpp>
#include <CNAUI/beans/value/ChangeListener.hpp>
#include <CNAUI/beans/value/ObservableValue.hpp>
#include <CNAUI/beans/property/Properties.hpp>
#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/scene/control/Button.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/layout/GridPane.hpp>
#include <CNAUI/scene/layout/HBox.hpp>
#include <CNAUI/scene/layout/VBox.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>

#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::control;
using beans::binding::Bindings;
using namespace beans::property;

namespace
{
    std::shared_ptr<layout::HBox> row(std::vector<NodePtr> nodes)
    {
        auto box = std::make_shared<layout::HBox>(8);
        box->setAlignment(geometry::Pos::CENTER_LEFT);
        for (auto& node : nodes)
            box->getChildren().add(std::move(node));
        return box;
    }
    std::shared_ptr<Button> button(const std::string& text, std::function<void()> action)
    {
        auto made = std::make_shared<Button>(text);
        made->setOnAction(std::move(action));
        return made;
    }
}

CNAUI_SAMPLE("javafx.beans.property", "SimpleDoubleProperty",
             "A property holds a value and tells listeners when it changes. A change listener hears the old and the new value at once; an invalidation "
             "listener hears only that the value is no longer valid, and only once until the value is read again.",
             [](samples::Context& context) -> NodePtr {
                 struct State
                 {
                     SimpleDoubleProperty value{50};
                     util::ScopedSubscription changes, invalidations;
                 };
                 auto root = std::make_shared<layout::VBox>(10);
                 auto state = samples::keep(*root, std::make_shared<State>());
                 auto slider = std::make_shared<Slider>(0, 100, 50);
                 slider->valueProperty().bindBidirectional(state->value);
                 auto shown = std::make_shared<Label>();
                 shown->textProperty().bind(state->value.asString("value %.1f"));
                 state->changes = state->value.addListener([&context](const auto&, double old, double now) { context.log(std::format("changed from {:.1f} to {:.1f}", old, now)); });
                 state->invalidations = state->value.subscribe([&context] { context.log("invalidated"); });
                 root->getChildren().addAll(row({slider, shown}),
                                            row({button("set(25)", [state] { state->value.set(25); }), button("set(25) again (no change)", [state] { state->value.set(25); }),
                                                 button("get()", [state, &context] { context.log(std::format("get() = {:.1f}", state->value.get())); })}),
                                            std::make_shared<Label>("Drag the slider: the label follows by a binding, the slider and the property by a binding in both directions."));
                 return root;
             })

CNAUI_SAMPLE("javafx.beans.property", "SimpleStringProperty",
             "Two text fields bound in both directions share one value; a third field is bound in one direction and cannot be typed in while it is bound.",
             [](samples::Context& context) -> NodePtr {
                 auto root = std::make_shared<layout::VBox>(10);
                 auto first = std::make_shared<TextField>("shared text"), second = std::make_shared<TextField>(), follower = std::make_shared<TextField>();
                 second->textProperty().bindBidirectional(first->textProperty());
                 follower->textProperty().bind(first->textProperty().concat(" (bound)"));
                 auto bound = std::make_shared<CheckBox>("third field bound");
                 bound->setSelected(true);
                 bound->selectedProperty().addListener([follower, first, &context](const auto&, bool, bool on) {
                     if (on)
                         follower->textProperty().bind(first->textProperty().concat(" (bound)"));
                     else
                         follower->textProperty().unbind();
                     context.log(std::format("isBound() = {}", follower->textProperty().isBound()));
                 });
                 root->getChildren().addAll(row({std::make_shared<Label>("first"), first}), row({std::make_shared<Label>("second"), second}),
                                            row({std::make_shared<Label>("third"), follower, bound}));
                 return root;
             })

CNAUI_SAMPLE("javafx.beans.property", "ReadOnlyIntegerWrapper",
             "A class gives out a read-only view of a property that only it can change: the wrapper changes, the read-only property follows.",
             [](samples::Context& context) -> NodePtr {
                 struct Counter
                 {
                     ReadOnlyIntegerWrapper count{0};
                     util::ScopedSubscription listening;
                 };
                 auto root = std::make_shared<layout::VBox>(10);
                 auto counter = samples::keep(*root, std::make_shared<Counter>());
                 auto shown = std::make_shared<Label>();
                 shown->textProperty().bind(counter->count.getReadOnlyProperty().asString("read-only view: %d"));
                 counter->listening = counter->count.getReadOnlyProperty().addListener([&context](const auto&, int, int now) { context.log(std::format("the view says {}", now)); });
                 root->getChildren().addAll(row({button("count up", [counter] { counter->count.set(counter->count.get() + 1); }), shown}));
                 return root;
             })

CNAUI_SAMPLE("javafx.beans.property", "ReadOnlyProperty",
             "A player keeps one property of every kind and gives each out read-only: ReadOnlyStringProperty, ReadOnlyIntegerProperty, "
             "ReadOnlyLongProperty, ReadOnlyFloatProperty, ReadOnlyDoubleProperty, ReadOnlyBooleanProperty, ReadOnlyObjectProperty and the "
             "collection kinds ReadOnlyListProperty, ReadOnlySetProperty and ReadOnlyMapProperty, each from its ReadOnly...Wrapper. Only the "
             "player's own methods, the buttons, change them; the labels read them through ObservableValue and hear them through ChangeListener "
             "and InvalidationListener.",
             [](samples::Context& context) -> NodePtr {
                 class Player
                 {
                 public:
                     [[nodiscard]] ReadOnlyStringProperty& nameProperty() { return name_.getReadOnlyProperty(); }
                     [[nodiscard]] ReadOnlyIntegerProperty& levelProperty() { return level_.getReadOnlyProperty(); }
                     [[nodiscard]] ReadOnlyLongProperty& pointsProperty() { return points_.getReadOnlyProperty(); }
                     [[nodiscard]] ReadOnlyFloatProperty& speedProperty() { return speed_.getReadOnlyProperty(); }
                     [[nodiscard]] ReadOnlyDoubleProperty& healthProperty() { return health_.getReadOnlyProperty(); }
                     [[nodiscard]] ReadOnlyBooleanProperty& aliveProperty() { return alive_.getReadOnlyProperty(); }
                     [[nodiscard]] ReadOnlyObjectProperty<paint::Color>& colorProperty() { return color_.getReadOnlyProperty(); }
                     [[nodiscard]] ReadOnlyListProperty<std::string>& itemsProperty() { return items_.getReadOnlyProperty(); }
                     [[nodiscard]] ReadOnlySetProperty<std::string>& badgesProperty() { return badges_.getReadOnlyProperty(); }
                     [[nodiscard]] ReadOnlyMapProperty<std::string, int>& scoresProperty() { return scores_.getReadOnlyProperty(); }
                     void levelUp()
                     {
                         level_.set(level_.get() + 1);
                         points_.set(points_.get() + 1000);
                         speed_.set(speed_.get() * 1.1F);
                         items_.get()->add("item " + std::to_string(level_.get()));
                         badges_.get()->add(level_.get() % 2 == 0 ? "even" : "odd");
                         scores_.get()->put("level " + std::to_string(level_.get()), static_cast<int>(points_.get()));
                     }
                     void hit()
                     {
                         health_.set(std::max(0.0, health_.get() - 30));
                         alive_.set(health_.get() > 0);
                         color_.set(alive_.get() ? paint::Color::ORANGE : paint::Color::GRAY);
                     }
                     void rename() { name_.set(name_.get() == "Ada" ? "Grace" : "Ada"); }

                 private:
                     ReadOnlyStringWrapper name_{this, "name", "Ada"};
                     ReadOnlyIntegerWrapper level_{this, "level", 1};
                     ReadOnlyLongWrapper points_{this, "points", 0};
                     ReadOnlyFloatWrapper speed_{this, "speed", 1.0F};
                     ReadOnlyDoubleWrapper health_{this, "health", 100};
                     ReadOnlyBooleanWrapper alive_{this, "alive", true};
                     ReadOnlyObjectWrapper<paint::Color> color_{this, "color", paint::Color::GREEN};
                     ReadOnlyListWrapper<std::string> items_{this, "items", collections::FXCollections::observableArrayList<std::string>()};
                     ReadOnlySetWrapper<std::string> badges_{this, "badges", collections::FXCollections::observableSet<std::string>()};
                     ReadOnlyMapWrapper<std::string, int> scores_{this, "scores", collections::FXCollections::observableHashMap<std::string, int>()};
                 };
                 struct State
                 {
                     Player player;
                     std::vector<util::ScopedSubscription> listening;
                 };
                 auto root = std::make_shared<layout::VBox>(10);
                 auto state = samples::keep(*root, std::make_shared<State>());
                 auto& player = state->player;
                 auto shown = std::make_shared<Label>();
                 auto swatch = std::make_shared<shape::Rectangle>(16, 16);
                 // What every label reads: the values through ObservableValue, the interface of all of them.
                 const auto describe = [state, shown, swatch] {
                     auto& p = state->player;
                     const beans::value::ObservableValue<std::string>& name = p.nameProperty();
                     const beans::value::ObservableValue<int>& level = p.levelProperty();
                     shown->setText(std::format("{} level {}, {} points, speed {:.2f}, health {:.0f}, {}; {} items, badges {}, {} scores", name.getValue(), level.getValue(),
                                                p.pointsProperty().get(), p.speedProperty().get(), p.healthProperty().get(), p.aliveProperty().get() ? "alive" : "out",
                                                p.itemsProperty().get()->size(), p.badgesProperty().get()->toString(), p.scoresProperty().get()->size()));
                     swatch->setFill(p.colorProperty().get());
                 };
                 describe();
                 // A ChangeListener hears old and new value; an InvalidationListener only that something changed.
                 const beans::value::ChangeListener<int> levelHeard = [&context](const beans::value::ObservableValue<int>&, const int& old, const int& now) {
                     context.log(std::format("ChangeListener: level {} -> {}", old, now));
                 };
                 const beans::InvalidationListener anyHeard([describe](const beans::Observable&) { describe(); });
                 state->listening.emplace_back(player.levelProperty().addListener(levelHeard));
                 for (beans::Observable* each : std::initializer_list<beans::Observable*>{&player.nameProperty(), &player.levelProperty(), &player.pointsProperty(), &player.speedProperty(),
                                                                                         &player.healthProperty(), &player.aliveProperty(), &player.colorProperty(), &player.itemsProperty(),
                                                                                         &player.badgesProperty(), &player.scoresProperty()})
                     state->listening.emplace_back(each->addListener(anyHeard));
                 root->getChildren().addAll(row({swatch, shown}), row({button("level up", [state] { state->player.levelUp(); }), button("hit", [state] { state->player.hit(); }),
                                                                       button("rename", [state] { state->player.rename(); }),
                                                                       button("toString", [state, &context] { context.log(state->player.levelProperty().toString()); })}));
                 return root;
             })

CNAUI_SAMPLE("javafx.beans.property", "Property",
             "The writable kinds: StringProperty, IntegerProperty, LongProperty, FloatProperty, BooleanProperty, ObjectProperty and SetProperty, "
             "each a Property of its type, which can be bound, set and asked whether it is bound.",
             [](samples::Context& context) -> NodePtr {
                 struct State
                 {
                     StringProperty title{"untitled"};
                     IntegerProperty copies{1};
                     LongProperty bytes{1024};
                     FloatProperty zoom{1.0F};
                     BooleanProperty draft{true};
                     ObjectProperty<paint::Color> ink{paint::Color::NAVY};
                     SetProperty<std::string> tags{collections::FXCollections::observableSet<std::string>("new")};
                 };
                 auto root = std::make_shared<layout::VBox>(10);
                 auto state = samples::keep(*root, std::make_shared<State>());
                 auto field = std::make_shared<TextField>();
                 state->title.bindBidirectional(field->textProperty());
                 auto shown = std::make_shared<Label>();
                 const auto show = [state, shown] {
                     shown->setText(std::format("\"{}\", {} copies, {} bytes, zoom {:.1f}, {}, ink {}, tags {}", state->title.get(), state->copies.get(), state->bytes.get(),
                                                state->zoom.get(), state->draft.get() ? "draft" : "final", state->ink.get().toString(), state->tags.get()->toString()));
                 };
                 show();
                 // Every kind is a Property<T>: one function serves them all.
                 const auto step = []<typename T>(Property<T>& property, T by) { property.setValue(property.getValue() + by); };
                 root->getChildren().addAll(
                     row({std::make_shared<Label>("title"), field}), shown,
                     row({button("copies + 1", [state, show, step] { step(state->copies, 1); show(); }), button("bytes x 2", [state, show] { state->bytes.set(state->bytes.get() * 2); show(); }),
                          button("zoom + 0.5", [state, show, step] { step(state->zoom, 0.5F); show(); }), button("final", [state, show] { state->draft.set(false); show(); }),
                          button("red ink", [state, show] { state->ink.set(paint::Color::RED); show(); }),
                          button("tag \"sent\"", [state, show] { state->tags.get()->add("sent"); show(); }),
                          button("show", [show] { show(); }),
                          button("isBound", [state, &context] { context.log(std::format("title isBound() = {} (bound both ways, not one way)", state->title.isBound())); })}));
                 return root;
             })

CNAUI_SAMPLE("javafx.beans.binding", "Bindings",
             "Bindings compute a value from others and follow them: arithmetic, comparisons, conditions with when/then/otherwise, texts with concat "
             "and format, the smaller and the larger of two values.",
             [](samples::Context& context) -> NodePtr {
                 auto root = std::make_shared<layout::VBox>(10);
                 auto width = std::make_shared<Slider>(10, 200, 120), height = std::make_shared<Slider>(10, 120, 60);
                 auto rectangle = std::make_shared<shape::Rectangle>();
                 rectangle->widthProperty().bind(width->valueProperty());
                 rectangle->heightProperty().bind(height->valueProperty());
                 rectangle->fillProperty().bind(Bindings::when(width->valueProperty().greaterThan(height->valueProperty()))
                                                    .then(paint::Paint(paint::Color::CORNFLOWERBLUE))
                                                    .otherwise(paint::Paint(paint::Color::ORANGE)));
                 auto area = std::make_shared<Label>(), shape = std::make_shared<Label>(), extremes = std::make_shared<Label>();
                 area->textProperty().bind(Bindings::format("area {:.0f}, perimeter {:.0f}", width->valueProperty().multiply(height->valueProperty()),
                                                            width->valueProperty().add(height->valueProperty())->multiply(2)));
                 const auto difference = width->valueProperty().subtract(height->valueProperty());
                 shape->textProperty().bind(Bindings::when(difference->lessThan(5.0)->and_(difference->greaterThan(-5.0))).then("nearly a square").otherwise(
                     *Bindings::concat("wider than high: ", width->valueProperty().greaterThan(height->valueProperty()))));
                 extremes->textProperty().bind(Bindings::format("min {:.0f}, max {:.0f}", Bindings::min(width->valueProperty(), height->valueProperty()),
                                                                Bindings::max(width->valueProperty(), height->valueProperty())));
                 root->getChildren().addAll(row({std::make_shared<Label>("width"), width}), row({std::make_shared<Label>("height"), height}), rectangle, area, shape, extremes);
                 context.log("move the sliders: the rectangle is blue while it is wider than high");
                 return root;
             })

namespace
{
    struct Address
    {
        SimpleStringProperty street{"Main Street"};
        SimpleStringProperty& streetProperty() { return street; }
    };
    struct Person
    {
        SimpleObjectProperty<std::shared_ptr<Address>> address{std::make_shared<Address>()};
        SimpleObjectProperty<std::shared_ptr<Address>>& addressProperty() { return address; }
    };
}

CNAUI_SAMPLE("javafx.beans.binding", "Bindings.select",
             "A binding to the end of a chain, person.address.street: it follows every link, and where a link holds nothing it has the default "
             "value. JavaFX names the steps by strings; here they are member functions.",
             [](samples::Context& context) -> NodePtr {
                 struct State
                 {
                     SimpleObjectProperty<std::shared_ptr<Person>> person{std::make_shared<Person>()};
                     beans::binding::BindingPtr<std::string> street;
                     std::shared_ptr<Address> other = std::make_shared<Address>();
                 };
                 auto root = std::make_shared<layout::VBox>(10);
                 auto state = samples::keep(*root, std::make_shared<State>());
                 state->other->street.set("Other Road");
                 state->street = Bindings::selectString(state->person, &Person::addressProperty, &Address::streetProperty);
                 auto shown = std::make_shared<Label>();
                 shown->textProperty().bind(Bindings::concat("street: '", *state->street, "'"));
                 root->getChildren().addAll(shown, row({button("rename the street", [state] { if (auto p = state->person.get(); p && p->address.get()) p->address.get()->street.set("Renamed Street"); }),
                                                       button("another address", [state] { if (auto p = state->person.get()) p->address.set(state->other); }),
                                                       button("no address", [state] { if (auto p = state->person.get()) p->address.set(nullptr); }),
                                                       button("no person", [state] { state->person.set(nullptr); }),
                                                       button("new person", [state] { state->person.set(std::make_shared<Person>()); })}));
                 context.log("each button changes one link of the chain");
                 return root;
             })
