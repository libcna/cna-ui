// SPDX-License-Identifier: MIT
// The numbers without an explanation were observed with JavaFX 21.
#include "UiFixture.hpp"

#include "CNAUI/animation/AnimationTimer.hpp"
#include "CNAUI/animation/FadeTransition.hpp"
#include "CNAUI/animation/FillTransition.hpp"
#include "CNAUI/animation/ParallelTransition.hpp"
#include "CNAUI/animation/PathTransition.hpp"
#include "CNAUI/animation/PauseTransition.hpp"
#include "CNAUI/animation/RotateTransition.hpp"
#include "CNAUI/animation/ScaleTransition.hpp"
#include "CNAUI/animation/SequentialTransition.hpp"
#include "CNAUI/animation/Timeline.hpp"
#include "CNAUI/animation/TranslateTransition.hpp"
#include "CNAUI/scene/shape/LineTo.hpp"
#include "CNAUI/scene/shape/MoveTo.hpp"
#include "CNAUI/scene/shape/Path.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"

using namespace cnaui::animation;
using namespace cnaui::scene;
using cnaui::beans::property::Property;
using cnaui::util::Duration;
using paint::Color;
using shape::Rectangle;
using Status = Animation::Status;

namespace
{
    Duration ms(double value) { return Duration::millis(value); }
    void expectCurve(const InterpolatorPtr& interpolator, std::vector<double> expected, double tolerance = 1e-9)
    {
        const double times[] = {0, 0.1, 0.2, 0.25, 0.5, 0.75, 0.8, 0.9, 1};
        for (std::size_t i = 0; i < expected.size(); ++i)
            EXPECT_NEAR(interpolator->interpolate(0.0, 1.0, times[i]), expected[i], tolerance) << times[i];
    }
}

class Animations : public cnaui::test::UiTest
{
protected:
    void pass(int millis) { frame(std::chrono::milliseconds(millis)); }
    Property<double> x{nullptr, "x", 5.0};
    std::vector<std::string> log;
};

TEST(Interpolator, Curves)
{
    expectCurve(Interpolator::LINEAR, {0, 0.1, 0.2, 0.25, 0.5, 0.75, 0.8, 0.9, 1});
    expectCurve(Interpolator::DISCRETE, {0, 0, 0, 0, 0, 0, 0, 0, 1});
    expectCurve(Interpolator::EASE_BOTH, {0, 0.03125, 0.125, 0.1875, 0.5, 0.8125, 0.875, 0.96875, 1});
    expectCurve(Interpolator::EASE_IN, {0, 0.0277777777777, 0.1111111111111, 0.1666666666666, 0.4444444444444, 0.7222222222222, 0.7777777777777, 0.8888888888888, 1});
    expectCurve(Interpolator::EASE_OUT, {0, 0.1111111111111, 0.2222222222222, 0.2777777777777, 0.5555555555555, 0.8333333333333, 0.8888888888888, 0.9722222222222, 1});
    expectCurve(Interpolator::SPLINE(0.25, 0.1, 0.25, 1), {0, 0.0947963, 0.2952443, 0.4085106, 0.8024034, 0.960459, 0.9756254, 0.9943165, 1}, 1e-3);
    EXPECT_THROW((void)Interpolator::SPLINE(2, 0, 0, 0), std::invalid_argument);
    EXPECT_EQ(Interpolator::LINEAR->interpolate(0, 3, 0.5), 2);
    EXPECT_EQ(Interpolator::LINEAR->interpolate(0, -3, 0.5), -1);
    EXPECT_FALSE(Interpolator::LINEAR->interpolate(false, true, 0.99));
    EXPECT_TRUE(Interpolator::LINEAR->interpolate(false, true, 1));
    EXPECT_EQ(Interpolator::LINEAR->interpolate(std::string("a"), "b", 0.5), "a");
    EXPECT_EQ(Interpolator::LINEAR->interpolate(paint::Paint(Color::RED), Color::BLUE, 1), paint::Paint(Color::BLUE));
}

