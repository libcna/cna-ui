// SPDX-License-Identifier: MIT
#include "RenderFixture.hpp"

#include <cstdlib>
#include <memory>
#include <vector>

#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/image/WritableImage.hpp"
#include "Microsoft/Xna/Framework/Graphics/BasicEffect.hpp"
#include "Microsoft/Xna/Framework/Graphics/VertexPositionColor.hpp"
#include "CNAUI/scene/LightBase.hpp"
#include "CNAUI/scene/PerspectiveCamera.hpp"
#include "CNAUI/scene/paint/PhongMaterial.hpp"
#include "CNAUI/scene/shape/Box.hpp"
#include "CNAUI/scene/shape/MeshView.hpp"
#include "CNAUI/scene/shape/Sphere.hpp"
#include "CNAUI/scene/shape/TriangleMesh.hpp"
#include "CNAUI/scene/transform/Rotate.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/SubScene.hpp"
#include "CNAUI/scene/canvas/Canvas.hpp"
#include "CNAUI/scene/effect/Effects.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/shape/Circle.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/scene/text/Text.hpp"

using namespace cnaui::scene;
using cnaui::scene::paint::Color;

namespace
{
    class SceneRender : public cnaui::test::RenderTest
    {
    protected:
        auto show(const std::shared_ptr<Parent>& root, int w, int h, bool reach = false)
        {
            Scene scene(root, w, h);
            scene.pulse();
            return paint(w, h, [&](cnaui::detail::Painter& painter) { scene.paint(painter); }, 1.0, reach);
        }
    };
}

TEST_F(SceneRender, NodesAreTransformedClippedAndLayered)
{
    auto pane = std::make_shared<layout::Pane>();
    auto red = std::make_shared<shape::Rectangle>(10, 10, 40, 40);
    red->setFill(Color::RED);
    auto blue = std::make_shared<shape::Rectangle>(0, 0, 40, 40);
    blue->setFill(Color::BLUE);
    blue->setTranslateX(30);
    blue->setClip(std::make_shared<shape::Rectangle>(0, 0, 40, 20));
    pane->getChildren().addAll(red, blue);
    const auto picture = show(pane, 100, 60);
    EXPECT_GT(picture.red(20, 20), 250);
    EXPECT_GT(picture.blue(40, 15), 250);
    EXPECT_LT(picture.red(40, 15), 5);
    EXPECT_GT(picture.red(40, 25), 250); // the blue one is clipped there
    EXPECT_LT(picture.blue(40, 25), 5);
    EXPECT_GT(picture.green(90, 50), 250); // white background
}

TEST_F(SceneRender, CssBackgroundAndBorder)
{
    auto pane = std::make_shared<layout::Pane>();
    pane->setStyle("-fx-background-color: blue, lime; -fx-background-insets: 0, 10; -fx-border-color: red; -fx-border-width: 3");
    const auto picture = show(pane, 60, 60);
    EXPECT_GT(picture.red(1, 30), 250);
    EXPECT_GT(picture.blue(6, 30), 250);
    EXPECT_GT(picture.green(30, 30), 250);
}

TEST_F(SceneRender, CanvasPolygonOfTheFirstPoints)
{
    auto canvas = std::make_shared<canvas::Canvas>(50, 50);
    auto& g = canvas->getGraphicsContext2D();
    const std::vector<double> xs{0, 40, 40, 0, 99}, ys{0, 0, 40, 40, 99};
    g.setFill(Color::RED);
    g.fillPolygon(xs, ys, 3);
    const auto picture = show(std::make_shared<layout::Pane>(canvas), 50, 50);
    EXPECT_LT(picture.green(30, 10), 5);
    EXPECT_GT(picture.green(10, 30), 250);
    EXPECT_GT(picture.green(45, 45), 250);
}

TEST_F(SceneRender, CanvasThatShrinksForgetsTheRest) // JavaFX 21
{
    auto canvas = std::make_shared<canvas::Canvas>(60, 40);
    auto& g = canvas->getGraphicsContext2D();
    g.setFill(Color::RED);
    g.fillRect(0, 0, 60, 40);
    auto pane = std::make_shared<layout::Pane>(canvas);
    canvas->setWidth(30);
    auto picture = show(pane, 60, 40);
    EXPECT_LT(picture.green(10, 20), 5);
    EXPECT_GT(picture.green(45, 20), 250);
    canvas->setWidth(60);
    canvas->setHeight(20);
    canvas->setHeight(40);
    g.setFill(Color::BLUE);
    g.fillRect(40, 0, 10, 40);
    picture = show(pane, 60, 40);
    EXPECT_LT(picture.green(10, 10), 5);    // still red
    EXPECT_GT(picture.green(10, 30), 250);  // cut off with the height
    EXPECT_GT(picture.green(35, 10), 250);  // cut off with the width
    EXPECT_GT(picture.blue(45, 30), 250);   // drawn afterwards
    EXPECT_LT(picture.red(45, 30), 5);
}

TEST_F(SceneRender, CanvasClearsPartly)
{
    auto canvas = std::make_shared<canvas::Canvas>(50, 50);
    auto& g = canvas->getGraphicsContext2D();
    g.setFill(Color::RED);
    g.fillRect(0, 0, 50, 50);
    g.clearRect(10, 10, 10, 10);
    g.setFill(Color::BLUE);
    g.beginPath();
    g.moveTo(30, 30);
    g.lineTo(48, 30);
    g.lineTo(48, 48);
    g.closePath();
    g.fill();
    const auto picture = show(std::make_shared<layout::Pane>(canvas), 50, 50);
    EXPECT_LT(picture.green(5, 5), 5);
    EXPECT_GT(picture.green(15, 15), 250);
    EXPECT_LT(picture.green(25, 25), 5);
    EXPECT_GT(picture.blue(45, 35), 250);
    EXPECT_LT(picture.blue(33, 45), 5);
}

TEST_F(SceneRender, LayersArriveOnTheDevice)
{
    auto below = std::make_shared<shape::Rectangle>(10, 10, 30, 30), above = std::make_shared<shape::Rectangle>(20, 20, 30, 30);
    auto group = std::make_shared<Group>(below, above);
    group->setOpacity(0.5);
    auto lit = std::make_shared<shape::Rectangle>(70, 20, 20, 20);
    lit->setFill(Color::RED);
    lit->setEffect(std::make_shared<effect::DropShadow>(effect::BlurType::GAUSSIAN, Color::BLUE, 0, 0, 0, 25));
    const auto picture = show(std::make_shared<layout::Pane>(group, lit), 100, 70);
    EXPECT_NEAR(picture.red(12, 12), 128, 2);
    EXPECT_NEAR(picture.red(30, 30), 128, 2); // black twice is not darker
    EXPECT_GT(picture.red(5, 5), 250);
    EXPECT_GT(picture.red(80, 30), 250);
    EXPECT_LT(picture.blue(80, 30), 5);
    EXPECT_GT(picture.blue(80, 50), 250);
    EXPECT_LT(picture.red(80, 50), 5);
}

TEST_F(SceneRender, ScenesFromRightToLeftAreMirrored)
{
    auto row = std::make_shared<layout::HBox>();
    auto first = std::make_shared<shape::Rectangle>(20, 40), second = std::make_shared<shape::Rectangle>(20, 40);
    first->setFill(Color::RED);
    second->setFill(Color::BLUE);
    // Half of a picture, which is not mirrored itself.
    auto canvas = std::make_shared<canvas::Canvas>(20, 40);
    canvas->getGraphicsContext2D().setFill(Color::LIME);
    canvas->getGraphicsContext2D().fillRect(0, 0, 10, 40);
    row->getChildren().addAll(first, second, canvas);
    row->setNodeOrientation(cnaui::geometry::NodeOrientation::RIGHT_TO_LEFT);
    const auto picture = show(row, 100, 40);
    EXPECT_GT(picture.red(90, 20), 250);
    EXPECT_LT(picture.blue(90, 20), 5);
    EXPECT_GT(picture.blue(70, 20), 250);
    EXPECT_LT(picture.red(70, 20), 5);
    EXPECT_LT(picture.red(45, 20), 5); // lime at the left side of the canvas
    EXPECT_GT(picture.red(55, 20), 250);
    EXPECT_GT(picture.red(10, 20), 250);
}

