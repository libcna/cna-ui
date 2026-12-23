// SPDX-License-Identifier: MIT
// What animations tell of themselves without time passing, next to JavaFX 21
// (~/deps/cnaui-javafx-probes/AnimStateLab.java): durations, states, places and interpolators. Its output stands below.
#include "UiFixture.hpp"

#include <format>
#include <map>
#include <sstream>

#include "CNAUI/animation/FadeTransition.hpp"
#include "CNAUI/animation/Interpolator.hpp"
#include "CNAUI/animation/ParallelTransition.hpp"
#include "CNAUI/animation/PauseTransition.hpp"
#include "CNAUI/animation/RotateTransition.hpp"
#include "CNAUI/animation/ScaleTransition.hpp"
#include "CNAUI/animation/SequentialTransition.hpp"
#include "CNAUI/animation/Timeline.hpp"
#include "CNAUI/animation/TranslateTransition.hpp"
#include "CNAUI/beans/property/Properties.hpp"
#include "CNAUI/detail/JavaFormat.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"

using namespace cnaui::animation;
using cnaui::detail::javaText;
using cnaui::util::Duration;

namespace
{
    const char* const JAVAFX = R"fx(
# timeline
initial: status STOPPED time 0.0 ms rate 1.0 current rate 0.0 x 0.0 | cycle 2000.0 ms total 2000.0 ms count 1 delay 0.0 ms auto false frames 3 cues {begin=0.0 ms, half=1000.0 ms} target rate 60.0
jumpTo(500ms) stopped: status STOPPED time 500.0 ms rate 1.0 current rate 0.0 x 0.0
play: status RUNNING time 500.0 ms rate 1.0 current rate 1.0 x 25.0 | status STOPPED->RUNNING
play again: status RUNNING time 500.0 ms rate 1.0 current rate 1.0 x 25.0
pause: status PAUSED time 500.0 ms rate 1.0 current rate 0.0 x 25.0 | status RUNNING->PAUSED
jumpTo(1s) paused: status PAUSED time 1000.0 ms rate 1.0 current rate 0.0 x 50.0
jumpTo(half): status PAUSED time 1000.0 ms rate 1.0 current rate 0.0 x 50.0
jumpTo(end): status PAUSED time 2000.0 ms rate 1.0 current rate 0.0 x 100.0
jumpTo(start): status PAUSED time 0.0 ms rate 1.0 current rate 0.0 x 0.0
jumpTo(no such cue): status PAUSED time 0.0 ms rate 1.0 current rate 0.0 x 0.0
jumpTo(9s): status PAUSED time 2000.0 ms rate 1.0 current rate 0.0 x 100.0
jumpTo(-1s): status PAUSED time 0.0 ms rate 1.0 current rate 0.0 x 0.0
stop: status STOPPED time 0.0 ms rate 1.0 current rate 0.0 x 0.0 | status PAUSED->STOPPED
stop again: status STOPPED time 0.0 ms rate 1.0 current rate 0.0 x 0.0
playFrom(1.5s): status RUNNING time 1500.0 ms rate 1.0 current rate 1.0 x 75.0 | status STOPPED->RUNNING
setRate(-2) running: status RUNNING time 1500.0 ms rate -2.0 current rate -2.0 x 75.0
pause: status PAUSED time 1500.0 ms rate -2.0 current rate 0.0 x 75.0 | status RUNNING->PAUSED
setRate(3) paused: status PAUSED time 1500.0 ms rate 3.0 current rate 0.0 x 75.0
playFromStart: status RUNNING time 0.0 ms rate 3.0 current rate 3.0 x 75.0 | status PAUSED->STOPPED status STOPPED->RUNNING
setCycleCount(3) running: status RUNNING time 0.0 ms rate 3.0 current rate 3.0 x 75.0
stop: status STOPPED time 0.0 ms rate 3.0 current rate 0.0 x 75.0 | status RUNNING->STOPPED
setCycleCount(3): status STOPPED time 0.0 ms rate 3.0 current rate 0.0 x 75.0 | total 6000.0 ms
auto reverse, delay: status STOPPED time 0.0 ms rate 3.0 current rate 0.0 x 75.0 | cycle 2000.0 ms total 6000.0 ms
jumpTo(3s) of 6: status STOPPED time 1000.0 ms rate 3.0 current rate 0.0 x 75.0
jumpTo(end) of 6: status STOPPED time 2000.0 ms rate 3.0 current rate 0.0 x 75.0
indefinite: status STOPPED time 2000.0 ms rate 3.0 current rate 0.0 x 75.0 | total INDEFINITE -1
jumpTo(end) indefinite: status STOPPED time 2000.0 ms rate 3.0 current rate 0.0 x 75.0
setCycleCount(0): status STOPPED time 2000.0 ms rate 3.0 current rate 0.0 x 75.0
setCycleCount(-5): status STOPPED time 2000.0 ms rate 3.0 current rate 0.0 x 75.0
setRate(0): status RUNNING time 2000.0 ms rate 0.0 current rate -0.0 x 100.0 | status STOPPED->RUNNING
stop, add a key frame: status STOPPED time 2000.0 ms rate 1.0 current rate 0.0 x 100.0 | status RUNNING->STOPPED cycle 5000.0 ms cues {begin=0.0 ms, far=5000.0 ms, half=1000.0 ms}
key frame while running: status STOPPED time 0.0 ms rate 1.0 current rate 0.0 x 100.0 | status STOPPED->RUNNING cycle 2000.0 msstatus RUNNING->STOPPED  then 2000.0 ms
empty timeline: status STOPPED time 0.0 ms rate 1.0 current rate 0.0 x 100.0 | 0.0 ms 0.0 ms STOPPED
key frame details: status STOPPED time 0.0 ms rate 1.0 current rate 0.0 x 100.0 | 1000.0 ms half 1 null 50 true null IllegalArgumentException indefinite ok NullPointerException
# transitions
defaults:  | fade 400.0 ms 400.0 ms null NaN NaN 0.0 true | move NaN NaN 0.0 2000.0 ms | seq 2500.0 ms 2500.0 ms 2 null true | par 3000.0 ms 2 | pause 500.0 ms 400.0 ms | scale 400.0 ms rotate 400.0 ms fill 400.0 ms stroke 400.0 ms path 400.0 ms
child with cycles:  | 4600.0 ms 4600.0 ms
child indefinite:  | INDEFINITE INDEFINITE
play a child of a sequence: seq RUNNING move STOPPED | !IllegalStateException
stop a child of a sequence: seq RUNNING move STOPPED | !IllegalStateException
change a running sequence: seq STOPPED | 4600.0 ms 5600.0 ms
the same child twice:  | !IllegalArgumentException
a child of two parents:  | made
fade without a node:  | STOPPED
fade values:  | 0.8000 0.3000 RUNNING 0.3000
# interpolators
LINEAR: 0.0000 10.0000 20.0000 25.0000 40.0000 50.0000 60.0000 75.0000 80.0000 90.0000 99.0000 100.0000
EASE_IN: 0.0000 2.7778 11.1111 16.6667 33.3333 44.4444 55.5556 72.2222 77.7778 88.8889 98.8889 100.0000
EASE_OUT: 0.0000 11.1111 22.2222 27.7778 44.4444 55.5556 66.6667 83.3333 88.8889 97.2222 99.9722 100.0000
EASE_BOTH: 0.0000 3.1250 12.5000 18.7500 37.5000 50.0000 62.5000 81.2500 87.5000 96.8750 99.9687 100.0000
DISCRETE: 0.0000 0.0000 0.0000 0.0000 0.0000 0.0000 0.0000 0.0000 0.0000 0.0000 0.0000 100.0000
SPLINE(.25,.1,.25,1): 0.0000 9.4796 29.5244 40.8511 68.2541 80.2403 88.5229 96.0459 97.5625 99.4316 99.9946 100.0000
SPLINE(0,0,1,1): 0.0000 10.0000 20.0000 25.0000 40.0000 50.0000 60.0000 75.0000 80.0000 90.0000 99.0000 100.0000
SPLINE(.42,0,.58,1): 0.0000 1.9722 8.1660 12.9162 33.1884 50.0000 66.8116 87.0838 91.8340 98.0278 99.9810 100.0000
other values: 16 16 true false a b 10 0.78125 0.21875 20.0 0x800080ff 4 3
spline errors: IllegalArgumentException IllegalArgumentException  5.0
)fx";

    /// The line of a step; @p which counts the steps of that name, from 0.
    std::string javafx(const std::string& section, const std::string& name, int which = 0)
    {
        const std::string all = JAVAFX;
        const auto part = all.find("\n# " + section + "\n");
        auto at = all.find("\n" + name + ":", part == std::string::npos ? 0 : part);
        for (; which > 0 && at != std::string::npos; --which)
            at = all.find("\n" + name + ":", at + 1);
        if (part == std::string::npos || at == std::string::npos)
            return "(JavaFX has no line " + section + " / " + name + ")";
        const auto from = at + name.size() + 2;
        const auto end = all.find('\n', from);
        std::string line = all.substr(from, end - from);
        return !line.empty() && line.front() == ' ' ? line.substr(1) : line;
    }
    std::string n(double v) { return std::format("{:.4f}", v); }
    std::string status(Animation::Status s) { return s == Animation::Status::RUNNING ? "RUNNING" : s == Animation::Status::PAUSED ? "PAUSED" : "STOPPED"; }
}