TEST_F(Animations, Tangents)
{
    const auto check = [&](const InterpolatorPtr& first, const InterpolatorPtr& second, std::vector<double> expected) {
        auto line = std::make_shared<Timeline>(KeyFrame(ms(0), KeyValue(x, 10, first)), KeyFrame(ms(100), KeyValue(x, 20, second)));
        line->play();
        line->pause();
        for (std::size_t i = 0; i < expected.size(); ++i)
        {
            line->jumpTo(ms(25.0 * static_cast<double>(i)));
            EXPECT_NEAR(x.get(), expected[i], 1e-9);
        }
    };
    check(Interpolator::TANGENT(ms(20), 5, ms(20), 16), Interpolator::TANGENT(ms(50), 18, ms(10), 30), {10, 15.59375, 18.25, 19.28125, 20});
    check(Interpolator::LINEAR, Interpolator::TANGENT(ms(50), 18), {10, 11.375, 14.5, 17.875, 20});
    check(Interpolator::TANGENT(ms(20), 16), Interpolator::LINEAR, {10, 15.78125, 18.75, 19.84375, 20});
    check(Interpolator::EASE_BOTH, Interpolator::LINEAR, {10, 12.5, 15, 17.5, 20});
}

TEST_F(Animations, TimelinePositions)
{
    auto t = std::make_shared<Timeline>(KeyFrame(ms(100), KeyValue(x, 100)), KeyFrame(ms(200), "end2", KeyValue(x, 300)));
    EXPECT_EQ(t->getStatus(), Status::STOPPED);
    EXPECT_EQ(t->getTotalDuration(), ms(200));
    EXPECT_EQ(*t->getCuePoints().get("end2"), ms(200));
    EXPECT_EQ(t->getCurrentRate(), 0);
    t->jumpTo(ms(50));
    EXPECT_EQ(t->getCurrentTime(), ms(50));
    EXPECT_EQ(x.get(), 5); // it is stopped
    t->jumpTo("end");
    t->play();
    EXPECT_EQ(x.get(), 300);
    t->stop();
    x.set(5);
    t->play();
    EXPECT_EQ(t->getCurrentRate(), 1);
    t->pause();
    EXPECT_EQ(t->getCurrentRate(), 0);
    for (const auto& [time, value] : std::vector<std::pair<double, double>>{{50, 52.5}, {150, 200}, {900, 300}, {0, 5}})
    {
        t->jumpTo(ms(time));
        EXPECT_EQ(x.get(), value) << time;
        EXPECT_EQ(t->getCurrentTime(), ms(std::min(time, 200.0)));
    }
    t->stop();
    t->setCycleCount(3);
    t->setAutoReverse(true);
    EXPECT_EQ(t->getTotalDuration(), ms(600));
    t->playFrom(ms(250));
    EXPECT_EQ(t->getCurrentTime(), ms(150));
    EXPECT_EQ(t->getCurrentRate(), -1);
    EXPECT_EQ(x.get(), 200);
    t->stop();
    t->setCycleCount(Animation::INDEFINITE);
    EXPECT_TRUE(t->getTotalDuration().isIndefinite());
    EXPECT_THROW(t->setDelay(ms(-1)), std::invalid_argument);
    EXPECT_EQ(t->getDelay(), Duration::ZERO);
    EXPECT_THROW(KeyFrame(ms(-1)), std::invalid_argument);
}

TEST_F(Animations, TimelineRuns)
{
    const auto note = [&](const char* name) { return [this, name] { log.push_back(name + std::to_string(static_cast<int>(x.get()))); }; };
    std::weak_ptr<Timeline> weak;
    {
        // Nobody holds it but itself.
        auto t = std::make_shared<Timeline>(KeyFrame(ms(100), note("a"), KeyValue(x, 100)), KeyFrame(ms(200), note("b"), KeyValue(x, 300)));
        t->setCycleCount(2);
        t->setAutoReverse(true);
        t->setOnFinished(note("end"));
        t->play();
        weak = t;
    }
    pass(16);
    EXPECT_EQ(x.get(), 5); // the first frame only starts the clock
    pass(50);
    EXPECT_EQ(x.get(), 52.5);
    pass(110); // a handler sees the values of its own time
    EXPECT_EQ(log, (std::vector<std::string>{"a100"}));
    EXPECT_EQ(x.get(), 220);
    pass(80);
    EXPECT_EQ(log, (std::vector<std::string>{"a100", "b300"}));
    pass(500);
    EXPECT_EQ(log, (std::vector<std::string>{"a100", "b300", "a100", "end5"}));
    pass(16);
    EXPECT_TRUE(weak.expired());
}