TEST_F(SceneRender, BlendModesReachTheDevice)
{
    auto below = std::make_shared<shape::Rectangle>(0, 0, 60, 40);
    below->setFill(Color::rgb(200, 100, 50));
    auto times = std::make_shared<shape::Rectangle>(0, 0, 20, 40), apart = std::make_shared<shape::Rectangle>(20, 0, 20, 40);
    for (const auto& each : {times, apart})
        each->setFill(Color::rgb(128, 128, 255));
    times->setBlendMode(effect::BlendMode::MULTIPLY);
    apart->setBlendMode(effect::BlendMode::DIFFERENCE);
    const auto picture = show(std::make_shared<layout::Pane>(below, times, apart), 60, 40);
    EXPECT_NEAR(picture.red(10, 20), 100, 2);
    EXPECT_NEAR(picture.green(10, 20), 50, 2);
    EXPECT_NEAR(picture.blue(10, 20), 50, 2);
    EXPECT_NEAR(picture.red(30, 20), 72, 2);
    EXPECT_NEAR(picture.green(30, 20), 28, 2);
    EXPECT_NEAR(picture.blue(30, 20), 205, 2);
}

// A device of the profile Reach, the default of CNA's GraphicsDeviceManager, refuses separate blending of colour and
// alpha; adding (Canvas Fireworks of Ensemble8) and multiplying were refused there with an exception.
TEST_F(SceneRender, BlendModesWorkOnBothProfiles)
{
    for (const bool reach : {false, true})
    {
        auto below = std::make_shared<shape::Rectangle>(0, 0, 60, 40);
        below->setFill(Color::rgb(200, 100, 50));
        std::vector<std::shared_ptr<shape::Rectangle>> parts;
        for (const auto mode : {effect::BlendMode::ADD, effect::BlendMode::MULTIPLY, effect::BlendMode::SCREEN})
        {
            auto part = std::make_shared<shape::Rectangle>(20.0 * static_cast<double>(parts.size()), 0, 20, 40);
            part->setFill(Color::rgb(128, 128, 255));
            part->setBlendMode(mode);
            parts.push_back(part);
        }
        const auto picture = show(std::make_shared<layout::Pane>(below, parts[0], parts[1], parts[2]), 60, 40, reach);
        SCOPED_TRACE(reach ? "Reach" : "HiDef");
        // add: 200 + 128, 100 + 128, 50 + 255
        EXPECT_NEAR(picture.red(10, 20), 255, 2);
        EXPECT_NEAR(picture.green(10, 20), 228, 2);
        EXPECT_NEAR(picture.blue(10, 20), 255, 2);
        // multiply
        EXPECT_NEAR(picture.red(30, 20), 100, 2);
        EXPECT_NEAR(picture.green(30, 20), 50, 2);
        EXPECT_NEAR(picture.blue(30, 20), 50, 2);
        // screen: 255 - (255 - a)(255 - b) / 255
        EXPECT_NEAR(picture.red(50, 20), 228, 2);
        EXPECT_NEAR(picture.green(50, 20), 178, 2);
        EXPECT_NEAR(picture.blue(50, 20), 255, 2);
    }
}

TEST_F(SceneRender, ThroughACameraWithADepthBufferLikeJavaFX)
{
    // tools/javafx-probes/DepthLab and ProjectionLab, drawn by CNA: what is nearer hides what is farther, the
    // transparent corner of a circle's box hides nothing, and a square at z 100 is smaller, towards the middle.
    for (const bool perspective : {false, true})
    {
        auto near = std::make_shared<shape::Rectangle>(50, 50, 100, 100);
        near->setFill(Color::RED);
        near->setTranslateZ(-50);
        auto far = std::make_shared<shape::Rectangle>(100, 100, 100, 100);
        far->setFill(Color::BLUE);
        auto ring = std::make_shared<shape::Circle>(275, 75, 50, Color::GREEN);
        ring->setTranslateZ(-50);
        auto behind = std::make_shared<shape::Rectangle>(225, 25, 100, 100);
        behind->setFill(Color::ORANGE);
        auto small = std::make_shared<shape::Rectangle>(100, 170, 100, 100);
        small->setFill(Color::RED);
        small->setTranslateZ(100);
        Scene scene(std::make_shared<Group>(near, far, ring, behind, small), 400, 300, true);
        scene.setFill(Color::WHITE);
        if (perspective)
            scene.setCamera(std::make_shared<PerspectiveCamera>());
        scene.pulse();
        const auto picture = paint(400, 300, [&](cnaui::detail::Painter& painter) { scene.paint(painter); }, 1.0, false, true);
        const std::string how = perspective ? "perspective" : "parallel";
        EXPECT_GT(picture.red(125, 125), 250) << how;
        EXPECT_LT(picture.blue(125, 125), 5) << how;
        EXPECT_GT(picture.blue(180, 180), 250) << how;
        EXPECT_GT(picture.red(232, 32), 250) << how; // orange behind the transparent corner
        EXPECT_GT(picture.green(232, 32), 150) << how;
        EXPECT_LT(picture.blue(232, 32), 50) << how; // not the white of the scene
        EXPECT_GT(picture.green(275, 75), 100) << how; // the circle
        EXPECT_LT(picture.red(275, 75), 5) << how;
        // ProjectionLab at z 100: 100 .. 199 flat, 115,108 .. 199,191 in perspective (here at y 170 .. 270: 3 lower down,
        // 23 above the middle, and so on); only its left edge is looked at.
        EXPECT_GT(picture.red(perspective ? 117 : 102, 220), 250) << how;
        EXPECT_GT(picture.green(perspective ? 113 : 98, 220), 250) << how;
    }
}

TEST_F(SceneRender, ShapesLitLikeJavaFX)
{
    // tools/javafx-probes/DefaultLightLab, red with a white highlight of power 4, drawn by CNA: the light from the
    // eye, the highlight added in a second pass that passes the depth test of the first.
    auto material = std::make_shared<paint::PhongMaterial>(Color::RED);
    material->setSpecularColor(Color::WHITE);
    material->setSpecularPower(4);
    auto front = std::make_shared<shape::Box>(100, 100, 100);
    front->setTranslateX(100);
    front->setTranslateY(150);
    auto turned = std::make_shared<shape::Box>(100, 100, 100);
    turned->setTranslateX(300);
    turned->setTranslateY(150);
    turned->setRotationAxis(transform::Rotate::Y_AXIS);
    turned->setRotate(30);
    auto ball = std::make_shared<shape::Sphere>(40);
    ball->setTranslateX(200);
    ball->setTranslateY(250);
    for (const auto& s : std::initializer_list<std::shared_ptr<shape::Shape3D>>{front, turned, ball})
        s->setMaterial(material);
    Scene scene(std::make_shared<Group>(front, turned, ball), 400, 300, true);
    scene.setFill(Color::WHITE);
    scene.setCamera(std::make_shared<PerspectiveCamera>());
    scene.pulse();
    const auto picture = paint(400, 300, [&](cnaui::detail::Painter& painter) { scene.paint(painter); }, 1.0, false, true);
    const struct
    {
        int x, y;
        int r, g, b;
    } samples[] = {{100, 150, 0xff, 0xc6, 0xc6}, {70, 120, 0xff, 0xa2, 0xa2}, {130, 180, 0xff, 0xdc, 0xdc}, {290, 150, 0xff, 0x50, 0x50},
                   {330, 150, 0xff, 0x7a, 0x7a}, {200, 250, 0xff, 0xfe, 0xfe}, {185, 235, 0xe8, 0x0d, 0x0d}, {228, 250, 0xb3, 0x00, 0x00}, {200, 282, 0x9c, 0x00, 0x00}};
    for (const auto& s : samples)
    {
        EXPECT_NEAR(picture.red(s.x, s.y), s.r, 4) << s.x << "," << s.y;
        EXPECT_NEAR(picture.green(s.x, s.y), s.g, 4) << s.x << "," << s.y;
        EXPECT_NEAR(picture.blue(s.x, s.y), s.b, 4) << s.x << "," << s.y;
    }
}