class AnimationStatesLikeJavaFX : public cnaui::test::UiTest
{
protected:
    std::shared_ptr<std::string> shared = std::make_shared<std::string>();
    std::string& log = *shared;
    std::vector<cnaui::util::Subscription> kept;
    std::string section;
    std::map<std::string, std::string> known;
    std::map<std::string, int> seen;
    void TearDown() override
    {
        for (auto& subscription : kept)
            subscription.unsubscribe();
        kept.clear();
        UiTest::TearDown();
    }
    void step(const std::string& name, const std::function<void()>& action, const std::function<std::string()>& state)
    {
        log.clear();
        try
        {
            action();
        }
        catch (const std::exception&)
        {
            log += "!Exception ";
        }
        while (!log.empty() && log.back() == ' ')
            log.pop_back();
        const std::string ours = state() + (log.empty() ? "" : " | " + log);
        std::string expected = javafx(section, name, seen[section + "/" + name]++);
        for (const char* error : {"!IllegalStateException", "!IllegalArgumentException", "!NullPointerException"})
            if (const auto at = expected.find(error); at != std::string::npos)
                expected.replace(at, std::string(error).size(), "!Exception");
        if (const auto different = known.find(name); different != known.end())
            EXPECT_EQ(ours, different->second) << section << " / " << name << ", where JavaFX has: " << expected;
        else
            EXPECT_EQ(ours, expected) << section << " / " << name;
    }
};

