// SPDX-License-Identifier: MIT
// The foundations: properties of every type, events and how they travel, geometry, durations and other utilities, and the
// string converters.
#include <format>

#include <CNAUI/beans/binding/Bindings.hpp>
#include <CNAUI/beans/property/Properties.hpp>
#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/event/ActionEvent.hpp>
#include <CNAUI/event/Event.hpp>
#include <CNAUI/event/EventType.hpp>
#include <CNAUI/geometry/BoundingBox.hpp>
#include <CNAUI/geometry/Dimension2D.hpp>
#include <CNAUI/geometry/Point2D.hpp>
#include <CNAUI/geometry/Point3D.hpp>
#include <CNAUI/geometry/Rectangle2D.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/layout/GridPane.hpp>
#include <CNAUI/scene/layout/StackPane.hpp>
#include <CNAUI/util/Duration.hpp>
#include <CNAUI/util/Pair.hpp>
#include <CNAUI/util/converter/BooleanStringConverter.hpp>
#include <CNAUI/util/converter/ByteStringConverter.hpp>
#include <CNAUI/util/converter/CharacterStringConverter.hpp>
#include <CNAUI/util/converter/DefaultStringConverter.hpp>
#include <CNAUI/util/converter/FloatStringConverter.hpp>
#include <CNAUI/util/converter/LocalDateTimeStringConverter.hpp>
#include <CNAUI/util/converter/LocalTimeStringConverter.hpp>
#include <CNAUI/util/converter/ShortStringConverter.hpp>
#include <CNAUI/util/converter/CurrencyStringConverter.hpp>
#include <CNAUI/util/converter/DoubleStringConverter.hpp>
#include <CNAUI/util/converter/IntegerStringConverter.hpp>
#include <CNAUI/util/converter/LocalDateStringConverter.hpp>
#include <CNAUI/util/converter/LongStringConverter.hpp>
#include <CNAUI/util/converter/NumberStringConverter.hpp>
#include <CNAUI/util/converter/PercentageStringConverter.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::beans::property;
using control::Label;
using samples::button;
using samples::group;
using samples::row;