TEST_F(SceneRender, LinesOfAShapeLikeJavaFX)
{
    // WindingLab: the edges of a triangle in DrawMode.LINE, a pixel wide, a line at y 50 on row 49.
    auto mesh = std::make_shared<shape::TriangleMesh>();
    mesh->getPoints().addAll(20, 50, 0, 120, 50, 0, 20, 150, 0);
    mesh->getTexCoords().addAll(0, 0);
    mesh->getFaces().addAll(0, 0, 2, 0, 1, 0);
    auto view = std::make_shared<shape::MeshView>(mesh);
    view->setMaterial(std::make_shared<paint::PhongMaterial>(Color::WHITE));
    view->setDrawMode(shape::DrawMode::LINE);
    Scene scene(std::make_shared<Group>(view), 400, 300, true);
    scene.setFill(Color::BLACK);
    scene.setCamera(std::make_shared<PerspectiveCamera>());
    scene.pulse();
    const auto picture = paint(400, 300, [&](cnaui::detail::Painter& painter) { scene.paint(painter); }, 1.0, false, true);
    EXPECT_GT(picture.red(60, 49), 200);
    EXPECT_LT(picture.red(60, 48), 30);
    EXPECT_LT(picture.red(60, 50), 30);
    EXPECT_GT(picture.red(19, 100), 200);
    EXPECT_LT(picture.red(20, 100), 30);
    EXPECT_LT(picture.red(40, 70), 30);
}

TEST_F(SceneRender, LightsLikeJavaFX)
{
    // tools/javafx-probes/LightLab on the device: a spot light (inner 10, outer 30, falloff 2) and a point light with
    // linear attenuation 0.01 on a white wall, along the middle row.
    const auto lit = [&](const NodePtr& light) {
        auto wall = std::make_shared<shape::Box>(400, 300, 10);
        wall->setTranslateX(200);
        wall->setTranslateY(150);
        wall->setTranslateZ(5);
        wall->setMaterial(std::make_shared<paint::PhongMaterial>(Color::WHITE));
        Scene scene(std::make_shared<Group>(wall, light), 400, 300, true);
        scene.setFill(Color::BLACK);
        scene.setCamera(std::make_shared<PerspectiveCamera>());
        scene.pulse();
        return paint(400, 300, [&](cnaui::detail::Painter& painter) { scene.paint(painter); }, 1.0, false, true);
    };
    auto spot = std::make_shared<SpotLight>();
    spot->setTranslateX(200);
    spot->setTranslateY(150);
    spot->setTranslateZ(-200);
    spot->setInnerAngle(10);
    spot->setOuterAngle(30);
    spot->setFalloff(2);
    auto point = std::make_shared<PointLight>();
    point->setTranslateX(200);
    point->setTranslateY(150);
    point->setTranslateZ(-100);
    point->setLinearAttenuation(0.01);
    const std::pair<NodePtr, std::vector<int>> rows[] = {{spot, {0x00, 0x00, 0x0e, 0x94, 0xfe, 0xfe, 0x90, 0x0c, 0x00, 0x00}},
                                                         {point, {0x29, 0x37, 0x4b, 0x65, 0x7c, 0x7c, 0x65, 0x4a, 0x36, 0x28}}};
    for (const auto& [light, expected] : rows)
    {
        const auto picture = lit(light);
        for (std::size_t i = 0; i < expected.size(); ++i)
        {
            const int x = 20 + 40 * static_cast<int>(i);
            EXPECT_NEAR(picture.red(x, 150), expected[i], 4) << light->getTypeSelector() << " at " << x;
            EXPECT_NEAR(picture.blue(x, 150), expected[i], 4) << light->getTypeSelector() << " at " << x;
        }
    }
}

namespace
{
    namespace xna = Microsoft::Xna::Framework;

    /// A scene with a box in space, painted into a draw list.
    cnaui::detail::DrawList boxInSpace(int width, int height)
    {
        auto box = std::make_shared<shape::Box>(80, 80, 80);
        box->setTranslateX(width / 2.0);
        box->setTranslateY(height / 2.0);
        static std::unique_ptr<Scene> scene; // the textures of the list belong to its nodes
        scene = std::make_unique<Scene>(std::make_shared<Group>(box), width, height, true);
        scene->setCamera(std::make_shared<PerspectiveCamera>());
        scene->setFill(Color::TRANSPARENT); // over a game
        scene->pulse();
        cnaui::detail::RenderCache::instance().beginFrame();
        cnaui::detail::DrawList list;
        cnaui::detail::Painter painter(list, cnaui::geometry::Bounds(0, 0, width, height), 1.0);
        scene->paint(painter);
        return list;
    }

    /// What the game draws after the user interface: red over everything at the depth 0.5.
    void drawRedAtHalfDepth(xna::Graphics::GraphicsDevice& device)
    {
        using namespace xna::Graphics;
        BasicEffect effect(device);
        effect.setVertexColorEnabledProperty(true);
        effect.getCurrentTechniqueProperty()->getPassesProperty()[0]->Apply();
        device.setDepthStencilStateProperty(DepthStencilState::Default);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setBlendStateProperty(BlendState::Opaque);
        const VertexPositionColor quad[] = {{xna::Vector3(-1, -1, 0.5f), xna::Color::Red}, {xna::Vector3(-1, 1, 0.5f), xna::Color::Red},
                                            {xna::Vector3(1, -1, 0.5f), xna::Color::Red}, {xna::Vector3(1, 1, 0.5f), xna::Color::Red}};
        device.DrawUserPrimitives(PrimitiveType::TriangleStrip, quad, 0, 2);
    }
}

// The audit of 2026-12-25: a 3D view drawn over a game leaves the depth buffer of the game as it was, so what the game
// draws afterwards is hidden where it drew nearer before, as after a user interface in 2D (decision 19).
TEST_F(SceneRender, AViewLeavesTheDepthBufferOfTheGameAsItWas)
{
    using namespace xna::Graphics;
    const auto list = boxInSpace(200, 150);
    ASSERT_FALSE(list.views.empty());
    auto& gd = device();
    RenderTarget2D target(gd, 200, 150, false, SurfaceFormat::Color, DepthFormat::Depth24, 0, RenderTargetUsage::PreserveContents);
    gd.SetRenderTarget(&target);
    gd.Clear(ClearOptions::Target | ClearOptions::DepthBuffer, xna::Color::Blue, 0.25f, 0);
    renderer().draw(list);
    drawRedAtHalfDepth(gd);
    gd.SetRenderTarget(nullptr);
    std::vector<xna::Color> pixels(200 * 150);
    target.GetData(pixels.data(), 200 * 150);
    int red = 0;
    for (const auto& p : pixels)
        red += p.getRProperty() > 200 && p.getGProperty() < 50 && p.getBProperty() < 50 ? 1 : 0;
    EXPECT_EQ(red, 0); // everywhere behind what the game drew at 0.25
    const auto& corner = pixels[5 * 200 + 5];
    EXPECT_EQ(corner.getBProperty(), 255); // the game's picture stays around the view
    EXPECT_EQ(corner.getRProperty(), 0);
    const auto& middle = pixels[75 * 200 + 100];
    EXPECT_GT(middle.getRProperty(), 150); // the box, lit white from the eye, over it
    EXPECT_GT(middle.getGProperty(), 150);
}

// A target that discards its content when bound again cannot wait while the view goes elsewhere: the view is drawn into
// it in place, with its depth buffer, as before.
TEST_F(SceneRender, AViewIsDrawnInPlaceIntoATargetThatDiscardsItsContent)
{
    using namespace xna::Graphics;
    const auto list = boxInSpace(200, 150);
    auto& gd = device();
    RenderTarget2D target(gd, 200, 150, false, SurfaceFormat::Color, DepthFormat::Depth24, 0, RenderTargetUsage::DiscardContents);
    gd.SetRenderTarget(&target);
    gd.Clear(ClearOptions::Target | ClearOptions::DepthBuffer, xna::Color::Blue, 1.0f, 0);
    renderer().draw(list);
    gd.SetRenderTarget(nullptr);
    std::vector<xna::Color> pixels(200 * 150);
    target.GetData(pixels.data(), 200 * 150);
    EXPECT_EQ(pixels[5 * 200 + 5].getBProperty(), 255);
    EXPECT_GT(pixels[75 * 200 + 100].getRProperty(), 150);
}

