// SPDX-License-Identifier: MIT
// Picking in 3D as JavaFX 21 picks (tools/javafx-probes/PickLab): along the ray through the pointer, the nearest node
// whatever the order and the depth buffer; the PickResult and the coordinates of the event.
#include "UiFixture.hpp"

#include <cmath>
#include <string>

#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/PerspectiveCamera.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/shape/Box.hpp"
#include "CNAUI/scene/shape/Cylinder.hpp"
#include "CNAUI/scene/shape/MeshView.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/scene/shape/Sphere.hpp"
#include "CNAUI/scene/shape/TriangleMesh.hpp"

using namespace cnaui::scene;
using cnaui::geometry::Point2D;
using cnaui::geometry::Point3D;
using cnaui::scene::input::MouseEvent;
using cnaui::scene::input::PickResult;
using cnaui::scene::paint::Color;

class Picking3D : public cnaui::test::UiTest
{
protected:
    void showDeep(const std::shared_ptr<Parent>& root, bool depth = true)
    {
        scene = std::make_shared<Scene>(root, 400, 400, depth);
        scene->setCamera(std::make_shared<PerspectiveCamera>());
        stage.setScene(scene);
        stage.show();
        host.resize(400, 400);
        host.setFocused(true);
        frame();
    }

    struct Pressed
    {
        PickResult pick{nullptr, Point2D(0, 0)};
        Point3D event;
        Point2D scene;
        std::string target;
    };

    /// As PickLab does: what a handler of the scene sees.
    Pressed pressAt(double x, double y)
    {
        Pressed seen;
        auto watch = scene->addEventHandler(MouseEvent::MOUSE_PRESSED, [&](MouseEvent& e) {
            seen.pick = e.getPickResult();
            seen.event = {e.getX(), e.getY(), e.getZ()};
            seen.scene = {e.getSceneX(), e.getSceneY()};
            const auto* node = dynamic_cast<Node*>(e.getTarget());
            seen.target = node != nullptr ? node->getId() : "scene";
        });
        press({x, y});
        release({x, y});
        watch.unsubscribe();
        return seen;
    }

    static void expectNear(Point3D actual, Point3D expected, double tolerance, const std::string& what)
    {
        EXPECT_NEAR(actual.getX(), expected.getX(), tolerance) << what;
        EXPECT_NEAR(actual.getY(), expected.getY(), tolerance) << what;
        EXPECT_NEAR(actual.getZ(), expected.getZ(), tolerance) << what;
    }
};

TEST_F(Picking3D, TheNearestAlongTheRayLikeJavaFX)
{
    // The squares of the book's DepthTestCheck: the green one at z 300 is nearer than the red one at z 400 where
    // they overlap, whichever was added first and with or without a depth buffer.
    for (const bool depth : {true, false})
        for (const bool redFirst : {false, true})
        {
            auto red = std::make_shared<shape::Rectangle>(100, 100);
            red->setId("red");
            red->setFill(Color::RED);
            red->setTranslateX(100);
            red->setTranslateY(100);
            red->setTranslateZ(400);
            auto green = std::make_shared<shape::Rectangle>(100, 100);
            green->setId("green");
            green->setFill(Color::GREEN);
            green->setTranslateX(150);
            green->setTranslateY(150);
            green->setTranslateZ(300);
            auto root = redFirst ? std::make_shared<Group>(red, green) : std::make_shared<Group>(green, red);
            showDeep(root, depth);
            const auto seen = pressAt(200, 200);
            const std::string how = std::string("depth ") + (depth ? "true" : "false") + (redFirst ? " red first" : " green first");
            EXPECT_EQ(seen.target, "green") << how;
            ASSERT_EQ(seen.pick.getIntersectedNode(), green.get()) << how;
            expectNear(seen.pick.getIntersectedPoint(), {50, 50, 0}, 1e-9, how);
            EXPECT_NEAR(seen.pick.getIntersectedDistance(), 1046.4101615137756, 1e-6) << how;
            EXPECT_EQ(seen.pick.getIntersectedFace(), PickResult::FACE_UNDEFINED);
            EXPECT_FALSE(seen.pick.getIntersectedTexCoord());
            EXPECT_FALSE(seen.pick.getIntersectedNormal());
            expectNear(seen.event, {200, 200, 300}, 1e-9, how); // the point in the coordinates of the scene
            EXPECT_EQ(seen.scene, Point2D(200, 200));
        }
}