TEST_F(AnimationStatesLikeJavaFX, ATimeline)
{
    cnaui::beans::property::DoubleProperty x(0.0);
    auto tl = std::make_shared<Timeline>(KeyFrame(Duration::ZERO, "begin", KeyValue(x, 0)), KeyFrame(Duration::seconds(1), "half", KeyValue(x, 50)), KeyFrame(Duration::seconds(2), KeyValue(x, 100)));
    kept.push_back(tl->statusProperty().subscribe([out = shared](const Animation::Status& a, const Animation::Status& b) { *out += "status " + status(a) + "->" + status(b) + " "; }));
    tl->setOnFinished([out = shared] { *out += "finished "; });
    const auto ts = [&] {
        return "status " + status(tl->getStatus()) + " time " + tl->getCurrentTime().toString() + " rate " + javaText(tl->getRate()) + " current rate " + javaText(tl->getCurrentRate()) + " x " +
               javaText(x.get());
    };
    const auto cues = [&] {
        std::map<std::string, Duration> sorted;
        for (const auto& [name, time] : tl->getCuePoints())
            sorted[name] = time;
        std::string text = "{";
        for (const auto& [name, time] : sorted)
            text += (text.size() > 1 ? ", " : "") + name + "=" + time.toString();
        return text + "}";
    };
    section = "timeline";
    // An animation runs as often as frames come here; JavaFX tells of 60 a second.
    known["initial"] = "status STOPPED time 0.0 ms rate 1.0 current rate 0.0 x 0.0 | cycle 2000.0 ms total 2000.0 ms count 1 delay 0.0 ms auto false frames 3 cues {begin=0.0 ms, half=1000.0 ms} target rate 0.0";
    step("initial", [&] {
        log += "cycle " + tl->getCycleDuration().toString() + " total " + tl->getTotalDuration().toString() + " count " + std::to_string(tl->getCycleCount()) + " delay " + tl->getDelay().toString() +
               " auto " + (tl->isAutoReverse() ? "true" : "false") + " frames " + std::to_string(tl->getKeyFrames().size()) + " cues " + cues() + " target rate " + javaText(tl->getTargetFramerate());
    }, ts);
    step("jumpTo(500ms) stopped", [&] { tl->jumpTo(Duration::millis(500)); }, ts);
    step("play", [&] { tl->play(); }, ts);
    step("play again", [&] { tl->play(); }, ts);
    step("pause", [&] { tl->pause(); }, ts);
    step("jumpTo(1s) paused", [&] { tl->jumpTo(Duration::seconds(1)); }, ts);
    step("jumpTo(half)", [&] { tl->jumpTo("half"); }, ts);
    step("jumpTo(end)", [&] { tl->jumpTo("end"); }, ts);
    step("jumpTo(start)", [&] { tl->jumpTo("start"); }, ts);
    step("jumpTo(no such cue)", [&] { tl->jumpTo("nothing"); }, ts);
    step("jumpTo(9s)", [&] { tl->jumpTo(Duration::seconds(9)); }, ts);
    step("jumpTo(-1s)", [&] { tl->jumpTo(Duration::seconds(-1)); }, ts);
    step("stop", [&] { tl->stop(); }, ts);
    step("stop again", [&] { tl->stop(); }, ts);
    step("playFrom(1.5s)", [&] { tl->playFrom(Duration::millis(1500)); }, ts);
    step("setRate(-2) running", [&] { tl->setRate(-2); }, ts);
    step("pause", [&] { tl->pause(); }, ts);
    step("setRate(3) paused", [&] { tl->setRate(3); }, ts);
    step("playFromStart", [&] { tl->playFromStart(); }, ts);
    step("setCycleCount(3) running", [&] { tl->setCycleCount(3); }, ts);
    step("stop", [&] { tl->stop(); }, ts);
    step("setCycleCount(3)", [&] {
        tl->setCycleCount(3);
        log += "total " + tl->getTotalDuration().toString();
    }, ts);
    step("auto reverse, delay", [&] {
        tl->setAutoReverse(true);
        tl->setDelay(Duration::millis(300));
        log += "cycle " + tl->getCycleDuration().toString() + " total " + tl->getTotalDuration().toString();
    }, ts);
    step("jumpTo(3s) of 6", [&] { tl->jumpTo(Duration::seconds(3)); }, ts);
    step("jumpTo(end) of 6", [&] { tl->jumpTo("end"); }, ts);
    step("indefinite", [&] {
        tl->setCycleCount(Animation::INDEFINITE);
        log += "total " + tl->getTotalDuration().toString() + " " + std::to_string(Animation::INDEFINITE);
    }, ts);
    step("jumpTo(end) indefinite", [&] { tl->jumpTo("end"); }, ts);
    tl->stop();
}

