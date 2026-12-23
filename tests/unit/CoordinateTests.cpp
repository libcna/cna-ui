// SPDX-License-Identifier: MIT
// Bounds and conversions of coordinates of nodes with transforms, effects, clips and groups, next to JavaFX 21
// (~/deps/cnaui-javafx-probes/CoordLab.java). Its output stands below; numbers may differ by 0.002.
#include "UiFixture.hpp"

#include <cmath>
#include <format>
#include <map>
#include <regex>

#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/effect/Effects.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/shape/Circle.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/scene/transform/Transform.hpp"

using namespace cnaui::scene;
using cnaui::geometry::Bounds;
using cnaui::geometry::Point2D;
using cnaui::scene::paint::Color;
using cnaui::scene::shape::Circle;
using cnaui::scene::shape::Rectangle;

namespace
{
    const char* const JAVAFX = R"fx(
plain: layout 0.000,0.000 40.000x20.000 local 0.000,0.000 40.000x20.000 parent 0.000,0.000 40.000x20.000 | toParent 10.000,5.000 toScene 10.000,5.000 fromScene 100.000,80.000 fromParent 50.000,40.000 | boundsToScene 0.000,0.000 40.000x20.000 contains(10,5) true contains(-1,-1) false intersects true
placed: layout 5.000,6.000 40.000x20.000 local 5.000,6.000 40.000x20.000 parent 35.000,16.000 40.000x20.000 | toParent 40.000,15.000 toScene 40.000,15.000 fromScene 70.000,70.000 fromParent 20.000,30.000 | boundsToScene 35.000,16.000 40.000x20.000 contains(10,5) false contains(-1,-1) false intersects false
moved: layout 0.000,0.000 40.000x20.000 local 0.000,0.000 40.000x20.000 parent 27.000,-3.000 40.000x20.000 | toParent 37.000,2.000 toScene 37.000,2.000 fromScene 73.000,83.000 fromParent 23.000,43.000 | boundsToScene 27.000,-3.000 40.000x20.000 contains(10,5) true contains(-1,-1) false intersects true
scaled: layout 0.000,0.000 40.000x20.000 local 0.000,0.000 40.000x20.000 parent 80.000,55.000 80.000x10.000 | toParent 100.000,57.500 toScene 100.000,57.500 fromScene 10.000,50.000 fromParent -15.000,-30.000 | boundsToScene 80.000,55.000 80.000x10.000 contains(10,5) true contains(-1,-1) false intersects true
rotated: layout 0.000,0.000 40.000x20.000 local 0.000,0.000 40.000x20.000 parent 110.000,90.000 20.000x40.000 | toParent 125.000,100.000 toScene 125.000,100.000 fromScene -10.000,30.000 fromParent -50.000,80.000 | boundsToScene 110.000,90.000 20.000x40.000 contains(10,5) true contains(-1,-1) false intersects true
turned: layout 0.000,0.000 40.000x20.000 local 0.000,0.000 40.000x20.000 parent 59.019,46.340 61.962x47.321 | toParent 79.510,58.170 toScene 79.510,58.170 fromScene 29.107,13.660 fromParent -13.094,4.019 | boundsToScene 59.019,46.340 61.962x47.321 contains(10,5) true contains(-1,-1) false intersects true
listed: layout 0.000,0.000 40.000x20.000 local 0.000,0.000 40.000x20.000 parent -4.142,20.000 70.711x70.711 | toParent 20.607,37.678 toScene 20.607,37.678 fromScene 53.033,-21.213 fromParent 21.213,-14.142 | boundsToScene -4.142,20.000 70.711x70.711 contains(10,5) true contains(-1,-1) false intersects true
both: layout 0.000,0.000 40.000x20.000 local 0.000,0.000 40.000x20.000 parent 55.000,-10.000 40.000x40.000 | toParent 85.000,0.000 toScene 85.000,0.000 fromScene 90.000,-2.500 fromParent 50.000,22.500 | boundsToScene 55.000,-10.000 40.000x40.000 contains(10,5) true contains(-1,-1) false intersects true
sheared: layout 0.000,0.000 40.000x20.000 local 0.000,0.000 40.000x20.000 parent 0.000,150.000 50.000x20.000 | toParent 12.500,155.000 toScene 12.500,155.000 fromScene 135.000,-70.000 fromParent 105.000,-110.000 | boundsToScene 0.000,150.000 50.000x20.000 contains(10,5) true contains(-1,-1) false intersects true
stroked: layout -2.000,-2.000 44.000x24.000 local -2.000,-2.000 44.000x24.000 parent -4.042,-14.042 48.083x48.083 | toParent 16.464,-0.607 toScene 16.464,-0.607 fromScene 126.066,2.929 fromParent 62.426,10.000 | boundsToScene -4.042,-14.042 48.083x48.083 contains(10,5) true contains(-1,-1) true intersects true
circle: layout 40.000,50.000 20.000x20.000 local 40.000,50.000 20.000x20.000 parent 20.000,50.000 60.000x20.000 | toParent -70.000,5.000 toScene -70.000,5.000 fromScene 66.667,80.000 fromParent 50.000,40.000 | boundsToScene 20.000,50.000 60.000x20.000 contains(10,5) false contains(-1,-1) false intersects false
shadow: layout 0.000,0.000 40.000x20.000 local -6.000,-5.000 58.000x38.000 parent -6.000,-5.000 58.000x38.000 | toParent 10.000,5.000 toScene 10.000,5.000 fromScene 100.000,80.000 fromParent 50.000,40.000 | boundsToScene -6.000,-5.000 58.000x38.000 contains(10,5) true contains(-1,-1) false intersects true
blurred: layout 0.000,0.000 40.000x20.000 local -8.000,-8.000 56.000x36.000 parent -8.000,-8.000 56.000x36.000 | toParent 10.000,5.000 toScene 10.000,5.000 fromScene 100.000,80.000 fromParent 50.000,40.000 | boundsToScene -8.000,-8.000 56.000x36.000 contains(10,5) true contains(-1,-1) false intersects true
boxBlur: layout 0.000,0.000 40.000x20.000 local -5.000,-3.000 50.000x26.000 parent -5.000,-3.000 50.000x26.000 | toParent 10.000,5.000 toScene 10.000,5.000 fromScene 100.000,80.000 fromParent 50.000,40.000 | boundsToScene -5.000,-3.000 50.000x26.000 contains(10,5) true contains(-1,-1) false intersects true
inner: layout 0.000,0.000 40.000x20.000 local 0.000,0.000 40.000x20.000 parent 0.000,0.000 40.000x20.000 | toParent 10.000,5.000 toScene 10.000,5.000 fromScene 100.000,80.000 fromParent 50.000,40.000 | boundsToScene 0.000,0.000 40.000x20.000 contains(10,5) true contains(-1,-1) false intersects true
glow: layout 0.000,0.000 40.000x20.000 local 0.000,0.000 40.000x20.000 parent 0.000,0.000 40.000x20.000 | toParent 10.000,5.000 toScene 10.000,5.000 fromScene 100.000,80.000 fromParent 50.000,40.000 | boundsToScene 0.000,0.000 40.000x20.000 contains(10,5) true contains(-1,-1) false intersects true
bloom: layout 0.000,0.000 40.000x20.000 local 0.000,0.000 40.000x20.000 parent 0.000,0.000 40.000x20.000 | toParent 10.000,5.000 toScene 10.000,5.000 fromScene 100.000,80.000 fromParent 50.000,40.000 | boundsToScene 0.000,0.000 40.000x20.000 contains(10,5) true contains(-1,-1) false intersects true
reflected: layout 0.000,0.000 40.000x20.000 local 0.000,0.000 40.000x32.000 parent 0.000,0.000 40.000x32.000 | toParent 10.000,5.000 toScene 10.000,5.000 fromScene 100.000,80.000 fromParent 50.000,40.000 | boundsToScene 0.000,0.000 40.000x32.000 contains(10,5) true contains(-1,-1) false intersects true
chained: layout 0.000,0.000 40.000x20.000 local -9.000,-9.000 58.000x38.000 parent -9.000,-9.000 58.000x38.000 | toParent 10.000,5.000 toScene 10.000,5.000 fromScene 100.000,80.000 fromParent 50.000,40.000 | boundsToScene -9.000,-9.000 58.000x38.000 contains(10,5) true contains(-1,-1) false intersects true
spread: layout 0.000,0.000 40.000x20.000 local -13.000,-5.000 54.000x34.000 parent -13.000,-5.000 54.000x34.000 | toParent 10.000,5.000 toScene 10.000,5.000 fromScene 100.000,80.000 fromParent 50.000,40.000 | boundsToScene -13.000,-5.000 54.000x34.000 contains(10,5) true contains(-1,-1) false intersects true
clipped: layout 0.000,0.000 40.000x20.000 local 10.000,5.000 30.000x10.000 parent 10.000,5.000 30.000x10.000 | toParent 10.000,5.000 toScene 10.000,5.000 fromScene 100.000,80.000 fromParent 50.000,40.000 | boundsToScene 10.000,5.000 30.000x10.000 contains(10,5) true contains(-1,-1) false intersects false
clippedShadow: layout 0.000,0.000 40.000x20.000 local 12.000,2.000 16.000x16.000 parent 12.000,2.000 16.000x16.000 | toParent 10.000,5.000 toScene 10.000,5.000 fromScene 100.000,80.000 fromParent 50.000,40.000 | boundsToScene 12.000,2.000 16.000x16.000 contains(10,5) false contains(-1,-1) false intersects false
hidden: layout 0.000,0.000 40.000x20.000 local 0.000,0.000 40.000x20.000 parent 0.000,0.000 40.000x20.000 | toParent 10.000,5.000 toScene 10.000,5.000 fromScene 100.000,80.000 fromParent 50.000,40.000 | boundsToScene 0.000,0.000 40.000x20.000 contains(10,5) true contains(-1,-1) false intersects true
unmanaged: layout 3.000,4.000 40.000x20.000 local 3.000,4.000 40.000x20.000 parent 3.000,4.000 40.000x20.000 | toParent 10.000,5.000 toScene 10.000,5.000 fromScene 100.000,80.000 fromParent 50.000,40.000 | boundsToScene 3.000,4.000 40.000x20.000 contains(10,5) true contains(-1,-1) false intersects false
group: layout 10.000,10.000 45.000x45.000 local 10.000,10.000 45.000x45.000 parent 218.358,0.680 28.284x61.569 | toParent 236.036,-2.855 toScene 236.036,-2.855 fromScene -27.604,159.779 fromParent -91.244,166.850 | boundsToScene 200.680,0.680 63.640x63.640 contains(10,5) false contains(-1,-1) false intersects false
emptyGroup: layout empty local empty parent empty | toParent 10.000,5.000 toScene 10.000,5.000 fromScene 100.000,80.000 fromParent 50.000,40.000 | boundsToScene -1.000,-1.000 1.000x1.000 contains(10,5) false contains(-1,-1) false intersects false
nested: layout -10.000,-5.000 20.000x10.000 local -10.000,-5.000 20.000x10.000 parent 280.000,15.000 40.000x10.000 | toParent 320.000,25.000 toScene 320.000,25.000 fromScene -100.000,60.000 fromParent -125.000,20.000 | boundsToScene 280.000,15.000 40.000x10.000 contains(10,5) false contains(-1,-1) true intersects true
withHidden: layout 0.000,0.000 10.000x10.000 local 0.000,0.000 10.000x10.000 parent 0.000,0.000 10.000x10.000 | toParent 10.000,5.000 toScene 10.000,5.000 fromScene 100.000,80.000 fromParent 50.000,40.000 | boundsToScene 0.000,0.000 10.000x10.000 contains(10,5) false contains(-1,-1) false intersects true
withEffect: layout 0.000,0.000 10.000x10.000 local -3.000,-3.000 16.000x16.000 parent -3.000,-3.000 16.000x16.000 | toParent 10.000,5.000 toScene 10.000,5.000 fromScene 100.000,80.000 fromParent 50.000,40.000 | boundsToScene -3.000,-3.000 16.000x16.000 contains(10,5) false contains(-1,-1) false intersects true
movedChild: layout 27.929,12.929 14.142x14.142 local 27.929,12.929 14.142x14.142 parent 27.929,12.929 14.142x14.142 | toParent 10.000,5.000 toScene 10.000,5.000 fromScene 100.000,80.000 fromParent 50.000,40.000 | boundsToScene 27.929,12.929 14.142x14.142 contains(10,5) false contains(-1,-1) false intersects false
region: layout 0.000,0.000 60.000x30.000 local 0.000,0.000 60.000x30.000 parent 25.000,200.000 30.000x30.000 | toParent 50.000,225.000 toScene 50.000,225.000 fromScene -90.000,150.000 fromParent 10.000,190.000 | boundsToScene 25.000,200.000 30.000x30.000 contains(10,5) true contains(-1,-1) false intersects true
stack: layout 0.000,0.000 80.000x40.000 local 0.000,0.000 80.000x40.000 parent 105.000,200.000 80.000x40.000 | toParent 115.000,205.000 toScene 115.000,205.000 fromScene -5.000,-120.000 fromParent -55.000,-160.000 | boundsToScene 105.000,200.000 80.000x40.000 contains(10,5) true contains(-1,-1) false intersects true
pane: layout 0.000,0.000 40.000x30.000 local 0.000,0.000 80.000x60.000 parent 200.000,200.000 80.000x60.000 | toParent 210.000,205.000 toScene 210.000,205.000 fromScene -100.000,-120.000 fromParent -150.000,-160.000 | boundsToScene 200.000,200.000 80.000x60.000 contains(10,5) true contains(-1,-1) false intersects true
child of group: layout 10.000,10.000 20.000x20.000 local 10.000,10.000 20.000x20.000 parent 10.000,10.000 20.000x20.000 | toParent 10.000,5.000 toScene 236.036,-2.855 fromScene -27.604,159.779 fromParent 50.000,40.000 | boundsToScene 218.358,0.680 28.284x28.284 contains(10,5) false contains(-1,-1) false intersects false
child of nested: layout -10.000,-5.000 20.000x10.000 local -10.000,-5.000 20.000x10.000 parent -10.000,-5.000 20.000x10.000 | toParent 10.000,5.000 toScene 320.000,25.000 fromScene -100.000,60.000 fromParent 50.000,40.000 | boundsToScene 280.000,15.000 40.000x10.000 contains(10,5) false contains(-1,-1) true intersects true
child of stack: layout 0.000,0.000 20.000x10.000 local 0.000,0.000 20.000x10.000 parent 30.000,15.000 20.000x10.000 | toParent 40.000,20.000 toScene 145.000,220.000 fromScene -35.000,-135.000 fromParent 20.000,25.000 | boundsToScene 135.000,215.000 20.000x10.000 contains(10,5) true contains(-1,-1) false intersects true
child of pane: layout 70.000,50.000 10.000x10.000 local 70.000,50.000 10.000x10.000 parent 70.000,50.000 10.000x10.000 | toParent 10.000,5.000 toScene 210.000,205.000 fromScene -100.000,-120.000 fromParent 50.000,40.000 | boundsToScene 270.000,250.000 10.000x10.000 contains(10,5) false contains(-1,-1) false intersects false
root: layout 0.000,0.000 500.000x400.000 local -13.000,-14.042 513.000x414.042 parent -13.000,-14.042 513.000x414.042 | toParent 10.000,5.000 toScene 10.000,5.000 fromScene 100.000,80.000 fromParent 50.000,40.000 | boundsToScene -13.000,-14.042 513.000x414.042 contains(10,5) true contains(-1,-1) true intersects true
group sizes: 45.000x45.000 min 45.000 max 45.000 resizable false empty 0.000
localToParent(bounds): 59.019,46.340 61.962x47.321 parentToLocal(bounds): -5.774,-25.981 51.547x71.962 sceneToLocal(bounds): 10.000,10.000 20.000x20.000
transforms: -4.142,20.000 70.711x70.711 scene 232.500,-13.462 det 1.500
)fx";

    std::string javafx(const std::string& name)
    {
        const std::string all = JAVAFX, start = "\n" + name + ": ";
        const auto at = all.find(start);
        if (at == std::string::npos)
            return "(JavaFX has no line " + name + ")";
        return all.substr(at + start.size(), all.find('\n', at + 1) - at - start.size());
    }
    std::string n(double v)
    {
        const std::string s = std::format("{:.3f}", v);
        return s == "-0.000" ? "0.000" : s;
    }
    std::string b(const Bounds& x) { return x.isEmpty() ? "empty" : n(x.getMinX()) + "," + n(x.getMinY()) + " " + n(x.getWidth()) + "x" + n(x.getHeight()); }
    std::string p(const Point2D& x) { return n(x.getX()) + "," + n(x.getY()); }
    std::string truth(bool value) { return value ? "true" : "false"; }
    std::string line(const Node& node)
    {
        return "layout " + b(node.getLayoutBounds()) + " local " + b(node.getBoundsInLocal()) + " parent " + b(node.getBoundsInParent()) + " | toParent " + p(node.localToParent(10, 5)) + " toScene " +
               p(node.localToScene(10, 5)) + " fromScene " + p(node.sceneToLocal(100, 80)) + " fromParent " + p(node.parentToLocal(50, 40)) + " | boundsToScene " +
               b(node.localToScene(node.getBoundsInLocal())) + " contains(10,5) " + truth(node.contains(10, 5)) + " contains(-1,-1) " + truth(node.contains(-1, -1)) + " intersects " +
               truth(node.intersects(-5, -5, 6, 6));
    }
    /// The same text, but for numbers that differ by no more than 0.002.
    ::testing::AssertionResult same(const std::string& ours, const std::string& theirs)
    {
        static const std::regex number(R"(-?\d+\.\d{3})");
        const std::string a = std::regex_replace(ours, number, "#"), c = std::regex_replace(theirs, number, "#");
        if (a != c)
            return ::testing::AssertionFailure() << "\n  here:   " << ours << "\n  JavaFX: " << theirs;
        std::sregex_iterator x(ours.begin(), ours.end(), number), y(theirs.begin(), theirs.end(), number), end;
        for (; x != end && y != end; ++x, ++y)
            if (std::abs(std::stod(x->str()) - std::stod(y->str())) > 0.0021)
                return ::testing::AssertionFailure() << x->str() << " is not " << y->str() << "\n  here:   " << ours << "\n  JavaFX: " << theirs;
        return ::testing::AssertionSuccess();
    }
}