// The audit of 2026-12-25 (OpenJFX 21 there): a Pane with a blue background keeps it in a 3D scene when a Box is added,
// drawn in its plane under the box.
TEST_F(SceneRender, AParentKeepsItsBackgroundUnderShapesInSpace)
{
    auto box = std::make_shared<shape::Box>(60, 60, 60);
    box->setTranslateX(100);
    box->setTranslateY(75);
    auto pane = std::make_shared<layout::Pane>(box);
    pane->setBackground(layout::Background::fill(Color::BLUE));
    Scene scene(pane, 200, 150, true);
    scene.setCamera(std::make_shared<PerspectiveCamera>());
    scene.pulse();
    const auto picture = paint(200, 150, [&](cnaui::detail::Painter& painter) { scene.paint(painter); }, 1.0, false, true);
    EXPECT_EQ(picture.blue(5, 5), 255); // the background, not the white fill of the scene
    EXPECT_EQ(picture.red(5, 5), 0);
    EXPECT_GT(picture.red(100, 75), 150); // the box, lit white from the eye, over it
    EXPECT_GT(picture.green(100, 75), 150);
}

// The audit of 2026-12-25 counted 2 batches for a lit cube and 4097 with a highlight, whose passes alternated per part;
// they are gathered per shape, and the picture stays.
TEST_F(SceneRender, AHighlightCostsABatchPerShape)
{
    auto box = std::make_shared<shape::Box>(100, 100, 100);
    box->setTranslateX(100);
    box->setTranslateY(75);
    box->getTransforms().add(std::make_shared<transform::Rotate>(30, transform::Rotate::Y_AXIS));
    auto material = std::make_shared<paint::PhongMaterial>(Color::RED);
    material->setSpecularColor(Color::WHITE);
    box->setMaterial(material);
    Scene scene(std::make_shared<Group>(box), 200, 150, true);
    scene.setCamera(std::make_shared<PerspectiveCamera>());
    scene.pulse();
    cnaui::detail::RenderCache::instance().beginFrame();
    cnaui::detail::DrawList list;
    cnaui::detail::Painter painter(list, cnaui::geometry::Bounds(0, 0, 200, 150), 1.0);
    scene.paint(painter);
    std::size_t inSpace = 0;
    for (const auto& batch : list.batches)
        inSpace += batch.mode.view >= 0 ? 1 : 0;
    EXPECT_LE(inSpace, 2U); // the faces, and their highlight
}

// Decision 19: where the device runs CNAUI's shader, a shape in space is one mesh draw, lit per pixel by the same formulas
// as the processor's light per corner of divided faces; the pictures agree but for the small errors of those divisions.
TEST_F(SceneRender, ShapesLitOnTheDeviceLikeOnTheProcessor)
{
    const auto picture = [&](bool lit) {
        auto ball = std::make_shared<shape::Sphere>(60);
        ball->setTranslateX(110);
        ball->setTranslateY(150);
        auto shiny = std::make_shared<paint::PhongMaterial>(Color::RED);
        shiny->setSpecularColor(Color::WHITE);
        shiny->setSpecularPower(20);
        ball->setMaterial(shiny);
        auto box = std::make_shared<shape::Box>(90, 90, 90);
        box->setTranslateX(290);
        box->setTranslateY(150);
        box->getTransforms().addAll(std::make_shared<transform::Rotate>(30, transform::Rotate::Y_AXIS), std::make_shared<transform::Rotate>(20, transform::Rotate::X_AXIS));
        box->setMaterial(std::make_shared<paint::PhongMaterial>(Color::CORNFLOWERBLUE));
        auto lamp = std::make_shared<PointLight>(Color::WHITE);
        lamp->setTranslateX(150);
        lamp->setTranslateY(40);
        lamp->setTranslateZ(-300);
        auto spot = std::make_shared<SpotLight>(Color::web("#ffcc66"));
        spot->setTranslateX(350);
        spot->setTranslateY(300);
        spot->setTranslateZ(-200);
        spot->setDirection(cnaui::geometry::Point3D(-0.3, -0.6, 1));
        spot->setOuterAngle(40);
        spot->setInnerAngle(20);
        auto ambient = std::make_shared<AmbientLight>(Color::gray(0.15));
        Scene scene(std::make_shared<Group>(ball, box, lamp, spot, ambient), 400, 300, true);
        scene.setFill(Color::BLACK);
        scene.setCamera(std::make_shared<PerspectiveCamera>());
        scene.pulse();
        return paint(400, 300, [&](cnaui::detail::Painter& painter) { scene.paint(painter); }, 1.0, false, true, lit);
    };
    const auto processor = picture(false), device = picture(true);
    if (const char* dump = std::getenv("CNAUI_DUMP"))
    {
        processor.save(std::string(dump) + "/processor.ppm");
        device.save(std::string(dump) + "/device.ppm");
    }
    const auto difference = [](const auto& a, const auto& b) {
        return std::max({std::abs(a.getRProperty() - b.getRProperty()), std::abs(a.getGProperty() - b.getGProperty()), std::abs(a.getBProperty() - b.getBProperty())});
    };
    int apart = 0, far = 0;
    for (int y = 1; y + 1 < 300; ++y)
        for (int x = 1; x + 1 < 400; ++x)
        {
            const int d = difference(processor.at(x, y), device.at(x, y));
            apart += d > 8 ? 1 : 0;
            // Where the processor's picture changes sharply, at an edge, the device's may be a pixel off.
            const bool edge = std::max({difference(processor.at(x, y), processor.at(x - 1, y)), difference(processor.at(x, y), processor.at(x + 1, y)),
                                        difference(processor.at(x, y), processor.at(x, y - 1)), difference(processor.at(x, y), processor.at(x, y + 1))}) > 24;
            far += d > 24 && !edge ? 1 : 0;
        }
    if (!renderer().lightsMeshes())
    {
        EXPECT_EQ(apart, 0); // the processor lights everything here, so both are its pictures
        return;
    }
    // The edges of the shapes may be a pixel off, where the processor divides faces and the device does not.
    EXPECT_LT(apart, 1200) << "of 120000 pixels";
    EXPECT_LT(far, 20) << "away from edges";
    EXPECT_GT(device.red(110, 150), 100); // the ball is lit
    EXPECT_GT(device.blue(290, 150), 60); // and the box
}

// The audit of 2026-12-25: SceneAntialiasing.BALANCED was kept but not drawn. A view with it gets four samples a pixel
// where the device has them, so the edges of a shape have colours between the shape's and the fill's.
TEST_F(SceneRender, BalancedAntialiasingSmoothsTheEdgesWhereTheDeviceCan)
{
    const auto picture = [&](SceneAntialiasing smoothing) {
        auto box = std::make_shared<shape::Box>(120, 120, 120);
        box->setTranslateX(150);
        box->setTranslateY(100);
        box->getTransforms().addAll(std::make_shared<transform::Rotate>(25, transform::Rotate::Y_AXIS), std::make_shared<transform::Rotate>(15, transform::Rotate::X_AXIS));
        box->setMaterial(std::make_shared<paint::PhongMaterial>(Color::WHITE));
        auto space = std::make_shared<SubScene>(std::make_shared<Group>(box), 300, 200, true, smoothing);
        space->setFill(Color::BLACK);
        space->setCamera(std::make_shared<PerspectiveCamera>());
        Scene scene(std::make_shared<Group>(space), 300, 200);
        scene.pulse();
        return paint(300, 200, [&](cnaui::detail::Painter& painter) { scene.paint(painter); }, 1.0, false, false, true);
    };
    // Pixels on a sharp step of brightness that lie between its two sides: there are hardly any on hard edges.
    const auto between = [](const cnaui::test::Picture& p) {
        int count = 0;
        for (int y = 1; y + 1 < p.height; ++y)
            for (int x = 1; x + 1 < p.width; ++x)
            {
                const int c = p.red(x, y);
                for (const auto& [a, b] : {std::pair(p.red(x - 1, y), p.red(x + 1, y)), std::pair(p.red(x, y - 1), p.red(x, y + 1))})
                    if (std::abs(a - b) > 60 && c > std::min(a, b) + 15 && c < std::max(a, b) - 15)
                    {
                        ++count;
                        break;
                    }
            }
        return count;
    };
    const int hard = between(picture(SceneAntialiasing::DISABLED)), smooth = between(picture(SceneAntialiasing::BALANCED));
    using namespace Microsoft::Xna::Framework::Graphics;
    RenderTarget2D probe(device(), 4, 4, false, SurfaceFormat::Color, DepthFormat::Depth24, 4, RenderTargetUsage::PreserveContents);
    if (probe.getMultiSampleCountProperty() > 0)
        EXPECT_GT(smooth, 3 * hard + 100) << hard;
    else
        EXPECT_EQ(smooth, hard); // a device without samples draws both alike
}