TEST_F(Animations, DelayRateAndRestart)
{
    auto t = std::make_shared<Timeline>(KeyFrame(Duration::ZERO, KeyValue(x, 20)), KeyFrame(ms(60), KeyValue(x, 40)));
    t->setDelay(ms(100));
    t->play();
    pass(16);
    pass(90);
    EXPECT_EQ(x.get(), 5);
    EXPECT_EQ(t->getStatus(), Status::RUNNING);
    pass(40);
    EXPECT_EQ(x.get(), 30);
    t->setRate(-1);
    pass(15);
    EXPECT_EQ(x.get(), 25);
    pass(100);
    EXPECT_EQ(t->getStatus(), Status::STOPPED);
    EXPECT_EQ(x.get(), 20);
    t->setDelay(Duration::ZERO);
    t->play(); // from the end, because it runs backwards
    EXPECT_EQ(t->getCurrentTime(), ms(60));
    pass(16);
    pass(30);
    EXPECT_EQ(x.get(), 30);
    t->playFromStart();
    EXPECT_EQ(t->getRate(), 1);
    pass(16);
    EXPECT_EQ(x.get(), 20);
    // Nothing lasts no time at all.
    auto none = std::make_shared<Timeline>(KeyFrame(Duration::ZERO, KeyValue(x, 9)));
    none->setOnFinished([&] { log.push_back("none"); });
    none->play();
    EXPECT_EQ(log.size(), 1U);
    EXPECT_EQ(none->getStatus(), Status::STOPPED);
    EXPECT_EQ(x.get(), 20);
}

TEST_F(Animations, HandlersMayInterfere)
{
    auto t = std::make_shared<Timeline>();
    t->getKeyFrames().add(KeyFrame(ms(10), [raw = t.get()] { raw->stop(); }, KeyValue(x, 10)));
    t->getKeyFrames().add(KeyFrame(ms(20), [&] { log.push_back("late"); }, KeyValue(x, 20)));
    t->setCycleCount(Animation::INDEFINITE);
    t->play();
    pass(16);
    pass(50);
    EXPECT_TRUE(log.empty());
    EXPECT_EQ(x.get(), 10);
    // A property that goes away.
    auto gone = std::make_unique<Property<double>>(nullptr, "gone", 0.0);
    auto u = std::make_shared<Timeline>(KeyFrame(ms(100), KeyValue(*gone, 1), KeyValue(x, 110)));
    u->play();
    pass(16);
    gone.reset();
    pass(50);
    EXPECT_EQ(x.get(), 60);
}