CNAUI_SAMPLE("javafx.beans.property", "SimpleIntegerProperty",
             "A property of each type, with its read-only wrapper and the collections as properties (a list, a set and a map) that report the "
             "changes of their content and keep their size and emptiness as properties.",
             [](samples::Context& context) -> NodePtr {
                 struct State
                 {
                     SimpleBooleanProperty flag{true};
                     SimpleIntegerProperty count{3};
                     SimpleLongProperty big{10'000'000'000LL};
                     SimpleFloatProperty ratio{0.5F};
                     SimpleDoubleProperty share{0.25};
                     SimpleStringProperty word{"seven"};
                     SimpleObjectProperty<std::shared_ptr<std::string>> object{std::make_shared<std::string>("an object")};
                     ReadOnlyBooleanWrapper readOnlyFlag{false};
                     ReadOnlyLongWrapper readOnlyBig{1};
                     ReadOnlyFloatWrapper readOnlyRatio{1.5F};
                     ReadOnlyDoubleWrapper readOnlyShare{2.5};
                     ReadOnlyStringWrapper readOnlyWord{"read only"};
                     ReadOnlyObjectWrapper<int> readOnlyObject{42};
                     SimpleListProperty<std::string> list{collections::FXCollections::observableArrayList<std::string>("a", "b")};
                     SimpleSetProperty<int> set{collections::FXCollections::observableSet<int>(1, 2)};
                     SimpleMapProperty<std::string, int> map{collections::FXCollections::observableHashMap<std::string, int>()};
                     std::vector<util::ScopedSubscription> listening;
                 };
                 auto root = std::make_shared<layout::VBox>(10);
                 auto state = samples::keep(*root, std::make_shared<State>());
                 auto grid = std::make_shared<layout::GridPane>();
                 grid->setHgap(16);
                 grid->setVgap(4);
                 int at = 0;
                 const auto show = [&](const std::string& name, const auto& property) {
                     auto value = std::make_shared<Label>();
                     value->textProperty().bind(property.asString());
                     grid->addRow(at++, std::make_shared<Label>(name), value);
                 };
                 show("SimpleBooleanProperty", state->flag);
                 show("SimpleIntegerProperty", state->count);
                 show("SimpleLongProperty", state->big);
                 show("SimpleFloatProperty", state->ratio);
                 show("SimpleDoubleProperty", state->share);
                 show("SimpleStringProperty", state->word);
                 show("ReadOnlyBooleanWrapper", state->readOnlyFlag.getReadOnlyProperty());
                 show("ReadOnlyLongWrapper", state->readOnlyBig.getReadOnlyProperty());
                 show("ReadOnlyFloatWrapper", state->readOnlyRatio.getReadOnlyProperty());
                 show("ReadOnlyDoubleWrapper", state->readOnlyShare.getReadOnlyProperty());
                 show("ReadOnlyStringWrapper", state->readOnlyWord.getReadOnlyProperty());
                 show("ReadOnlyObjectWrapper", state->readOnlyObject.getReadOnlyProperty());
                 auto listSize = std::make_shared<Label>();
                 listSize->textProperty().bind(beans::binding::Bindings::format("size {}, empty {}", state->list.sizeProperty(), state->list.emptyProperty()));
                 grid->addRow(at++, std::make_shared<Label>("SimpleListProperty"), listSize);
                 state->listening.emplace_back(state->list.addListener([&context](collections::ObservableList<std::string>::Change& c) {
                     while (c.next())
                         context.log(std::format("list content: {} at {}", c.wasAdded() ? "added" : "removed", c.getFrom()));
                 }));
                 state->listening.emplace_back(state->set.addListener([&context](const collections::ObservableSet<int>::Change& c) {
                     context.log(c.wasAdded() ? std::format("set content: added {}", *c.getElementAdded()) : std::format("set content: removed {}", *c.getElementRemoved()));
                 }));
                 state->listening.emplace_back(state->map.addListener([&context](const collections::ObservableMap<std::string, int>::Change& c) {
                     context.log("map content: " + c.getKey() + (c.wasAdded() ? std::format(" = {}", c.getValueAdded()) : std::string(" removed")));
                 }));
                 state->listening.emplace_back(state->count.addListener([&context](const auto&, int old, int now) { context.log(std::format("count {} -> {}", old, now)); }));
                 root->getChildren().addAll(
                     grid, row({button("change each", [state] {
                                    state->flag.set(!state->flag.get());
                                    state->count.set(state->count.get() + 1);
                                    state->big.set(state->big.get() * 2);
                                    state->ratio.set(state->ratio.get() / 2);
                                    state->share.set(state->share.get() + 0.25);
                                    state->word.set(state->word.get() + "!");
                                    state->readOnlyFlag.set(!state->readOnlyFlag.get());
                                    state->readOnlyBig.set(state->readOnlyBig.get() + 1);
                                    state->readOnlyRatio.set(state->readOnlyRatio.get() * 2);
                                    state->readOnlyShare.set(-state->readOnlyShare.get());
                                    state->readOnlyWord.set(state->readOnlyWord.get() == "read only" ? "changed" : "read only");
                                    state->readOnlyObject.set(state->readOnlyObject.get() + 1);
                                }),
                               button("list: add", [state] { state->list.get()->add("c"); }), button("set: add 3", [state] { state->set.get()->add(3); }),
                               button("map: put", [state] { state->map.get()->put("key", static_cast<int>(state->map.get()->size()) + 1); }),
                               button("another list", [state] { state->list.set(collections::FXCollections::observableArrayList<std::string>("x")); })}));
                 return root;
             })

namespace
{
    /// An event type of its own, below Event.ANY, as an application defines one.
    class AlarmEvent final : public event::Event
    {
    public:
        static const event::EventType<AlarmEvent> ANY;
        static const event::EventType<AlarmEvent> RINGING;
        explicit AlarmEvent(std::string why) : Event(RINGING), why_(std::move(why)) {}
        [[nodiscard]] const std::string& getWhy() const { return why_; }

    private:
        std::string why_;
    };
    constexpr event::EventType<AlarmEvent> AlarmEvent::ANY{event::Event::ANY, "ALARM"};
    constexpr event::EventType<AlarmEvent> AlarmEvent::RINGING{AlarmEvent::ANY, "RINGING"};
}

CNAUI_SAMPLE("javafx.event", "Event",
             "An event travels down from the scene to its target through the filters of the parents, then up again through their handlers; "
             "consuming it stops it. Event types form a tree, and an application can add its own, as this ALARM and its RINGING.",
             [](samples::Context& context) -> NodePtr {
                 auto inner = std::make_shared<layout::StackPane>(std::make_shared<Label>("inner"));
                 inner->setPrefSize(160, 60);
                 inner->setStyle("-fx-background-color: #ffe8cc; -fx-border-color: #e8590c;");
                 auto middle = std::make_shared<layout::StackPane>(inner);
                 middle->setPadding(geometry::Insets(20));
                 middle->setStyle("-fx-background-color: #e7f5ff; -fx-border-color: #1971c2;");
                 auto outer = std::make_shared<layout::StackPane>(middle);
                 outer->setPadding(geometry::Insets(20));
                 outer->setStyle("-fx-background-color: #f3f0ff; -fx-border-color: #5f3dc4;");
                 outer->setMaxSize(320, 180);
                 auto consumeInMiddle = std::make_shared<control::CheckBox>("the middle filter consumes");
                 for (const auto& [node, name] : {std::pair{outer.get(), "outer"}, std::pair{middle.get(), "middle"}, std::pair{inner.get(), "inner"}})
                 {
                     node->addEventFilter(AlarmEvent::ANY, [&context, name, consumeInMiddle](AlarmEvent& e) {
                         context.log(std::format("filter of {}: {} ({})", name, e.getEventType().getName(), e.getWhy()));
                         if (std::string_view(name) == "middle" && consumeInMiddle->isSelected())
                             e.consume();
                     });
                     node->addEventHandler(AlarmEvent::RINGING, [&context, name](AlarmEvent& e) { context.log(std::format("handler of {}: {}", name, e.getEventType().getName())); });
                 }
                 return std::make_shared<layout::VBox>(10, outer, row({button("fire an ALARM at inner", [inner] { inner->fireEvent(AlarmEvent("a test")); }), consumeInMiddle}),
                                                       std::make_shared<Label>(std::format("RINGING is below {}, which is below {}", AlarmEvent::RINGING.getSuperType()->getName(),
                                                                                           AlarmEvent::ANY.getSuperType()->getName())));
             })

CNAUI_SAMPLE("javafx.geometry", "Point2D",
             "Values of geometry and time: points with their distances, midpoints, angles and products, boxes that contain and intersect, sizes, "
             "rectangles, insets; durations that add, multiply, compare and print; pairs.",
             [](samples::Context& context) -> NodePtr {
                 using namespace cnaui::geometry;
                 const Point2D a(3, 4), b(6, 8);
                 const Point3D p(1, 2, 2);
                 const BoundingBox box(0, 0, 100, 50), other(80, 40, 50, 50);
                 const Rectangle2D rectangle(10, 10, 30, 20);
                 const Dimension2D size(640, 480);
                 const auto d = util::Duration::seconds(1.5), e = util::Duration::millis(250);
                 const util::Pair<std::string, int> pair("answer", 42);
                 const std::vector<std::string> facts{
                     std::format("Point2D {} and {}: distance {:.2f}, midpoint {}, magnitude of a {:.1f}, dot product {:.0f}, angle {:.1f}°", a.toString(), b.toString(), a.distance(b),
                                 a.midpoint(b).toString(), a.magnitude(), a.dotProduct(b), a.angle(Point2D(1, 0))),
                     std::format("Point3D {}: magnitude {:.1f}, normalized {}", p.toString(), p.magnitude(), p.normalize().toString()),
                     std::format("BoundingBox {} contains 50,25: {}; intersects {}: {}", box.toString(), box.contains(50, 25), other.toString(), box.intersects(other)),
                     std::format("Rectangle2D {} contains 20,15: {}", rectangle.toString(), rectangle.contains(20, 15)),
                     std::format("Dimension2D {}", size.toString()),
                     std::format("Insets(1, 2, 3, 4): {}", Insets(1, 2, 3, 4).toString()),
                     std::format("Duration {} + {} = {}; times 3 = {}; {} > {}: {}", d.toString(), e.toString(), d.add(e).toString(), d.multiply(3).toString(), d.toString(), e.toString(), d > e),
                     std::format("Duration.valueOf(\"2.5s\") = {} ms", util::Duration::valueOf("2.5s").toMillis()),
                     std::format("Pair {} = {}", pair.getKey(), pair.getValue())};
                 auto box2 = std::make_shared<layout::VBox>(6);
                 for (const auto& fact : facts)
                 {
                     box2->getChildren().add(std::make_shared<Label>(fact));
                     context.log(fact);
                 }
                 return box2;
             })

CNAUI_SAMPLE("javafx.util.converter", "NumberStringConverter",
             "String converters turn values into texts and back: numbers with patterns, percentages, currencies, integers, longs, doubles, "
             "booleans, dates, times, small numbers, characters and texts as they are. Type a text and convert it: fromString, then toString.",
             [](samples::Context& context) -> NodePtr {
                 auto grid = std::make_shared<layout::GridPane>();
                 grid->setHgap(10);
                 grid->setVgap(6);
                 int at = 0;
                 const auto add = [&](const std::string& name, const std::string& start, std::function<std::string(const std::string&)> roundTrip) {
                     auto field = std::make_shared<control::TextField>(start);
                     auto result = std::make_shared<Label>();
                     auto convert = button("fromString, then toString", [field, result, roundTrip, name, &context] {
                         try
                         {
                             result->setText(roundTrip(field->getText()));
                         }
                         catch (const std::exception& problem)
                         {
                             result->setText(std::string("refused: ") + problem.what());
                         }
                         context.log(name + ": '" + field->getText() + "' -> '" + result->getText() + "'");
                     });
                     grid->addRow(at++, std::make_shared<Label>(name), field, convert, result);
                 };
                 using namespace cnaui::util::converter;
                 const auto through = [](auto converter) {
                     return [converter](const std::string& text) { return converter->toString(converter->fromString(text)); };
                 };
                 add("NumberStringConverter", "1234567.891", through(std::make_shared<NumberStringConverter>()));
                 add("NumberStringConverter(\"0.00\")", "3.14159", through(std::make_shared<NumberStringConverter>("0.00")));
                 add("PercentageStringConverter", "42%", through(std::make_shared<PercentageStringConverter>()));
                 add("CurrencyStringConverter", "$1,234.50", through(std::make_shared<CurrencyStringConverter>()));
                 add("IntegerStringConverter", "  17 ", through(std::make_shared<IntegerStringConverter>()));
                 add("LongStringConverter", "9000000000", through(std::make_shared<LongStringConverter>()));
                 add("DoubleStringConverter", "2.5e3", through(std::make_shared<DoubleStringConverter>()));
                 add("BooleanStringConverter", "TRUE", through(std::make_shared<BooleanStringConverter>()));
                 add("LocalDateStringConverter", "2026-12-26", through(std::make_shared<LocalDateStringConverter>()));
                 add("LocalDateStringConverter(\"dd.MM.yyyy\")", "26.12.2026", through(std::make_shared<LocalDateStringConverter>("dd.MM.yyyy")));
                 add("LocalTimeStringConverter(\"h:mm a\")", "12:05 AM", through(std::make_shared<LocalTimeStringConverter>("h:mm a")));
                 add("LocalDateTimeStringConverter", "2026-12-26 18:30", through(std::make_shared<LocalDateTimeStringConverter>()));
                 add("ByteStringConverter (try 300)", "12", through(std::make_shared<ByteStringConverter>()));
                 add("ShortStringConverter", "-7", through(std::make_shared<ShortStringConverter>()));
                 add("FloatStringConverter", "3.14159", through(std::make_shared<FloatStringConverter>()));
                 add("CharacterStringConverter", "hello", through(std::make_shared<CharacterStringConverter>()));
                 add("DefaultStringConverter", "as it is", through(std::make_shared<DefaultStringConverter>()));
                 return grid;
             })