class CoordinatesLikeJavaFX : public cnaui::test::UiTest
{
};

TEST_F(CoordinatesLikeJavaFX, BoundsAndConversions)
{
    using namespace cnaui::scene::effect;
    using namespace cnaui::scene::transform;
    std::vector<std::pair<std::string, NodePtr>> all;
    const auto put = [&](const char* name, const NodePtr& node) {
        all.emplace_back(name, node);
        return node;
    };
    const auto rect = [](double w = 40, double h = 20) { return std::make_shared<Rectangle>(w, h); };
    auto plain = std::make_shared<Rectangle>(40, 20, Color::RED);
    put("plain", plain);
    auto placed = std::make_shared<Rectangle>(5, 6, 40, 20);
    placed->setLayoutX(30);
    placed->setLayoutY(10);
    put("placed", placed);
    auto moved = rect();
    moved->setTranslateX(7);
    moved->setTranslateY(-3);
    moved->setLayoutX(20);
    put("moved", moved);
    auto scaled = rect();
    scaled->setScaleX(2);
    scaled->setScaleY(0.5);
    scaled->setLayoutX(100);
    scaled->setLayoutY(50);
    put("scaled", scaled);
    auto rotated = rect();
    rotated->setRotate(90);
    rotated->setLayoutX(100);
    rotated->setLayoutY(100);
    put("rotated", rotated);
    auto turned = rect();
    turned->setRotate(30);
    turned->setScaleX(1.5);
    turned->setTranslateX(10);
    turned->setLayoutX(60);
    turned->setLayoutY(60);
    put("turned", turned);
    auto listed = rect();
    listed->getTransforms().addAll(std::make_shared<Translate>(10, 20), std::make_shared<Rotate>(45), std::make_shared<Scale>(2, 1));
    put("listed", listed);
    auto both = rect();
    both->getTransforms().add(std::make_shared<Rotate>(90, 20, 10));
    both->setScaleX(2);
    both->setTranslateX(5);
    both->setLayoutX(50);
    put("both", both);
    auto sheared = rect();
    sheared->getTransforms().add(std::make_shared<Shear>(0.5, 0));
    sheared->setLayoutY(150);
    put("sheared", sheared);
    auto stroked = rect();
    stroked->setStroke(Color::BLACK);
    stroked->setStrokeWidth(4);
    stroked->setRotate(45);
    put("stroked", stroked);
    auto circle = std::make_shared<Circle>(50, 60, 10);
    circle->setScaleX(3);
    put("circle", circle);
    const auto with = [&](const char* name, const std::shared_ptr<Effect>& effect) {
        auto node = rect();
        node->setEffect(effect);
        put(name, node);
        return node;
    };
    with("shadow", std::make_shared<DropShadow>(10, 3, 4, Color::BLACK));
    with("blurred", std::make_shared<GaussianBlur>(8));
    with("boxBlur", std::make_shared<BoxBlur>(6, 4, 2));
    with("inner", std::make_shared<InnerShadow>(10, Color::BLACK));
    with("glow", std::make_shared<Glow>(0.8));
    with("bloom", std::make_shared<Bloom>());
    with("reflected", std::make_shared<Reflection>(2, 0.5, 0.5, 0));
    auto outer = std::make_shared<DropShadow>(5, 0, 0, Color::BLACK);
    outer->setInput(std::make_shared<GaussianBlur>(4));
    with("chained", outer);
    with("spread", std::make_shared<DropShadow>(BlurType::ONE_PASS_BOX, Color::BLACK, 20, 0.5, -6, 2));
    auto clipped = rect();
    clipped->setClip(std::make_shared<Rectangle>(10, 5, 100, 10));
    put("clipped", clipped);
    auto clippedShadow = rect();
    clippedShadow->setEffect(std::make_shared<DropShadow>(10, Color::BLACK));
    clippedShadow->setClip(std::make_shared<Circle>(20, 10, 8));
    put("clippedShadow", clippedShadow);
    auto hidden = rect();
    hidden->setVisible(false);
    put("hidden", hidden);
    auto unmanaged = std::make_shared<Rectangle>(3, 4, 40, 20);
    unmanaged->setManaged(false);
    put("unmanaged", unmanaged);
    auto group = std::make_shared<Group>(std::make_shared<Rectangle>(10, 10, 20, 20), std::make_shared<Circle>(50, 50, 5));
    group->setLayoutX(200);
    group->setRotate(45);
    put("group", group);
    auto emptyGroup = std::make_shared<Group>();
    put("emptyGroup", emptyGroup);
    auto nested = std::make_shared<Group>(std::make_shared<Group>(std::make_shared<Rectangle>(-10, -5, 20, 10)));
    nested->setScaleX(2);
    nested->setLayoutX(300);
    nested->setLayoutY(20);
    put("nested", nested);
    auto invisible = std::make_shared<Rectangle>(100, 100, 50, 50);
    invisible->setVisible(false);
    put("withHidden", std::make_shared<Group>(std::make_shared<Rectangle>(0, 0, 10, 10), invisible));
    auto withEffect = std::make_shared<Group>(std::make_shared<Rectangle>(0, 0, 10, 10));
    withEffect->setEffect(std::make_shared<DropShadow>(4, Color::BLACK));
    put("withEffect", withEffect);
    auto translated = rect(10, 10);
    translated->setTranslateX(30);
    translated->setLayoutY(15);
    translated->setRotate(45);
    put("movedChild", std::make_shared<Group>(translated));
    auto region = std::make_shared<layout::Region>();
    region->setPrefSize(60, 30);
    region->setLayoutX(10);
    region->setLayoutY(200);
    region->setRotate(180);
    region->setScaleX(0.5);
    put("region", region);
    auto stack = std::make_shared<layout::StackPane>(rect(20, 10));
    stack->setLayoutX(100);
    stack->setLayoutY(200);
    stack->setPrefSize(80, 40);
    stack->setTranslateX(5);
    put("stack", stack);
    auto pane = std::make_shared<layout::Pane>(std::make_shared<Rectangle>(70, 50, 10, 10));
    pane->setLayoutX(200);
    pane->setLayoutY(200);
    pane->setPrefSize(40, 30);
    put("pane", pane);
    auto root = std::make_shared<layout::Pane>();
    for (const auto& [name, node] : all)
        root->getChildren().add(node);
    show(root, 500, 400);
    frame();
    for (const auto& [name, node] : all)
    {
        std::string expected = javafx(name);
        if (name == "emptyGroup") // an empty box stays empty here; JavaFX makes a box of its numbers
            expected = std::regex_replace(expected, std::regex(R"(boundsToScene -1\.000,-1\.000 1\.000x1\.000)"), "boundsToScene empty");
        EXPECT_TRUE(same(line(*node), expected)) << name;
    }
    EXPECT_TRUE(same(line(*group->getChildren().get(0)), javafx("child of group")));
    EXPECT_TRUE(same(line(*std::dynamic_pointer_cast<Group>(nested->getChildren().get(0))->getChildren().get(0)), javafx("child of nested")));
    EXPECT_TRUE(same(line(*stack->getChildren().get(0)), javafx("child of stack")));
    EXPECT_TRUE(same(line(*pane->getChildren().get(0)), javafx("child of pane")));
    // A region contains what is in its own box; JavaFX also says yes for a point outside of it that a child contains.
    EXPECT_TRUE(same(line(*root), std::regex_replace(javafx("root"), std::regex(R"(contains\(-1,-1\) true)"), "contains(-1,-1) false")));
    EXPECT_TRUE(same(n(group->prefWidth(-1)) + "x" + n(group->prefHeight(-1)) + " min " + n(group->minWidth(-1)) + " max " + n(group->maxWidth(-1)) + " resizable " + truth(group->isResizable()) + " empty " +
                         n(emptyGroup->prefWidth(-1)),
                     javafx("group sizes")));
    EXPECT_TRUE(same(b(turned->localToParent(turned->getBoundsInLocal())) + " parentToLocal(bounds): " + b(turned->parentToLocal(turned->getBoundsInParent())) + " sceneToLocal(bounds): " +
                         b(rotated->sceneToLocal(Bounds(100, 100, 20, 20))),
                     javafx("localToParent(bounds)")));
    EXPECT_TRUE(same(b(listed->getLocalToParentTransform().transform(listed->getBoundsInLocal())) + " scene " + p(group->getChildren().get(0)->getLocalToSceneTransform().transform(Point2D(0, 0))) + " det " +
                         n(turned->getLocalToParentTransform().determinant()),
                     javafx("transforms")));
}