TEST_F(Animations, Transitions)
{
    auto r = std::make_shared<Rectangle>(10, 10);
    const auto at = [](Animation& a, double time) {
        a.play();
        a.pause();
        a.jumpTo(ms(time));
        a.stop();
    };
    TranslateTransition move(ms(100), r);
    EXPECT_TRUE(std::isnan(move.getFromX()));
    EXPECT_EQ(move.getInterpolator(), Interpolator::EASE_BOTH);
    EXPECT_EQ(TranslateTransition().getDuration(), ms(400));
    move.setInterpolator(Interpolator::LINEAR);
    move.setByX(50);
    r->setTranslateX(10);
    at(move, 50);
    EXPECT_EQ(r->getTranslateX(), 35);
    FadeTransition fade(ms(100), r);
    fade.setFromValue(1);
    fade.setToValue(-3);
    at(fade, 100);
    EXPECT_EQ(r->getOpacity(), 0);
    ScaleTransition scale(ms(100), r);
    scale.setToY(3);
    at(scale, 50);
    EXPECT_EQ(r->getScaleX(), 1);
    EXPECT_EQ(r->getScaleY(), 2);
    FillTransition fill(ms(100), r, Color::RED, Color::BLUE);
    fill.setInterpolator(Interpolator::LINEAR);
    at(fill, 50);
    EXPECT_EQ(*r->getFill().asColor(), Color::RED.interpolate(Color::BLUE, 0.5));

    r->setTranslateX(0);
    r->setLayoutX(1000);
    auto path = std::make_shared<shape::Path>(std::make_shared<shape::MoveTo>(0, 0), std::make_shared<shape::LineTo>(100, 0), std::make_shared<shape::LineTo>(100, 100));
    PathTransition along(ms(100), path, r);
    along.setInterpolator(Interpolator::LINEAR);
    along.setOrientation(PathTransition::OrientationType::ORTHOGONAL_TO_TANGENT);
    at(along, 25);
    EXPECT_EQ(r->getTranslateX(), 45);
    EXPECT_EQ(r->getTranslateY(), -5);
    EXPECT_EQ(r->getRotate(), 0);
    at(along, 75);
    EXPECT_EQ(r->getTranslateX(), 95);
    EXPECT_EQ(r->getTranslateY(), 45);
    EXPECT_EQ(r->getRotate(), 90);
}

TEST_F(Animations, Sequences)
{
    auto r = std::make_shared<Rectangle>(10, 10);
    auto a = std::make_shared<TranslateTransition>(ms(100)), b = std::make_shared<TranslateTransition>(ms(100));
    a->setByX(50);
    b->setByX(30);
    a->setInterpolator(Interpolator::LINEAR);
    b->setInterpolator(Interpolator::LINEAR);
    auto s = std::make_shared<SequentialTransition>(r, a, b);
    s->setCycleCount(2);
    EXPECT_EQ(s->getTotalDuration(), ms(400));
    EXPECT_THROW(a->play(), std::logic_error);
    s->play();
    s->pause();
    for (const auto& [time, value] : std::vector<std::pair<double, double>>{{50, 25}, {150, 65}, {200, 80}, {250, 25}, {350, 65}, {50, 25}})
    {
        s->jumpTo(ms(time));
        EXPECT_EQ(r->getTranslateX(), value) << time;
    }
    EXPECT_EQ(a->getStatus(), Status::PAUSED);
    EXPECT_EQ(b->getStatus(), Status::STOPPED);
    s->stop();
    EXPECT_EQ(a->getStatus(), Status::STOPPED);
    r->setTranslateX(0);
    const auto note = [&](const char* name) { return [&, name] { log.push_back(name + std::to_string(static_cast<int>(r->getTranslateX()))); }; };
    a->setOnFinished(note("a"));
    b->setOnFinished(note("b"));
    s->setOnFinished(note("s"));
    s->play();
    for (int i = 0; i < 60; ++i)
        pass(7);
    EXPECT_EQ(log, (std::vector<std::string>{"a50", "b80", "a50", "b80", "s80"}));
    // There and back again.
    log.clear();
    r->setTranslateX(0);
    s->setAutoReverse(true);
    s->play();
    for (int i = 0; i < 60; ++i)
        pass(7);
    EXPECT_EQ(log, (std::vector<std::string>{"a50", "b80", "b50", "a0", "s0"}));

    b->setRate(2);
    EXPECT_EQ(s->getCycleDuration(), ms(150));
    b->setDelay(ms(30));
    EXPECT_EQ(s->getCycleDuration(), ms(180));
    EXPECT_THROW(s->getChildren().add(s), std::invalid_argument);
    s->getChildren().remove(a);
    EXPECT_NO_THROW(a->stop());

    auto turn = std::make_shared<RotateTransition>(ms(100), r);
    turn->setToAngle(90);
    auto p = std::make_shared<ParallelTransition>(turn, std::make_shared<PauseTransition>(ms(300)));
    EXPECT_EQ(p->getCycleDuration(), ms(300));
    p->play();
    pass(16);
    pass(150);
    EXPECT_EQ(r->getRotate(), 90);
    EXPECT_EQ(turn->getStatus(), Status::STOPPED);
    EXPECT_EQ(p->getStatus(), Status::RUNNING);
    pass(150);
    EXPECT_EQ(p->getStatus(), Status::STOPPED);
}