// tools/javafx-probes/BumpLab: JavaFX 21's bump map turns the normal to normalize(rgb / 255 * 2 - 1) in the plane of the
// face, x where u grows and y where v grows; the colour in the middle of a white wall lit from one side, on the processor
// and on the device.
TEST_F(SceneRender, BumpMapsLikeJavaFX)
{
    const auto centre = [&](Color colour, cnaui::geometry::Point3D direction, bool lit) {
        auto map = std::make_shared<image::WritableImage>(8, 8);
        for (int y = 0; y < 8; ++y)
            for (int x = 0; x < 8; ++x)
                map->getPixelWriter()->setColor(x, y, colour);
        auto wall = std::make_shared<shape::Box>(300, 200, 10);
        wall->setTranslateX(200);
        wall->setTranslateY(150);
        wall->setTranslateZ(5);
        auto material = std::make_shared<paint::PhongMaterial>(Color::WHITE);
        material->setBumpMap(map);
        wall->setMaterial(material);
        auto light = std::make_shared<DirectionalLight>(Color::WHITE);
        light->setDirection(direction);
        Scene scene(std::make_shared<Group>(wall, light), 400, 300, true);
        scene.setFill(Color::BLACK);
        scene.setCamera(std::make_shared<PerspectiveCamera>());
        scene.pulse();
        return paint(400, 300, [&](cnaui::detail::Painter& painter) { scene.paint(painter); }, 1.0, false, true, lit).red(200, 150);
    };
    for (const bool lit : {false, true})
    {
        const std::string where = lit ? "device" : "processor";
        EXPECT_NEAR(centre(Color::rgb(128, 128, 255), {0, 0, 1}, lit), 0xff, 2) << where << ": flat, from the front";
        EXPECT_NEAR(centre(Color::rgb(255, 128, 128), {-1, 0, 0}, lit), 0xff, 2) << where << ": +r from +x";
        EXPECT_NEAR(centre(Color::rgb(255, 128, 128), {0, 0, 1}, lit), 0x01, 2) << where << ": +r from the front";
        EXPECT_NEAR(centre(Color::rgb(0, 128, 128), {1, 0, 0}, lit), 0xff, 2) << where << ": -r from -x";
        EXPECT_NEAR(centre(Color::rgb(128, 255, 128), {0, -1, 0}, lit), 0xff, 2) << where << ": +g from below";
        EXPECT_NEAR(centre(Color::rgb(128, 0, 128), {0, 1, 0}, lit), 0xff, 2) << where << ": -g from above";
        EXPECT_NEAR(centre(Color::rgb(192, 128, 222), {0, 0, 1}, lit), 0xd3, 3) << where << ": half +r from the front";
        EXPECT_NEAR(centre(Color::rgb(192, 128, 222), {-1, 0, 0}, lit), 0x90, 3) << where << ": half +r from +x";
    }
}

// Equal shapes with one material and light are drawn by the device as instances of one draw, each with its own
// transform and opacity; the picture is the processor's (decision 19).
TEST_F(SceneRender, EqualShapesAreDrawnTogetherLikeOneByOne)
{
    const auto picture = [&](bool lit) {
        auto group = std::make_shared<Group>();
        auto material = std::make_shared<paint::PhongMaterial>(Color::CORAL);
        material->setSpecularColor(Color::WHITE);
        for (int i = 0; i < 24; ++i)
        {
            auto box = std::make_shared<shape::Box>(30, 30, 30);
            box->setMaterial(material);
            box->setTranslateX(40 + (i % 6) * 64);
            box->setTranslateY(50 + (i / 6) * 64);
            box->setRotationAxis(transform::Rotate::Y_AXIS);
            box->setRotate(10.0 * i);
            box->setOpacity(i % 3 == 0 ? 0.5 : 1.0);
            group->getChildren().add(box);
        }
        auto lamp = std::make_shared<PointLight>(Color::WHITE);
        lamp->setTranslateX(200);
        lamp->setTranslateY(-100);
        lamp->setTranslateZ(-400);
        group->getChildren().add(lamp);
        Scene scene(group, 400, 300, true);
        scene.setFill(Color::BLACK);
        scene.setCamera(std::make_shared<PerspectiveCamera>());
        scene.pulse();
        return paint(400, 300, [&](cnaui::detail::Painter& painter) { scene.paint(painter); }, 1.0, false, true, lit);
    };
    const auto processor = picture(false), device = picture(true);
    if (const char* dump = std::getenv("CNAUI_DUMP"))
    {
        processor.save(std::string(dump) + "/inst-processor.ppm");
        device.save(std::string(dump) + "/inst-device.ppm");
    }
    const auto difference = [](const auto& a, const auto& b) {
        return std::max({std::abs(a.getRProperty() - b.getRProperty()), std::abs(a.getGProperty() - b.getGProperty()), std::abs(a.getBProperty() - b.getBProperty())});
    };
    int far = 0;
    for (int y = 1; y + 1 < 300; ++y)
        for (int x = 1; x + 1 < 400; ++x)
        {
            const bool edge = std::max({difference(processor.at(x, y), processor.at(x - 1, y)), difference(processor.at(x, y), processor.at(x + 1, y)),
                                        difference(processor.at(x, y), processor.at(x, y - 1)), difference(processor.at(x, y), processor.at(x, y + 1))}) > 24;
            far += difference(processor.at(x, y), device.at(x, y)) > 24 && !edge ? 1 : 0;
        }
    EXPECT_LT(far, 40) << "away from edges";
    if (renderer().lightsMeshes())
    {
        EXPECT_EQ(renderer().meshCount(), 1U); // one geometry for the 24 boxes
    }
}

