// SPDX-License-Identifier: MIT
// How events travel (javafx.event): an EventTarget of the program's own that builds its EventDispatchChain, dispatchers of nodes that
// watch, change or stop what passes through them, and EventHandler objects.
#include <format>

#include <CNAUI/event/EventTarget.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/input/InputEvents.hpp>
#include <CNAUI/scene/layout/StackPane.hpp>
#include <CNAUI/scene/paint/Color.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using control::Label;
using samples::button;
using samples::group;
using samples::row;

namespace
{
    class ReadingEvent final : public event::Event
    {
    public:
        static const event::EventType<ReadingEvent> READING;
        explicit ReadingEvent(double degrees) : Event(READING), degrees_(degrees) {}
        [[nodiscard]] double getDegrees() const { return degrees_; }

    private:
        double degrees_;
    };
    constexpr event::EventType<ReadingEvent> ReadingEvent::READING{event::Event::ANY, "READING"};

    /// A target that is no node: a thermostat inside a house. Its chain holds the house first, then the thermostat, so the filters of
    /// the house hear an event before the thermostat does and its handlers after.
    class Place : public event::EventTarget
    {
    public:
        Place(std::string called, Place* outer) : name(std::move(called)), outer_(outer) {}
        void buildEventDispatchChain(event::EventDispatchChain& chain) override
        {
            for (Place* place = this; place != nullptr; place = place->outer_)
                chain.prepend(*place, nullptr);
        }
        std::string name;

    private:
        Place* outer_;
    };
}

CNAUI_SAMPLE("javafx.event", "EventDispatcher",
             "Events travel along an EventDispatchChain that their target builds: a thermostat of the program's own, which is no node, puts its "
             "house before itself, and an event fired at it goes through the filters of the house, the thermostat, and back through the "
             "handlers of the house. Below, the dispatchers of nodes: one logs every mouse event that passes, one can stop them, and the "
             "inner box keeps its own dispatcher.",
             [](samples::Context& context) -> NodePtr {
                 struct State
                 {
                     Place house{"house", nullptr};
                     Place thermostat{"thermostat", &house};
                     std::vector<util::ScopedSubscription> listening;
                 };
                 auto state = std::make_shared<State>();
                 for (Place* place : {&state->house, &state->thermostat})
                 {
                     state->listening.emplace_back(place->addEventFilter(ReadingEvent::READING, [&context, place](ReadingEvent& e) {
                         context.log(std::format("filter of the {}: {:.1f} degrees, source {}", place->name, e.getDegrees(), static_cast<Place*>(e.getSource())->name));
                     }));
                     state->listening.emplace_back(place->addEventHandler(ReadingEvent::READING, event::EventHandler<ReadingEvent>([&context, place](ReadingEvent& e) {
                         context.log(std::format("handler of the {}: target {}", place->name, static_cast<Place*>(e.getTarget())->name));
                     })));
                 }
                 auto fire = button("fire a reading at the thermostat", [state] { event::Event::fireEvent(state->thermostat, ReadingEvent(21.5)); });

                 auto inner = std::make_shared<layout::StackPane>(std::make_shared<Label>("inner box: click or move here"));
                 inner->setStyle("-fx-background-color: #d3f9d8; -fx-padding: 20;");
                 auto outer = std::make_shared<layout::StackPane>(inner);
                 outer->setStyle("-fx-background-color: #e7f5ff; -fx-padding: 25;");
                 auto stop = std::make_shared<control::CheckBox>("the outer dispatcher stops mouse presses");
                 const auto original = outer->getEventDispatcher();
                 outer->setEventDispatcher([original, stop, &context](event::Event& e, event::EventDispatchChain& tail) -> event::Event* {
                     if (e.getEventType().isA(input::MouseEvent::MOUSE_PRESSED) || e.getEventType().isA(input::MouseEvent::MOUSE_RELEASED))
                     {
                         context.log(std::format("outer dispatcher: {}{}", e.getEventType().getName(), stop->isSelected() ? ", stopped" : ""));
                         if (stop->isSelected())
                             return nullptr; // the event goes no further
                     }
                     return original->dispatchEvent(e, tail);
                 });
                 inner->setOnMousePressed([&context](input::MouseEvent&) { context.log("  the inner box heard the press"); });
                 outer->setOnMouseReleased([&context](input::MouseEvent&) { context.log("  the outer box heard the release"); });
                 samples::keep(*outer, state);
                 return std::make_shared<layout::VBox>(12, group("an EventTarget of one's own", {fire}), group("dispatchers of nodes", {stop, outer}));
             })