TEST_F(Picking3D, ShapesLikeJavaFX)
{
    auto box = std::make_shared<shape::Box>(100, 100, 100);
    box->setId("box");
    box->setTranslateX(150);
    box->setTranslateY(150);
    box->setRotationAxis({1, 1, 0});
    box->setRotate(30);
    auto sphere = std::make_shared<shape::Sphere>(60);
    sphere->setId("sphere");
    sphere->setTranslateX(300);
    sphere->setTranslateY(150);
    sphere->setTranslateZ(100);
    auto mesh = std::make_shared<shape::TriangleMesh>();
    mesh->getPoints().addAll(0, 0, 0, 0, 100, 0, 100, 0, 50);
    mesh->getTexCoords().addAll(0, 0, 0, 1, 1, 0);
    mesh->getFaces().addAll(0, 0, 1, 1, 2, 2);
    auto view = std::make_shared<shape::MeshView>(mesh);
    view->setId("mesh");
    view->setTranslateX(40);
    view->setTranslateY(250);
    view->setCullFace(shape::CullFace::NONE);
    auto root = std::make_shared<Group>(box, sphere, view);
    showDeep(root);
    Point3D atBox;
    auto watch = box->addEventHandler(MouseEvent::MOUSE_PRESSED, [&](MouseEvent& e) { atBox = {e.getX(), e.getY(), e.getZ()}; });
    struct Expected
    {
        double x, y;
        Node* node;
        Point3D point;
        double distance;
        int face;
        Point2D texCoord;
        Point3D event;
    };
    // Printed by PickLab (JavaFX computes in floats: points within 1e-3, distances within 1e-2).
    const Expected cases[] = {
        {150, 150, box.get(), {24.27992798267445, -16.544901063711848, -50}, 691.7585226348903, -1, {0.7427992798267445, 0.3345509893628815}, {153.86751345948127, 153.86751345948133, -57.735026918962674}},
        {130, 170, box.get(), {1.4637899170101605, 4.207517646865426, -50}, 707.734374518757, -1, {0.5146378991701016, 0.5420751764686542}, {133.9699152947129, 171.70139226916268, -42.331215947466724}},
        {300, 150, sphere.get(), {5.399778815030501, -2.6998894075152506, -59.695502225344285}, 795.4912613329792, -1, {0.5143573464339372, 0.47750092160403956}, {305.3997788150305, 147.30011059248474, 40.304497774655715}},
        {320, 130, sphere.get(), {28.61366882601746, -25.024640148510187, -46.42225050288448}, 813.726508233492, -1, {0.5879132784329069, 0.2914613320957484}, {328.6136688260175, 124.97535985148981, 53.57774949711552}},
        {60, 270, view.get(), {18.2851756800722, 20.8574121599639, 9.142587840036185}, 771.9869308130409, 0, {0.18285175680072255, 0.20857412159963906}, {58.2851756800722, 270.8574121599639, 9.142587840036185}},
    };
    for (const auto& c : cases)
    {
        const std::string at = std::to_string(static_cast<int>(c.x)) + "," + std::to_string(static_cast<int>(c.y));
        const auto seen = pressAt(c.x, c.y);
        ASSERT_EQ(seen.pick.getIntersectedNode(), c.node) << at;
        expectNear(seen.pick.getIntersectedPoint(), c.point, 1e-3, at);
        EXPECT_NEAR(seen.pick.getIntersectedDistance(), c.distance, 1e-2) << at;
        EXPECT_EQ(seen.pick.getIntersectedFace(), c.face) << at;
        ASSERT_TRUE(seen.pick.getIntersectedTexCoord()) << at;
        EXPECT_NEAR(seen.pick.getIntersectedTexCoord()->getX(), c.texCoord.getX(), 1e-4) << at;
        EXPECT_NEAR(seen.pick.getIntersectedTexCoord()->getY(), c.texCoord.getY(), 1e-4) << at;
        expectNear(seen.event, c.event, 1e-3, at);
        EXPECT_EQ(seen.scene, Point2D(c.x, c.y)) << at;
        if (c.node == box.get())
            expectNear(atBox, c.point, 1e-3, at + " at the box itself");
    }
    // Nothing: the point where the ray meets the plane z = 0 of the scene, its distance from the eye.
    const auto nothing = pressAt(10, 10);
    EXPECT_EQ(nothing.target, "scene");
    expectNear(nothing.event, {10, 10, 0}, 1e-9, "nothing, the event");
    EXPECT_EQ(nothing.pick.getIntersectedNode(), nullptr);
    expectNear(nothing.pick.getIntersectedPoint(), {10, 10, 0}, 1e-9, "nothing");
    EXPECT_NEAR(nothing.pick.getIntersectedDistance(), 793.3020416027053, 1e-6);
}