// A scaled shape is lit in its frame stretched by the scale, as JavaFX 21 does (ScaledNormal2Lab, ScaledNormal3Lab): the
// vectors to the eye and to a point light are made unit in the frame, the direction of a directional light is not, so that
// under it a shape scaled by 2 is lighter and one scaled by 0.5 darker, also evenly.
TEST_F(SceneRender, ScaledShapesAreLitLikeJavaFX)
{
    // A direction for a directional light, or for a point light its place from the middle of the scene.
    const auto centre = [&](bool slanted, cnaui::geometry::Point3D scale, double power, cnaui::geometry::Point3D direction, bool lit, bool point = false) {
        auto mesh = std::make_shared<shape::TriangleMesh>();
        if (slanted)
            mesh->getPoints().addAll(-50.0F, -50.0F, -50.0F, -50.0F, 50.0F, -50.0F, 50.0F, 0.0F, 50.0F);
        else
            mesh->getPoints().addAll(-50.0F, -50.0F, 0.0F, -50.0F, 50.0F, 0.0F, 50.0F, 0.0F, 0.0F);
        mesh->getTexCoords().addAll(0.0F, 0.0F);
        mesh->getFaces().addAll(0, 0, 1, 0, 2, 0, 0, 0, 2, 0, 1, 0);
        auto view = std::make_shared<shape::MeshView>(mesh);
        auto material = std::make_shared<paint::PhongMaterial>(power > 0 ? Color::BLACK : Color::WHITE);
        if (power > 0)
        {
            material->setSpecularColor(Color::WHITE);
            material->setSpecularPower(power);
        }
        view->setMaterial(material);
        view->setTranslateX(200);
        view->setTranslateY(150);
        view->setScaleX(scale.getX());
        view->setScaleY(scale.getY());
        view->setScaleZ(scale.getZ());
        std::shared_ptr<Node> light;
        if (point)
        {
            auto lamp = std::make_shared<PointLight>(Color::WHITE);
            lamp->setTranslateX(200 + direction.getX());
            lamp->setTranslateY(150 + direction.getY());
            lamp->setTranslateZ(direction.getZ());
            light = lamp;
        }
        else
        {
            auto lamp = std::make_shared<DirectionalLight>(Color::WHITE);
            lamp->setDirection(direction);
            light = lamp;
        }
        Scene scene(std::make_shared<Group>(view, light), 400, 300, true);
        scene.setFill(Color::BLACK);
        scene.setCamera(std::make_shared<PerspectiveCamera>());
        scene.pulse();
        return paint(400, 300, [&](cnaui::detail::Painter& painter) { scene.paint(painter); }, 1.0, false, true, lit).red(195, 150);
    };
    const cnaui::geometry::Point3D ahead(0, 0, 1), oblique(1, 0, 1), farAhead(0, 0, -100000), farLeft(-100000, 0, -100000);
    for (const bool lit : {false, true})
    {
        const std::string where = lit ? "device" : "processor";
        // Diffuse light (JavaFX's middle colours in the comments).
        EXPECT_NEAR(centre(true, {1, 1, 1}, 0, ahead, lit), 0xb4, 3) << where;
        EXPECT_NEAR(centre(true, {2, 2, 2}, 0, ahead, lit), 0xff, 3) << where;
        EXPECT_NEAR(centre(true, {0.5, 0.5, 0.5}, 0, ahead, lit), 0x5a, 3) << where;
        EXPECT_NEAR(centre(true, {2, 1, 1}, 0, ahead, lit), 0xb4, 3) << where;
        EXPECT_NEAR(centre(true, {1, 1, 0.25}, 0, ahead, lit), 0x2d, 3) << where;
        EXPECT_NEAR(centre(false, {1, 1, 0.5}, 0, ahead, lit), 0x80, 3) << where;
        EXPECT_NEAR(centre(false, {1, 1, 0.25}, 0, ahead, lit), 0x40, 3) << where;
        EXPECT_NEAR(centre(false, {1, 1, 0.5}, 0, oblique, lit), 0x5a, 3) << where;
        EXPECT_NEAR(centre(false, {2, 1, 1}, 0, oblique, lit), 0xb4, 3) << where;
        // The highlight alone.
        EXPECT_NEAR(centre(false, {1, 1, 0.5}, 1, ahead, lit), 0x7f, 3) << where;
        EXPECT_NEAR(centre(false, {1, 1, 0.75}, 2, ahead, lit), 0x8f, 3) << where;
        EXPECT_NEAR(centre(false, {0.5, 0.5, 0.5}, 2, ahead, lit), 0x40, 3) << where;
        EXPECT_NEAR(centre(false, {1, 1, 1}, 1, oblique, lit), 0xb6, 3) << where;
        EXPECT_NEAR(centre(false, {1, 1, 0.5}, 1, oblique, lit), 0x5d, 3) << where;
        EXPECT_NEAR(centre(false, {2, 1, 1}, 1, oblique, lit), 0xba, 3) << where;
        EXPECT_NEAR(centre(false, {0.5, 1, 1}, 1, oblique, lit), 0xb5, 3) << where;
        // A point light: the same for an even scale.
        EXPECT_NEAR(centre(true, {2, 2, 2}, 0, farAhead, lit, true), 0xb4, 3) << where;
        EXPECT_NEAR(centre(true, {1, 1, 2}, 0, farAhead, lit, true), 0xb4, 3) << where;
        EXPECT_NEAR(centre(false, {0.5, 0.5, 0.5}, 0, farAhead, lit, true), 0xff, 3) << where;
        EXPECT_NEAR(centre(true, {1, 1, 1}, 0, farLeft, lit, true), 0x00, 3) << where;
        EXPECT_NEAR(centre(true, {1, 1, 2}, 0, farLeft, lit, true), 0x51, 3) << where;
        EXPECT_NEAR(centre(false, {0.5, 0.5, 0.5}, 2, farAhead, lit, true), 0xff, 3) << where;
        EXPECT_NEAR(centre(false, {2, 2, 2}, 1, farLeft, lit, true), 0xb6, 3) << where;
        EXPECT_NEAR(centre(false, {1, 1, 2}, 1, farLeft, lit, true), 0xe5, 3) << where;
        EXPECT_NEAR(centre(false, {1, 1, 0.5}, 1, farLeft, lit, true), 0x76, 3) << where;
        EXPECT_NEAR(centre(false, {2, 1, 1}, 1, farLeft, lit, true), 0x76, 3) << where;
    }
}

// The texture of a sphere: v grows with the height, not with the angle, as in JavaFX 21 (SphereLatitudeLab, the camera of
// Ensemble8's 3D Sphere): the rows of the middle column where the colour changes between bands of 1/8 of the texture.
TEST_F(SceneRender, SphereTexturesFollowTheHeightLikeJavaFX)
{
    auto texture = std::make_shared<image::WritableImage>(64, 64);
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 64; ++x)
            texture->getPixelWriter()->setColor(x, y, (y / 8) % 2 == 0 ? Color::RED : Color::BLUE);
    const auto changes = [&](double tilt, bool lit) {
        auto material = std::make_shared<paint::PhongMaterial>(Color::WHITE);
        material->setDiffuseMap(texture);
        auto earth = std::make_shared<shape::Sphere>(5);
        earth->setMaterial(material);
        auto camera = std::make_shared<PerspectiveCamera>(true);
        camera->getTransforms().addAll(std::make_shared<transform::Rotate>(-20, transform::Rotate::Y_AXIS), std::make_shared<transform::Rotate>(tilt, transform::Rotate::X_AXIS),
                                       std::make_shared<transform::Translate>(0, 0, -20));
        auto root = std::make_shared<Group>(camera, earth, std::make_shared<AmbientLight>(Color::WHITE));
        auto sub = std::make_shared<SubScene>(root, 400, 300, true, SceneAntialiasing::DISABLED);
        sub->setFill(Color::WHITE);
        sub->setCamera(camera);
        Scene scene(std::make_shared<Group>(sub), 400, 300);
        scene.pulse();
        const auto image = paint(400, 300, [&](cnaui::detail::Painter& painter) { scene.paint(painter); }, 1.0, false, true, lit);
        std::vector<int> rows;
        int last = -1;
        for (int y = 0; y < 300; ++y)
        {
            const auto c = image.at(200, y);
            const int kind = c.getRProperty() > 150 && c.getBProperty() > 150 ? 0 : c.getRProperty() > c.getBProperty() ? 1 : 2;
            if (kind != last && last >= 1 && kind >= 1)
                rows.push_back(y);
            last = kind;
        }
        return rows;
    };
    for (const bool lit : {false, true})
    {
        const std::string where = lit ? "device" : "processor";
        const std::pair<double, std::vector<int>> expected[] = {{0, {24, 61, 104, 150, 196, 239, 276}}, {-20, {64, 118, 168, 212, 250, 278, 293}}};
        for (const auto& [tilt, rows] : expected)
        {
            const auto got = changes(tilt, lit);
            ASSERT_EQ(got.size(), rows.size()) << where << ", tilt " << tilt;
            for (std::size_t k = 0; k < rows.size(); ++k)
                EXPECT_NEAR(got[k], rows[k], 2) << where << ", tilt " << tilt << ", change " << k;
        }
    }
}

// A fill from white to transparent white blended with OVERLAY, as the area of Ensemble8's curve-fitted chart: where the
// fill is transparent the background stays, where it is opaque the overlay is complete, in between the overlay is mixed
// in by the alpha of the fill; also in a group inside a clipped region (tools/javafx-probes/OverlayGradientLab-fx.txt).
TEST_F(SceneRender, OverlayOfATransparentFillMixesByItsAlphaLikeJavaFX)
{
    const auto fill = [] {
        auto r = std::make_shared<shape::Rectangle>(0, 0, 200, 40);
        r->setFill(paint::LinearGradient(0, 0, 1, 0, true, paint::CycleMethod::NO_CYCLE, std::vector<paint::Stop>{{0, Color::WHITE}, {1, Color::rgb(255, 255, 255, 0)}}));
        r->setBlendMode(effect::BlendMode::OVERLAY);
        return r;
    };
    const auto background = [] {
        auto r = std::make_shared<shape::Rectangle>(0, 0, 200, 40);
        r->setFill(Color::rgb(120, 80, 60));
        return r;
    };
    // JavaFX 21: 2:239,159,119 50:210,140,105 100:180,120,90 150:150,100,75 198:121,80,60
    const std::vector<std::tuple<int, int, int, int>> expected{{2, 239, 159, 119}, {50, 210, 140, 105}, {100, 180, 120, 90}, {150, 150, 100, 75}, {198, 121, 80, 60}};
    auto plot = std::make_shared<layout::Pane>(std::make_shared<Group>(fill()));
    plot->setClip(std::make_shared<shape::Rectangle>(0, 0, 201, 41));
    for (const auto& [name, root] : std::vector<std::pair<std::string, std::shared_ptr<Parent>>>{
             {"direct", std::make_shared<layout::Pane>(background(), fill())},
             {"group", std::make_shared<layout::Pane>(background(), std::make_shared<Group>(fill()))},
             {"clipped", std::make_shared<layout::Pane>(background(), plot)}})
    {
        const auto picture = show(root, 200, 40);
        for (const auto& [x, r, g, b] : expected)
        {
            EXPECT_NEAR(picture.red(x, 20), r, 3) << name << " at " << x;
            EXPECT_NEAR(picture.green(x, 20), g, 3) << name << " at " << x;
            EXPECT_NEAR(picture.blue(x, 20), b, 3) << name << " at " << x;
        }
    }
}

