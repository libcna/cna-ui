// SPDX-License-Identifier: MIT
// Where the cameras of JavaFX 21 draw a square of 100 at (100, 100) at many depths in a 400x300 scene: every line of
// tools/javafx-probes/ProjectionLab-fx.txt against the projection of CNAUI.
#include "UiFixture.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <sstream>
#include <string>

#include "CNAUI/detail/render/Projection.hpp"
#include "CNAUI/scene/ParallelCamera.hpp"
#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/PerspectiveCamera.hpp"
#include "CNAUI/scene/image/WritableImage.hpp"
#include "CNAUI/scene/shape/Circle.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"

using namespace cnaui;
using cnaui::geometry::Point3D;

namespace
{
    /// The pixels whose centres the square covers, as JavaFX's lab prints them, or "gone".
    std::string redBox(const detail::Projection& projection, double z)
    {
        double x0 = 1e300, y0 = 1e300, x1 = -1e300, y1 = -1e300;
        for (const double x : {100.0, 200.0})
            for (const double y : {100.0, 200.0})
            {
                const auto p = projection.project(Point3D(x, y, z));
                if (!p)
                    return "gone";
                x0 = std::min(x0, p->getX());
                x1 = std::max(x1, p->getX());
                y0 = std::min(y0, p->getY());
                y1 = std::max(y1, p->getY());
            }
        const int px0 = std::max(0, static_cast<int>(std::ceil(x0 - 0.5))), py0 = std::max(0, static_cast<int>(std::ceil(y0 - 0.5)));
        const int px1 = std::min(399, static_cast<int>(std::ceil(x1 - 0.5)) - 1), py1 = std::min(299, static_cast<int>(std::ceil(y1 - 0.5)) - 1);
        if (px1 < px0 || py1 < py0)
            return "gone";
        return std::to_string(px0) + "," + std::to_string(py0) + " .. " + std::to_string(px1) + "," + std::to_string(py1);
    }

    std::shared_ptr<scene::Camera> camera(const std::string& name)
    {
        using scene::ParallelCamera;
        using scene::PerspectiveCamera;
        if (name == "default (no camera)")
            return nullptr;
        if (name == "parallel")
            return std::make_shared<ParallelCamera>();
        if (name == "parallel near 5 far 50")
        {
            auto c = std::make_shared<ParallelCamera>();
            c->setNearClip(5);
            c->setFarClip(50);
            return c;
        }
        auto c = std::make_shared<PerspectiveCamera>(name.starts_with("fixed eye"));
        if (name == "perspective fov 60")
            c->setFieldOfView(60);
        if (name == "perspective horizontal fov")
            c->setVerticalFieldOfView(false);
        if (name == "perspective moved -100,-50,-200")
        {
            c->setTranslateX(-100);
            c->setTranslateY(-50);
            c->setTranslateZ(-200);
        }
        if (name.starts_with("fixed eye"))
        {
            c->setTranslateX(150);
            c->setTranslateY(150);
            c->setTranslateZ(-600);
        }
        if (name == "fixed eye at -600 far 2000")
            c->setFarClip(2000);
        return c;
    }

    int number(const std::string& s, std::size_t& at)
    {
        std::size_t used = 0;
        const int v = std::stoi(s.substr(at), &used);
        at += used;
        return v;
    }
}

namespace
{
    /// Compares @p actual for every line of the lab: "gone" exactly, boxes within a pixel, or two where the square is
    /// magnified more than twice.
    void compareWithTheLab(const std::function<void(const std::string& camera)>& setCamera, const std::function<std::string(double z)>& actualBox,
                           const std::function<double(double z)>& magnification, int leastExact)
    {
        std::ifstream in(CNAUI_TEST_PROJECTION);
        ASSERT_TRUE(in) << CNAUI_TEST_PROJECTION;
        std::string line, name;
        int compared = 0, exact = 0;
        while (std::getline(in, line))
        {
            if (!line.starts_with("  z "))
            {
                name = line.substr(0, line.size() - 1);
                setCamera(name);
                continue;
            }
            const double z = std::stod(line.substr(4));
            std::string expected = line.substr(line.find(": ") + 2);
            if (const auto size = expected.find(" ("); size != std::string::npos)
                expected.erase(size);
            const std::string actual = actualBox(z);
            ++compared;
            if (expected == "gone" || actual == "gone")
            {
                EXPECT_EQ(actual, expected) << name << " z " << z;
                continue;
            }
            // The edges of JavaFX's square lie up to a pixel off those of the geometry (its rasteriser, in floats), and
            // up to two where the square is magnified more than twice, close to the eye.
            std::size_t e = 0, a = 0;
            const int ex0 = number(expected, e), ey0 = number(expected, ++e), ax0 = number(actual, a), ay0 = number(actual, ++a);
            e += 4;
            a += 4;
            const int ex1 = number(expected, e), ey1 = number(expected, ++e), ax1 = number(actual, a), ay1 = number(actual, ++a);
            const int tolerance = magnification(z) > 2 ? 2 : 1;
            if (ax0 == ex0 && ay0 == ey0 && ax1 == ex1 && ay1 == ey1)
                ++exact;
            EXPECT_NEAR(ax0, ex0, tolerance) << name << " z " << z << ": " << actual << " vs " << expected;
            EXPECT_NEAR(ay0, ey0, tolerance) << name << " z " << z << ": " << actual << " vs " << expected;
            EXPECT_NEAR(ax1, ex1, tolerance) << name << " z " << z << ": " << actual << " vs " << expected;
            EXPECT_NEAR(ay1, ey1, tolerance) << name << " z " << z << ": " << actual << " vs " << expected;
        }
        EXPECT_EQ(compared, 9 * 14);
        EXPECT_GE(exact, leastExact) << "of 74 boxes";
    }
}