TEST_F(Animations, Timer)
{
    struct Counter final : AnimationTimer
    {
        void handle(long long now) override
        {
            last = now;
            if (++count == 3)
                stop();
        }
        long long last = 0;
        int count = 0;
    };
    const auto timer = std::make_shared<Counter>();
    timer->start();
    for (int i = 0; i < 5; ++i)
        pass(10);
    EXPECT_EQ(timer->count, 3);
    EXPECT_GT(timer->last, 0);
    EXPECT_EQ(timer.use_count(), 1);
}

// The order of what animations report, from the log of tools/javafx-probes/AnimLab.java in JavaFX 21.
namespace
{
    std::string shown(double value)
    {
        std::string text = std::format("{}", std::round(value * 100) / 100.0);
        return text;
    }
    const char* named(Status status) { return status == Status::RUNNING ? "RUNNING" : status == Status::PAUSED ? "PAUSED" : "STOPPED"; }
}

TEST_F(Animations, OrderOfReportsLikeJavaFX)
{
    std::string said;
    const auto say = [&](const std::string& text) { said += text + "; "; };
    const auto take = [&] {
        std::string text = std::exchange(said, {});
        while (!text.empty() && text.back() == ' ')
            text.pop_back();
        return text;
    };
    const auto run = [&](int millis) {
        for (int passed = 0; passed < millis; passed += 10)
            pass(10);
    };
    Property<double> p{nullptr, "p", 0.0};
    {
        auto t = std::make_shared<Timeline>(KeyFrame(Duration::ZERO, [&] { say("frame0 p=" + shown(p.get())); }, KeyValue(p, 0.0)),
                                            KeyFrame(ms(60), [&] { say("frame60 p=" + shown(p.get())); }, KeyValue(p, 10.0)),
                                            KeyFrame(ms(120), [&] { say("frame120 p=" + shown(p.get())); }, KeyValue(p, 4.0)));
        t->statusProperty().addListener([&](const auto&, const Status&, const Status& next) { say(std::string("status ") + named(next)); });
        t->setOnFinished([&, raw = t.get()] { say("finished p=" + shown(p.get()) + " time=" + shown(raw->getCurrentTime().toMillis())); });
        say(std::string("before play status ") + named(t->getStatus()) + " total " + shown(t->getTotalDuration().toMillis()) + " cycle " + shown(t->getCycleDuration().toMillis()));
        t->play();
        say(std::string("after play status ") + named(t->getStatus()));
        run(200);
        EXPECT_EQ(take(), "before play status STOPPED total 120 cycle 120; status RUNNING; after play status RUNNING; frame0 p=0; frame60 p=10; frame120 p=4; status STOPPED; finished p=4 time=120;");
    }
    {
        p.set(0);
        auto t = std::make_shared<Timeline>(KeyFrame(ms(50), [&] { say("frame50 p=" + shown(p.get())); }, KeyValue(p, 10.0)));
        t->setCycleCount(3);
        t->setAutoReverse(true);
        t->setOnFinished([&, raw = t.get()] { say("finished p=" + shown(p.get()) + " time=" + shown(raw->getCurrentTime().toMillis()) + " total " + shown(raw->getTotalDuration().toMillis())); });
        t->play();
        run(250);
        EXPECT_EQ(take(), "frame50 p=10; frame50 p=10; finished p=10 time=50 total 150;");
    }
    {
        p.set(0);
        auto t = std::make_shared<Timeline>(KeyFrame(ms(100), KeyValue(p, 10.0)));
        t->statusProperty().addListener([&](const auto&, const Status&, const Status& next) { say(std::string("status ") + named(next)); });
        t->play();
        t->jumpTo(ms(50));
        say("jumpTo 50 p=" + shown(p.get()) + " time=" + shown(t->getCurrentTime().toMillis()));
        t->pause();
        say("paused p=" + shown(p.get()));
        t->jumpTo("end");
        say("jumpTo end p=" + shown(p.get()) + " time=" + shown(t->getCurrentTime().toMillis()) + " status " + named(t->getStatus()));
        t->stop();
        say("stopped p=" + shown(p.get()) + " time=" + shown(t->getCurrentTime().toMillis()));
        t->playFromStart();
        t->stop();
        say("playFromStart then stop p=" + shown(p.get()));
        t->setRate(-1);
        t->play();
        say("rate -1 play: time=" + shown(t->getCurrentTime().toMillis()) + " status " + named(t->getStatus()));
        t->setOnFinished([&, raw = t.get()] { say("finished backwards p=" + shown(p.get()) + " time=" + shown(raw->getCurrentTime().toMillis())); });
        t->jumpTo(ms(40));
        run(100);
        EXPECT_EQ(take(), "status RUNNING; jumpTo 50 p=5 time=50; status PAUSED; paused p=5; jumpTo end p=10 time=100 status PAUSED; status STOPPED; stopped p=10 time=0; status RUNNING; status STOPPED; "
                          "playFromStart then stop p=10; status RUNNING; rate -1 play: time=100 status RUNNING; status STOPPED; finished backwards p=10 time=0;");
    }
    auto rect = std::make_shared<Rectangle>(10, 10);
    {
        auto a = std::make_shared<PauseTransition>(ms(40)), b = std::make_shared<PauseTransition>(ms(40));
        auto move = std::make_shared<TranslateTransition>(ms(60), rect);
        move->setToX(30);
        a->setOnFinished([&] { say("a finished"); });
        b->setOnFinished([&] { say("b finished x=" + shown(rect->getTranslateX())); });
        move->setOnFinished([&] { say("move finished x=" + shown(rect->getTranslateX())); });
        auto seq = std::make_shared<SequentialTransition>(a, move, b);
        seq->setOnFinished([&, raw = seq.get(), first = a.get()] { say("sequence finished total " + shown(raw->getTotalDuration().toMillis()) + " child status " + named(first->getStatus())); });
        seq->play();
        EXPECT_THROW(a->play(), std::logic_error);
        run(220);
        EXPECT_EQ(take(), "a finished; move finished x=30; b finished x=30; sequence finished total 140 child status STOPPED;");
    }
    {
        rect->setTranslateX(0);
        auto fade = std::make_shared<FadeTransition>(ms(40), rect);
        fade->setFromValue(1);
        fade->setToValue(0.2);
        auto scale = std::make_shared<ScaleTransition>(ms(80), rect);
        scale->setByX(1);
        auto rotate = std::make_shared<RotateTransition>(ms(60), rect);
        rotate->setByAngle(90);
        fade->setOnFinished([&] { say("fade finished opacity=" + shown(rect->getOpacity())); });
        scale->setOnFinished([&] { say("scale finished x=" + shown(rect->getScaleX())); });
        rotate->setOnFinished([&] { say("rotate finished angle=" + shown(rect->getRotate())); });
        auto par = std::make_shared<ParallelTransition>(fade, scale, rotate);
        par->setCycleCount(2);
        par->setAutoReverse(true);
        par->setOnFinished([&, raw = par.get()] {
            say("parallel finished opacity=" + shown(rect->getOpacity()) + " scale=" + shown(rect->getScaleX()) + " angle=" + shown(rect->getRotate()) + " total " + shown(raw->getTotalDuration().toMillis()));
        });
        par->play();
        run(260);
        EXPECT_EQ(take(), "fade finished opacity=0.2; scale finished x=2; rotate finished angle=90; fade finished opacity=1; scale finished x=1; rotate finished angle=0; "
                          "parallel finished opacity=1 scale=1 angle=0 total 160;");
    }
    {
        p.set(0);
        auto t = std::make_shared<Timeline>(KeyFrame(ms(30), "half", [&] { say("half"); }, KeyValue(p, 5.0)), KeyFrame(ms(60), KeyValue(p, 10.0, Interpolator::DISCRETE)));
        t->getCuePoints().put("mine", ms(45));
        t->setCycleCount(Animation::INDEFINITE);
        say(std::string("indefinite total ") + (t->getTotalDuration().isIndefinite() ? "INDEFINITE" : "finite") + " cycle " + shown(t->getCycleDuration().toMillis()));
        t->playFrom("half");
        say("playFrom half time=" + shown(t->getCurrentTime().toMillis()) + " p=" + shown(p.get()));
        t->pause();
        t->jumpTo("mine");
        say("jumpTo mine time=" + shown(t->getCurrentTime().toMillis()) + " p=" + shown(p.get()));
        t->jumpTo("end");
        say("jumpTo end time=" + shown(t->getCurrentTime().toMillis()) + " p=" + shown(p.get()));
        t->jumpTo("start");
        say("jumpTo start time=" + shown(t->getCurrentTime().toMillis()) + " p=" + shown(p.get()));
        t->stop();
        EXPECT_EQ(take(), "indefinite total INDEFINITE cycle 60; playFrom half time=30 p=5; jumpTo mine time=45 p=5; jumpTo end time=60 p=10; jumpTo start time=0 p=0;");
    }
}

