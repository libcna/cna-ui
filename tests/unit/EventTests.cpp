// SPDX-License-Identifier: MIT
#include <gtest/gtest.h>

#include "CNAUI/event/ActionEvent.hpp"
#include "CNAUI/event/EventTarget.hpp"

using namespace cnaui::event;

namespace
{
    class PressEvent : public Event
    {
    public:
        static const EventType<PressEvent> ANY;
        static const EventType<PressEvent> PRESSED;
        PressEvent() : Event(PRESSED) {}
    };
    constexpr EventType<PressEvent> PressEvent::ANY{Event::ANY, "PRESS"};
    constexpr EventType<PressEvent> PressEvent::PRESSED{PressEvent::ANY, "PRESSED"};

    class Target : public EventTarget, public std::enable_shared_from_this<Target>
    {
    public:
        explicit Target(std::shared_ptr<Target> parent = nullptr) : parent_(std::move(parent)) {}
        void buildEventDispatchChain(EventDispatchChain& chain) override
        {
            chain.append(*this, *this, shared_from_this());
            if (parent_)
                parent_->buildEventDispatchChain(chain);
        }
        void setOnPressed(EventHandler<PressEvent> h) { setEventHandler(PressEvent::PRESSED, std::move(h)); }

    private:
        std::shared_ptr<Target> parent_;
    };
}

TEST(Events, OrderMatchesJavaFx) // sequence observed on OpenJFX 21.0.5
{
    auto parent = std::make_shared<Target>();
    auto child = std::make_shared<Target>(parent);
    std::vector<std::string> log;
    const auto attach = [&](Target& t, const std::string& name) {
        t.addEventFilter(PressEvent::ANY, [&, name](Event& e) { log.push_back(name + " filter ANY"); EXPECT_EQ(e.getSource(), &t); });
        t.addEventFilter(PressEvent::PRESSED, [&log, name] { log.push_back(name + " filter PRESSED"); });
        t.addEventHandler(PressEvent::ANY, [&log, name] { log.push_back(name + " handler ANY"); });
        t.setOnPressed([&log, name] { log.push_back(name + " on"); });
        t.addEventHandler(PressEvent::PRESSED, [&log, name](const auto&) { log.push_back(name + " handler PRESSED"); });
    };
    attach(*parent, "p");
    attach(*child, "c");
    child->fireEvent(PressEvent());
    EXPECT_EQ(log, (std::vector<std::string>{"p filter PRESSED", "p filter ANY", "c filter PRESSED", "c filter ANY",
                                             "c handler PRESSED", "c on", "c handler ANY",
                                             "p handler PRESSED", "p on", "p handler ANY"}));
}

TEST(Events, ConsumeStopsAfterCurrentSource)
{
    auto parent = std::make_shared<Target>();
    auto child = std::make_shared<Target>(parent);
    std::string log;
    child->addEventHandler(PressEvent::PRESSED, [&](PressEvent& e) { log += "1"; e.consume(); });
    child->addEventHandler(PressEvent::PRESSED, [&] { log += "2"; });
    parent->addEventHandler(PressEvent::PRESSED, [&] { log += "p"; });
    PressEvent e;
    child->fireEvent(e);
    EXPECT_EQ(log, "12");
    EXPECT_TRUE(e.isConsumed());
    auto s = parent->addEventFilter(Event::ANY, [&](Event& f) { log += "f"; f.consume(); });
    child->fireEvent(PressEvent());
    EXPECT_EQ(log, "12f");
    parent->removeEventFilter(s);
    child->fireEvent(PressEvent());
    EXPECT_EQ(log, "12f12");
}

TEST(Events, TargetMayDieDuringDispatch)
{
    auto parent = std::make_shared<Target>();
    auto child = std::make_shared<Target>(parent);
    bool reached = false;
    child->addEventHandler(PressEvent::PRESSED, [&] { child.reset(); });
    parent->addEventHandler(PressEvent::PRESSED, [&] { reached = true; });
    std::weak_ptr<Target> weak = child;
    child->fireEvent(PressEvent());
    EXPECT_TRUE(reached);
    EXPECT_TRUE(weak.expired());
}

TEST(Events, TypeHierarchy)
{
    EXPECT_TRUE(ActionEvent::ACTION.isA(Event::ANY));
    EXPECT_FALSE(ActionEvent::ACTION.isA(PressEvent::ANY));
    EXPECT_EQ(&ActionEvent::ANY, &ActionEvent::ACTION);
    EXPECT_EQ(ActionEvent::ACTION.getName(), "ACTION");
}