TEST(Projection, WhereTheCamerasOfJavaFXDrawASquare)
{
    detail::Projection projection;
    compareWithTheLab([&](const std::string& name) { projection = detail::projectionFor(camera(name).get(), 400, 300); },
                      [&](double z) { return redBox(projection, z); },
                      [&](double z) {
                          const auto a = projection.project(Point3D(100, 100, z)), b = projection.project(Point3D(200, 100, z));
                          return a && b ? std::abs(b->getX() - a->getX()) / 100 : 1.0;
                      },
                      60); // 63 when this was written
}

class SceneThroughACamera : public cnaui::test::UiTest
{
};

TEST_F(SceneThroughACamera, DrawsWhereJavaFXDraws)
{
    // The lab of the test above, drawn: a red square in a white 400x300 scene with a depth buffer.
    auto square = std::make_shared<scene::shape::Rectangle>(100, 100, 100, 100);
    square->setFill(scene::paint::Color::RED);
    show(std::make_shared<scene::Group>(square), 400, 300);
    scene = std::make_shared<scene::Scene>(std::make_shared<scene::Group>(square), 400, 300, true);
    scene->setFill(scene::paint::Color::WHITE);
    std::shared_ptr<scene::Camera> current;
    compareWithTheLab([&](const std::string& name) { scene->setCamera(current = camera(name)); },
                      [&](double z) {
                          square->setTranslateZ(z);
                          const auto image = scene->snapshot();
                          int x0 = 400, y0 = 300, x1 = -1, y1 = -1;
                          for (int y = 0; y < 300; ++y)
                              for (int x = 0; x < 400; ++x)
                              {
                                  const auto argb = image->getPixelReader()->getArgb(x, y);
                                  if (((argb >> 16) & 255) > 200 && ((argb >> 8) & 255) < 60 && (argb & 255) < 60)
                                  {
                                      x0 = std::min(x0, x);
                                      y0 = std::min(y0, y);
                                      x1 = std::max(x1, x);
                                      y1 = std::max(y1, y);
                                  }
                              }
                          return x1 < 0 ? std::string("gone") : std::to_string(x0) + "," + std::to_string(y0) + " .. " + std::to_string(x1) + "," + std::to_string(y1);
                      },
                      [&](double z) {
                          const auto projection = detail::projectionFor(current.get(), 400, 300);
                          const auto a = projection.project(Point3D(100, 100, z)), b = projection.project(Point3D(200, 100, z));
                          return a && b ? std::abs(b->getX() - a->getX()) / 100 : 1.0;
                      },
                      50);
}

TEST_F(SceneThroughACamera, WhatIsNearerHidesWhatIsFartherWithADepthBufferLikeJavaFX)
{
    // tools/javafx-probes/DepthLab: a red square at z -50 before a blue one at z 0; a green circle at z -50 before an
    // orange square that the transparent corner of the circle's box does not hide.
    for (const bool depth : {false, true})
        for (const bool perspective : {false, true})
        {
            using scene::paint::Color;
            auto near = std::make_shared<scene::shape::Rectangle>(50, 50, 100, 100);
            near->setFill(Color::RED);
            near->setTranslateZ(-50);
            auto far = std::make_shared<scene::shape::Rectangle>(100, 100, 100, 100);
            far->setFill(Color::BLUE);
            auto ring = std::make_shared<scene::shape::Circle>(275, 75, 50, Color::GREEN);
            ring->setTranslateZ(-50);
            auto behind = std::make_shared<scene::shape::Rectangle>(225, 25, 100, 100);
            behind->setFill(Color::ORANGE);
            auto seen = std::make_shared<scene::Scene>(std::make_shared<scene::Group>(near, far, ring, behind), 400, 300, depth);
            seen->setFill(Color::WHITE);
            if (perspective)
                seen->setCamera(std::make_shared<scene::PerspectiveCamera>());
            const auto image = seen->snapshot();
            const auto at = [&](int x, int y) { return image->getPixelReader()->getArgb(x, y); };
            const std::string how = std::string("depth ") + (depth ? "true" : "false") + " perspective " + (perspective ? "true" : "false");
            EXPECT_EQ(at(125, 125), depth ? 0xffff0000U : 0xff0000ffU) << how;
            EXPECT_EQ(at(70, 70), 0xffff0000U) << how;
            EXPECT_EQ(at(180, 180), 0xff0000ffU) << how;
            EXPECT_EQ(at(232, 32), 0xffffa500U) << how;
            EXPECT_EQ(at(275, 75), depth ? 0xff008000U : 0xffffa500U) << how;
        }
}

TEST(Projection, ParallelDepthRangeFollowsTheLargerSideLikeJavaFX)
{
    // tools/javafx-probes/ParallelClipLab: -200 .. 200 in 400x300, -300 .. 300 in 400x600, with or without a camera.
    for (const auto& [height, half] : std::map<double, double>{{300, 200}, {600, 300}})
    {
        const auto none = detail::projectionFor(nullptr, 400, height);
        const scene::ParallelCamera parallel;
        const auto with = detail::projectionFor(&parallel, 400, height);
        for (const auto* p : {&none, &with})
        {
            EXPECT_TRUE(p->project(Point3D(150, 150, -half)));
            EXPECT_TRUE(p->project(Point3D(150, 150, half)));
            EXPECT_FALSE(p->project(Point3D(150, 150, -half - 1)));
            EXPECT_FALSE(p->project(Point3D(150, 150, half + 1)));
        }
    }
}