TEST_F(AnimationStatesLikeJavaFX, Transitions)
{
    auto node = std::make_shared<cnaui::scene::shape::Rectangle>(10, 10);
    show(std::make_shared<cnaui::scene::layout::Pane>(node), 100, 100);
    section = "transitions";
    auto fade = std::make_shared<FadeTransition>();
    auto move = std::make_shared<TranslateTransition>(Duration::seconds(2), node);
    auto pause = std::make_shared<PauseTransition>(Duration::millis(500));
    auto seq = std::make_shared<SequentialTransition>(move, pause);
    auto par = std::make_shared<ParallelTransition>(std::make_shared<ScaleTransition>(Duration::seconds(1), node), std::make_shared<RotateTransition>(Duration::seconds(3), node));
    const auto none = [] { return std::string(); };
    EXPECT_EQ(fade->getDuration(), Duration::millis(400)); // the defaults of JavaFX, as its line "defaults" has them
    EXPECT_EQ(fade->getCycleDuration(), Duration::millis(400));
    EXPECT_EQ(fade->getNode(), nullptr);
    EXPECT_TRUE(std::isnan(fade->getFromValue()));
    EXPECT_TRUE(std::isnan(fade->getToValue()));
    EXPECT_EQ(fade->getByValue(), 0.0);
    EXPECT_EQ(fade->getInterpolator(), Interpolator::EASE_BOTH);
    EXPECT_TRUE(std::isnan(move->getFromX()));
    EXPECT_TRUE(std::isnan(move->getToX()));
    EXPECT_EQ(move->getByX(), 0.0);
    EXPECT_EQ(seq->getCycleDuration(), Duration::millis(2500));
    EXPECT_EQ(seq->getTotalDuration(), Duration::millis(2500));
    EXPECT_EQ(seq->getInterpolator(), Interpolator::LINEAR);
    EXPECT_EQ(par->getCycleDuration(), Duration::millis(3000));
    EXPECT_EQ(PauseTransition().getDuration(), Duration::millis(400));
    EXPECT_EQ(ScaleTransition().getDuration(), Duration::millis(400));
    EXPECT_EQ(RotateTransition().getDuration(), Duration::millis(400));
    step("child with cycles", [&] {
        move->setCycleCount(2);
        move->setDelay(Duration::millis(100));
        log += seq->getCycleDuration().toString() + " " + seq->getTotalDuration().toString();
    }, none);
    step("child indefinite", [&] {
        pause->setCycleCount(Animation::INDEFINITE);
        log += seq->getCycleDuration().toString() + " " + seq->getTotalDuration().toString();
        pause->setCycleCount(1);
    }, none);
    step("play a child of a sequence", [&] {
        seq->play();
        move->play();
    }, [&] { return "seq " + status(seq->getStatus()) + " move " + status(move->getStatus()); });
    step("stop a child of a sequence", [&] { move->stop(); }, [&] { return "seq " + status(seq->getStatus()) + " move " + status(move->getStatus()); });
    seq->stop();
    step("fade without a node", [&] {
        fade->play();
        log += status(fade->getStatus());
        fade->stop();
    }, none);
    step("fade values", [&] {
        node->setOpacity(0.8);
        auto f = std::make_shared<FadeTransition>(Duration::seconds(1), node);
        f->setByValue(-0.5);
        f->jumpTo(Duration::millis(500));
        log += n(node->getOpacity()) + " ";
        f->playFromStart();
        f->jumpTo(Duration::seconds(1));
        log += n(node->getOpacity()) + " " + status(f->getStatus());
        f->stop();
        log += " " + n(node->getOpacity());
    }, none);
}