TEST_F(Picking3D, ACylinderLikeJavaFX)
{
    // PickLab: a cylinder picked as a cylinder, its side turned 30 degrees towards the camera, then its -y end.
    auto cylinder = std::make_shared<shape::Cylinder>(60, 120);
    cylinder->setId("cylinder");
    cylinder->setTranslateX(200);
    cylinder->setTranslateY(200);
    cylinder->setRotationAxis({1, 0, 0});
    cylinder->setRotate(-30);
    auto root = std::make_shared<Group>(cylinder);
    showDeep(root);
    struct Expected
    {
        double x, y;
        Point3D point;
        double distance;
        Point2D texCoord;
    };
    const Expected side[] = {{200, 200, {0, 34.64101615137787, -60}, 677.1281292110197, {0.5, 0.7886751345948155}},
                             {250, 210, {46.727316340175186, 32.521051991385946, -37.637187828599394}, 699.180651218081, {0.6420827630714484, 0.7710087665948828}},
                             {157, 220, {-39.379466065207275, 47.28544231432795, -45.268727090776565}, 684.9418787388097, {0.3860551332271194, 0.8940453526193997}},
                             {200, 150, {0, -19.84217153592334, -60}, 705.948312599117, {0.5, 0.3346485705339721}},
                             {230, 140, {28.901021909139864, -36.386564765641424, -52.58070874957309}, 721.9653759838333, {0.579987291297655, 0.19677862695298814}}};
    const Expected end[] = {{200, 200, {0, -60, 0}, 686.4101615137755, {0.5, 0.5}},
                            {230, 180, {27.588457268119896, -60, 18.39230484541325}, 687.2105279179947, {0.7299038105676658, 0.3467307929548896}},
                            {170, 225, {-27.5884572681199, -60, -22.990381056766594}, 687.3489582627864, {0.27009618943233416, 0.6915865088063883}}};
    const auto check = [&](const Expected& c, const std::string& what) {
        const auto seen = pressAt(c.x, c.y);
        ASSERT_EQ(seen.pick.getIntersectedNode(), cylinder.get()) << what;
        expectNear(seen.pick.getIntersectedPoint(), c.point, 1e-3, what);
        EXPECT_NEAR(seen.pick.getIntersectedDistance(), c.distance, 1e-2) << what;
        ASSERT_TRUE(seen.pick.getIntersectedTexCoord()) << what;
        EXPECT_NEAR(seen.pick.getIntersectedTexCoord()->getX(), c.texCoord.getX(), 1e-4) << what;
        EXPECT_NEAR(seen.pick.getIntersectedTexCoord()->getY(), c.texCoord.getY(), 1e-4) << what;
    };
    for (const auto& c : side)
        check(c, "side at " + std::to_string(static_cast<int>(c.x)) + "," + std::to_string(static_cast<int>(c.y)));
    cylinder->setRotate(90);
    frame();
    for (const auto& c : end)
        check(c, "end at " + std::to_string(static_cast<int>(c.x)) + "," + std::to_string(static_cast<int>(c.y)));
}

// The audit of 2026-12-25 (OpenJFX 21 there): a box beyond the far clipping plane is neither seen nor picked, nor is a
// rectangle there.
TEST_F(Picking3D, NothingBeyondTheFarClippingPlaneIsPickedLikeJavaFX)
{
    auto box = std::make_shared<shape::Box>(100, 100, 100);
    box->setId("box");
    box->setTranslateX(200);
    box->setTranslateY(200);
    box->setTranslateZ(1000); // the eye is 746 in front of z 0
    auto square = std::make_shared<shape::Rectangle>(250, 150, 100, 100);
    square->setId("square");
    square->setTranslateZ(1000);
    showDeep(std::make_shared<Group>(box, square));
    auto camera = std::make_shared<PerspectiveCamera>();
    camera->setFarClip(1.5); // 1.5 times 746 from the eye: z 373
    scene->setCamera(camera);
    frame();
    EXPECT_EQ(pressAt(200, 200).target, "scene");
    EXPECT_EQ(pressAt(255, 200).target, "scene");
    camera->setFarClip(100);
    frame();
    EXPECT_EQ(pressAt(200, 200).target, "box");
    EXPECT_EQ(pressAt(255, 200).target, "square");
}

// The audit of 2026-12-25 (OpenJFX 21 there): a Pane with a background and a Box in space is picked where its box is not.
TEST_F(Picking3D, AParentWithShapesInSpaceIsPickedOnItsBackgroundLikeJavaFX)
{
    auto box = std::make_shared<shape::Box>(100, 100, 100);
    box->setId("box");
    box->setTranslateX(200);
    box->setTranslateY(200);
    auto pane = std::make_shared<layout::Pane>(box);
    pane->setId("pane");
    pane->setBackground(layout::Background::fill(Color::BLUE));
    showDeep(pane);
    EXPECT_EQ(pressAt(200, 200).target, "box");
    EXPECT_EQ(pressAt(50, 50).target, "pane");
}

// The audit of 2026-12-25: whether the pointer is over the user interface (what UiComponent::wantsMouse() asks) follows
// the picking in space: a square brought nearer to the eye covers more of the window, and covers it for both.
TEST_F(Picking3D, WhatIsPickedInSpaceIsOverTheSceneForTheGame)
{
    auto square = std::make_shared<shape::Rectangle>(150, 150, 100, 100);
    square->setTranslateZ(-300); // seen 1.67 times as large around the middle of the window
    showDeep(std::make_shared<Group>(square));
    EXPECT_EQ(scene->pickNode(Point2D(130, 200)), square.get());
    EXPECT_TRUE(scene->isOverNode(Point2D(130, 200)));
    EXPECT_FALSE(scene->isOverNode(Point2D(100, 200)));
    EXPECT_EQ(scene->pickNode(Point2D(100, 200)), nullptr);
}