// JavaFX 21, tools/javafx-probes/RadialRepeatLab-fx.txt: a circle of radius 50 painted with a RadialGradient that repeats, not
// proportional, of radius 15 about a point 50,50 from the center of the circle, ORANGE to PURPLE. Its rings are concentric
// everywhere (seen on the page LinearGradient of samples/, where the far side of the circle showed blocks instead).
TEST_F(SceneRender, ARepeatingRadialGradientLikeJavaFX)
{
    using namespace cnaui::scene::paint;
    auto circle = std::make_shared<shape::Circle>(50, 50, 50, Paint(RadialGradient(0, 0, 100, 100, 15, false, CycleMethod::REPEAT, Stop(0, Color::ORANGE), Stop(1, Color::PURPLE))));
    auto pane = std::make_shared<layout::Pane>(circle);
    const auto picture = show(pane, 100, 100);
    const struct
    {
        int x, y;
        unsigned rgb;
    } seen[] = {{50, 50, 0xa5305b}, {30, 30, 0xb4434c}, {10, 50, 0x92176e}, {50, 10, 0x92176e}, {20, 20, 0xbb4d45}, {80, 80, 0x8f1471}, {90, 50, 0xcd6433}};
    for (const auto& point : seen)
    {
        EXPECT_NEAR(picture.red(point.x, point.y), (point.rgb >> 16) & 255, 16) << point.x << "," << point.y;
        EXPECT_NEAR(picture.green(point.x, point.y), (point.rgb >> 8) & 255, 16) << point.x << "," << point.y;
        EXPECT_NEAR(picture.blue(point.x, point.y), point.rgb & 255, 16) << point.x << "," << point.y;
    }
}

// JavaFX 21, tools/javafx-probes/ClipEffectLab-fx.txt: the effect of a node is drawn before its clip cuts it, so the shadow of a
// clipped circle stays inside the clip.
TEST_F(SceneRender, AClipCutsTheEffectLikeJavaFX)
{
    auto circle = std::make_shared<shape::Circle>(230, 90, 60, Color::TOMATO);
    circle->setClip(std::make_shared<shape::Rectangle>(170, 40, 120, 70));
    circle->setEffect(std::make_shared<effect::DropShadow>(10, 4, 4, Color::rgb(0, 0, 0, 0.5)));
    auto pane = std::make_shared<layout::Pane>(circle);
    pane->setStyle("-fx-background-color: white;");
    const auto picture = show(pane, 400, 200);
    EXPECT_EQ(circle->getBoundsInLocal(), cnaui::geometry::Bounds(170, 40, 120, 70));
    for (const auto& [x, y] : {std::pair{293, 80}, std::pair{296, 108}, std::pair{240, 112}, std::pair{240, 115}, std::pair{175, 115}})
    {
        EXPECT_GT(picture.red(x, y), 245) << x << "," << y;
        EXPECT_GT(picture.green(x, y), 245) << x << "," << y;
        EXPECT_GT(picture.blue(x, y), 245) << x << "," << y;
    }
    EXPECT_GT(picture.red(230, 90), 245); // the circle itself, tomato
    EXPECT_LT(picture.blue(230, 90), 90);
}

// JavaFX 21, tools/javafx-probes/BlendInputsLab-fx.txt: a Blend of an ImageInput of stripes below a translucent ColorInput above, in six
// modes, on white: the colors of a light and a dark stripe.
TEST_F(SceneRender, BlendsOfInputsLikeJavaFX)
{
    using namespace cnaui::scene::effect;
    auto stripes = std::make_shared<image::WritableImage>(60, 60);
    for (int y = 0; y < 60; ++y)
        for (int x = 0; x < 60; ++x)
            stripes->getPixelWriter()->setColor(x, y, (x / 10) % 2 ? Color::DARKSLATEBLUE : Color::LIGHTSTEELBLUE);
    const struct
    {
        BlendMode mode;
        unsigned light, dark;
    } seen[] = {{BlendMode::MULTIPLY, 0xa27048, 0x42232d}, {BlendMode::SCREEN, 0xe9dae2, 0xcc8699}, {BlendMode::OVERLAY, 0xe2c1cb, 0x763a4b},
                {BlendMode::DIFFERENCE, 0x4e64be, 0x8c3b6b}, {BlendMode::ADD, 0xeff3f8, 0xda9dab}, {BlendMode::LIGHTEN, 0xdbc4de, 0xc66c8b}};
    auto pane = std::make_shared<layout::Pane>();
    pane->setStyle("-fx-background-color: white;");
    for (int i = 0; i < 6; ++i)
    {
        auto r = std::make_shared<shape::Rectangle>(60, 60);
        r->setEffect(std::make_shared<Blend>(seen[i].mode, std::make_shared<ImageInput>(stripes), std::make_shared<ColorInput>(0, 0, 60, 60, Color::rgb(230, 120, 40, 0.8))));
        r->setLayoutX(i * 70);
        pane->getChildren().add(r);
    }
    const auto picture = show(pane, 420, 60);
    for (int i = 0; i < 6; ++i)
        for (const auto& [x, rgb] : {std::pair{i * 70 + 5, seen[i].light}, std::pair{i * 70 + 15, seen[i].dark}})
        {
            EXPECT_NEAR(picture.red(x, 30), (rgb >> 16) & 255, 12) << "mode " << i << " at " << x;
            EXPECT_NEAR(picture.green(x, 30), (rgb >> 8) & 255, 12) << "mode " << i << " at " << x;
            EXPECT_NEAR(picture.blue(x, 30), rgb & 255, 12) << "mode " << i << " at " << x;
        }
}