TEST(InterpolatorsLikeJavaFX, Curves)
{
    const std::pair<const char*, InterpolatorPtr> all[] = {{"LINEAR", Interpolator::LINEAR},
                                                           {"EASE_IN", Interpolator::EASE_IN},
                                                           {"EASE_OUT", Interpolator::EASE_OUT},
                                                           {"EASE_BOTH", Interpolator::EASE_BOTH},
                                                           {"DISCRETE", Interpolator::DISCRETE},
                                                           {"SPLINE(.25,.1,.25,1)", Interpolator::SPLINE(0.25, 0.1, 0.25, 1)},
                                                           {"SPLINE(0,0,1,1)", Interpolator::SPLINE(0, 0, 1, 1)},
                                                           {"SPLINE(.42,0,.58,1)", Interpolator::SPLINE(0.42, 0, 0.58, 1)}};
    for (const auto& [name, interpolator] : all)
    {
        std::istringstream theirs(javafx("interpolators", name));
        for (const double t : {0.0, 0.1, 0.2, 0.25, 0.4, 0.5, 0.6, 0.75, 0.8, 0.9, 0.99, 1.0})
        {
            double expected = -1;
            theirs >> expected;
            EXPECT_NEAR(interpolator->interpolate(0.0, 100.0, t), expected, 0.0002) << name << " at " << t;
        }
    }
    // Whole numbers are rounded, truths and texts change at the end, a fraction outside of 0 to 1 is taken as it is.
    EXPECT_EQ(Interpolator::LINEAR->interpolate(10, 20, 0.55), 16);
    EXPECT_EQ(Interpolator::LINEAR->interpolate(10LL, 20LL, 0.55), 16);
    EXPECT_EQ(Interpolator::LINEAR->interpolate(true, false, 0.5), true);
    EXPECT_EQ(Interpolator::LINEAR->interpolate(true, false, 1.0), false);
    EXPECT_EQ(Interpolator::LINEAR->interpolate(std::string("a"), std::string("b"), 0.99), "a");
    EXPECT_EQ(Interpolator::LINEAR->interpolate(std::string("a"), std::string("b"), 1.0), "b");
    EXPECT_EQ(Interpolator::DISCRETE->interpolate(10, 20, 0.999), 10);
    // A fraction outside of 0 to 1 is taken as the nearer end here; JavaFX computes on (0.78125, 0.21875 and 20).
    EXPECT_EQ(Interpolator::EASE_BOTH->interpolate(0.0, 1.0, -0.5), 0.0);
    EXPECT_EQ(Interpolator::EASE_BOTH->interpolate(0.0, 1.0, 1.5), 1.0);
    EXPECT_EQ(Interpolator::LINEAR->interpolate(0.0, 10.0, 2.0), 10.0);
    EXPECT_EQ(Interpolator::LINEAR->interpolate(cnaui::scene::paint::Color::RED, cnaui::scene::paint::Color::BLUE, 0.5).toString(), "0x800080ff");
    EXPECT_EQ(Interpolator::LINEAR->interpolate(3, 4, 0.5), 4);
    EXPECT_EQ(Interpolator::LINEAR->interpolate(3, 4, 0.49), 3);
    EXPECT_THROW((void)Interpolator::SPLINE(-0.1, 0, 1, 1), std::invalid_argument);
    EXPECT_THROW((void)Interpolator::SPLINE(0, 2, 1, 1), std::invalid_argument);
}