// JavaFX 21, tools/javafx-probes/TransitionZLab-fx.txt: the Z axis of translate and scale transitions works as X and Y; a
// transition that names only X leaves Z as it is.
TEST_F(Animations, TransitionsOnTheZAxisLikeJavaFX)
{
    const auto at = [](cnaui::animation::Animation& animation, const cnaui::scene::Node& node) {
        std::string text;
        for (const double time : {0.0, 500.0, 1000.0})
        {
            animation.jumpTo(ms(time));
            text += std::format("|t {:.1f},{:.1f} s {:.2f}", node.getTranslateX(), node.getTranslateZ(), node.getScaleZ());
        }
        return text;
    };
    auto a = std::make_shared<cnaui::scene::shape::Rectangle>(10, 10), b = std::make_shared<cnaui::scene::shape::Rectangle>(10, 10),
         c = std::make_shared<cnaui::scene::shape::Rectangle>(10, 10), d = std::make_shared<cnaui::scene::shape::Rectangle>(10, 10);
    a->setTranslateZ(7);
    b->setTranslateZ(7);
    d->setScaleZ(3);
    auto onlyX = std::make_shared<cnaui::animation::TranslateTransition>(ms(1000), a);
    onlyX->setToX(100);
    auto toZ = std::make_shared<cnaui::animation::TranslateTransition>(ms(1000), b);
    toZ->setToZ(50);
    auto fromByZ = std::make_shared<cnaui::animation::TranslateTransition>(ms(1000), c);
    fromByZ->setFromZ(10);
    fromByZ->setByZ(-20);
    auto scaleZ = std::make_shared<cnaui::animation::ScaleTransition>(ms(1000), d);
    scaleZ->setByZ(1);
    for (cnaui::animation::Transition* t : std::initializer_list<cnaui::animation::Transition*>{onlyX.get(), toZ.get(), fromByZ.get(), scaleZ.get()})
    {
        t->setInterpolator(Interpolator::LINEAR);
        t->play();
        t->pause();
    }
    EXPECT_EQ(at(*onlyX, *a), "|t 0.0,7.0 s 1.00|t 50.0,7.0 s 1.00|t 100.0,7.0 s 1.00");
    EXPECT_EQ(at(*toZ, *b), "|t 0.0,7.0 s 1.00|t 0.0,28.5 s 1.00|t 0.0,50.0 s 1.00");
    EXPECT_EQ(at(*fromByZ, *c), "|t 0.0,10.0 s 1.00|t 0.0,0.0 s 1.00|t 0.0,-10.0 s 1.00");
    EXPECT_EQ(at(*scaleZ, *d), "|t 0.0,0.0 s 3.00|t 0.0,0.0 s 3.50|t 0.0,0.0 s 4.00");
    const cnaui::animation::TranslateTransition fresh;
    EXPECT_TRUE(std::isnan(fresh.getFromZ()));
    EXPECT_TRUE(std::isnan(fresh.getToZ()));
    EXPECT_EQ(fresh.getByZ(), 0);
}