// JavaFX 21, tools/javafx-probes/BackgroundImageLab-fx.txt: an image of 20 by 20 (left half red, right half blue, its lowest row green)
// as the background of a region of 130 by 70, in each repeat, position and size: one row (y = 5) and one column (x = 5), R, B and G for
// the image, '.' for the white fill, '?' for a mixed pixel, where either is accepted.
TEST_F(SceneRender, BackgroundImagesLikeJavaFX)
{
    using namespace cnaui::scene::layout;
    auto image = std::make_shared<image::WritableImage>(20, 20);
    for (int y = 0; y < 20; ++y)
        for (int x = 0; x < 20; ++x)
            image->getPixelWriter()->setColor(x, y, y == 19 ? Color::LIME : x < 10 ? Color::RED : Color::BLUE);
    using R = BackgroundRepeat;
    const auto sized = [](double w, double h, bool percentage, bool contain, bool cover) { return BackgroundSize{w, h, percentage, percentage, contain, cover}; };
    const struct
    {
        const char* name;
        BackgroundImage background;
        const char* row;
        const char* column;
    } cases[] = {
        {"REPEAT", {image, R::REPEAT, R::REPEAT, BackgroundPosition::DEFAULT, BackgroundSize::DEFAULT},
         "RRRRRRRRRRBBBBBBBBBBRRRRRRRRRRBBBBBBBBBBRRRRRRRRRRBBBBBBBBBBRRRRRRRRRRBBBBBBBBBBRRRRRRRRRRBBBBBBBBBBRRRRRRRRRRBBBBBBBBBBRRRRRRRRRR",
         "RRRRRRRRRRRRRRRRRRRGRRRRRRRRRRRRRRRRRRRGRRRRRRRRRRRRRRRRRRRGRRRRRRRRRR"},
        {"NO_REPEAT", {image, R::NO_REPEAT, R::NO_REPEAT, BackgroundPosition::DEFAULT, BackgroundSize::DEFAULT},
         "RRRRRRRRRRBBBBBBBBBB..............................................................................................................",
         "RRRRRRRRRRRRRRRRRRRG.................................................."},
        {"SPACE", {image, R::SPACE, R::SPACE, BackgroundPosition::DEFAULT, BackgroundSize::DEFAULT},
         "RRRRRRRRRRBBBBBBBBBB..RRRRRRRRRRBBBBBBBBBB..RRRRRRRRRRBBBBBBBBBB..RRRRRRRRRRBBBBBBBBBB..RRRRRRRRRRBBBBBBBBBB..RRRRRRRRRRBBBBBBBBBB",
         "RRRRRRRRRRRRRRRRRRRG.....RRRRRRRRRRRRRRRRRRRG.....RRRRRRRRRRRRRRRRRRRG"},
        {"ROUND", {image, R::ROUND, R::ROUND, BackgroundPosition::DEFAULT, BackgroundSize::DEFAULT},
         "RRRRRRRRRRRBBBBBBBBBB?RRRRRRRRRR?BBBBBBBBBBRRRRRRRRRRRBBBBBBBBBBBRRRRRRRRRRRBBBBBBBBBB?RRRRRRRRRR?BBBBBBBBBBRRRRRRRRRRRBBBBBBBBBBB",
         "RRRRRRRRRRRRRRRRRRRRRRGRRRRRRRRRRRRRRRRRRRRRR??RRRRRRRRRRRRRRRRRRRRRRG"},
        {"REPEAT CENTER", {image, R::REPEAT, R::REPEAT, BackgroundPosition::CENTER, BackgroundSize::DEFAULT},
         "RRRRRBBBBBBBBBBRRRRRRRRRRBBBBBBBBBBRRRRRRRRRRBBBBBBBBBBRRRRRRRRRRBBBBBBBBBBRRRRRRRRRRBBBBBBBBBBRRRRRRRRRRBBBBBBBBBBRRRRRRRRRRBBBBB",
         "BBBBGBBBBBBBBBBBBBBBBBBBGBBBBBBBBBBBBBBBBBBBGBBBBBBBBBBBBBBBBBBBGBBBBB"},
        {"NO_REPEAT cover", {image, R::NO_REPEAT, R::NO_REPEAT, BackgroundPosition::DEFAULT, sized(BackgroundSize::AUTO, BackgroundSize::AUTO, true, false, true)},
         "RRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRR??BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB",
         "RRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRR"},
        {"NO_REPEAT contain", {image, R::NO_REPEAT, R::NO_REPEAT, BackgroundPosition::DEFAULT, sized(BackgroundSize::AUTO, BackgroundSize::AUTO, true, true, false)},
         "RRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB............................................................",
         "RRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRR?GGG"},
        {"REPEAT 30x10", {image, R::REPEAT, R::REPEAT, BackgroundPosition::DEFAULT, sized(30, 10, false, false, false)},
         "RRRRRRRRRRRRRRRBBBBBBBBBBBBBBBRRRRRRRRRRRRRRRBBBBBBBBBBBBBBBRRRRRRRRRRRRRRRBBBBBBBBBBBBBBBRRRRRRRRRRRRRRRBBBBBBBBBBBBBBBRRRRRRRRRR",
         "RRRRRRRRR?RRRRRRRRR?RRRRRRRRR?RRRRRRRRR?RRRRRRRRR?RRRRRRRRR?RRRRRRRRR?"},
        {"REPEAT 50% auto", {image, R::REPEAT, R::REPEAT, BackgroundPosition::DEFAULT, sized(0.5, BackgroundSize::AUTO, true, false, false)},
         "RRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRR?BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRR?BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB",
         "RRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRR?GGGRRRRR"},
        {"SPACE x, ROUND y", {image, R::SPACE, R::ROUND, BackgroundPosition::DEFAULT, BackgroundSize::DEFAULT},
         "RRRRRRRRRRBBBBBBBBBB..RRRRRRRRRRBBBBBBBBBB..RRRRRRRRRRBBBBBBBBBB..RRRRRRRRRRBBBBBBBBBB..RRRRRRRRRRBBBBBBBBBB..RRRRRRRRRRBBBBBBBBBB",
         "RRRRRRRRRRRRRRRRRRRRRRGRRRRRRRRRRRRRRRRRRRRRR??RRRRRRRRRRRRRRRRRRRRRRG"},
    };
    for (const auto& c : cases)
    {
        auto region = std::make_shared<Region>();
        region->setBackground(Background(std::vector<BackgroundFill>{BackgroundFill(Color::WHITE, CornerRadii::EMPTY, cnaui::geometry::Insets::EMPTY)}, std::vector<BackgroundImage>{c.background}));
        region->setPrefSize(130, 70);
        auto pane = std::make_shared<layout::Pane>(region);
        const auto picture = show(pane, 130, 70);
        const auto code = [&](int x, int y) {
            const int r = picture.red(x, y), g = picture.green(x, y), b = picture.blue(x, y);
            return r > 153 && g < 102 && b < 102 ? 'R' : b > 153 && r < 102 && g < 102 ? 'B' : g > 102 && r < 102 && b < 102 ? 'G' : r > 230 && g > 230 && b > 230 ? '.' : '?';
        };
        std::string row, column;
        for (int x = 0; x < 130; ++x)
            row += code(x, 5);
        for (int y = 0; y < 70; ++y)
            column += code(5, y);
        const auto agree = [](const std::string& ours, const char* theirs) {
            for (std::size_t i = 0; i < ours.size(); ++i)
                if (ours[i] != theirs[i] && ours[i] != '?' && theirs[i] != '?')
                    return false;
            return true;
        };
        EXPECT_TRUE(agree(row, c.row)) << c.name << "\n  ours   " << row << "\n  JavaFX " << c.row;
        EXPECT_TRUE(agree(column, c.column)) << c.name << "\n  ours   " << column << "\n  JavaFX " << c.column;
    }
}

// JavaFX 21, tools/javafx-probes/RoundRepeatLab-fx.txt and BorderRoundLab-fx.txt: ROUND fits as many whole tiles as fit, the count
// rounded down, and draws none when not even one fits; the same for the edges of a border image.
TEST_F(SceneRender, RoundRepeatsRoundDownLikeJavaFX)
{
    using namespace cnaui::scene::layout;
    auto halves = std::make_shared<image::WritableImage>(20, 20);
    for (int y = 0; y < 20; ++y)
        for (int x = 0; x < 20; ++x)
            halves->getPixelWriter()->setColor(x, y, x < 10 ? Color::RED : Color::BLUE);
    const auto redRuns = [&](const auto& picture, int from, int to, int y) {
        int runs = 0;
        bool red = false;
        for (int x = from; x < to; ++x)
        {
            const bool now = picture.red(x, y) > 153 && picture.blue(x, y) < 102;
            runs += now && !red;
            red = now;
        }
        return runs;
    };
    for (const auto& [width, tiles] : {std::pair{17.0, 7}, {19.0, 6}, {20.0, 6}, {26.0, 5}, {27.0, 4}, {35.0, 3}, {50.0, 2}, {70.0, 1}, {100.0, 1}, {140.0, 0}, {300.0, 0}})
    {
        auto region = std::make_shared<Region>();
        region->setPrefSize(130, 20);
        region->setBackground(Background(BackgroundImage{halves, BackgroundRepeat::ROUND, BackgroundRepeat::NO_REPEAT, BackgroundPosition::DEFAULT, BackgroundSize{width, 20, false, false, false, false}}));
        const auto picture = show(std::make_shared<layout::Pane>(region), 130, 20);
        EXPECT_EQ(redRuns(picture, 0, 130, 10), tiles) << "background tiles " << width << " wide";
    }
    auto frame = std::make_shared<image::WritableImage>(30, 30);
    for (int y = 0; y < 30; ++y)
        for (int x = 0; x < 30; ++x)
            frame->getPixelWriter()->setColor(x, y, x >= 10 && x < 20 && y < 10 ? (x < 15 ? Color::RED : Color::BLUE) : Color::GRAY);
    for (const auto& [width, tiles] : {std::pair{45, 2}, {50, 3}, {125, 10}, {127, 10}, {128, 10}, {130, 11}})
    {
        auto region = std::make_shared<Region>();
        region->setPrefSize(width, 30);
        region->setBorder(Border(BorderImage(frame, BorderWidths(10), cnaui::geometry::Insets::EMPTY, BorderWidths(10), false, BorderRepeat::ROUND, BorderRepeat::ROUND)));
        const auto picture = show(std::make_shared<layout::Pane>(region), 140, 30);
        EXPECT_EQ(redRuns(picture, 10, width - 10, 5), tiles) << "border " << width << " wide";
    }
}
