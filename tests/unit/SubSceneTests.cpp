// SPDX-License-Identifier: MIT
// Cameras, the depth buffer of a scene and SubScene. The expected values were printed by JavaFX 21
// (tools/javafx-probes/CameraLab, SubSceneLab).
#include "UiFixture.hpp"

#include <string>

#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/ParallelCamera.hpp"
#include "CNAUI/scene/PerspectiveCamera.hpp"
#include "CNAUI/scene/SubScene.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/image/WritableImage.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"

using namespace cnaui::scene;
using cnaui::geometry::Bounds;
using cnaui::geometry::Point2D;
using cnaui::scene::input::MouseEvent;
using cnaui::scene::paint::Color;

class SubScenes : public cnaui::test::UiTest
{
};

TEST(Cameras, DefaultsLikeJavaFX)
{
    const PerspectiveCamera p, fixed(true);
    const ParallelCamera q;
    EXPECT_EQ(p.getNearClip(), 0.1);
    EXPECT_EQ(p.getFarClip(), 100);
    EXPECT_EQ(p.getFieldOfView(), 30);
    EXPECT_TRUE(p.isVerticalFieldOfView());
    EXPECT_FALSE(p.isFixedEyeAtCameraZero());
    EXPECT_TRUE(fixed.isFixedEyeAtCameraZero());
    EXPECT_EQ(p.getBoundsInLocal(), Bounds(0, 0, 0, 0));
    EXPECT_FALSE(p.getBoundsInLocal().isEmpty());
    EXPECT_EQ(q.getNearClip(), 0.1);
    EXPECT_EQ(q.getFarClip(), 100);
    EXPECT_EQ(p.getTypeSelector(), "PerspectiveCamera");
    EXPECT_EQ(q.getTypeSelector(), "ParallelCamera");
    EXPECT_TRUE(p.getStyleClass().isEmpty());
}

TEST(Cameras, SceneWithADepthBufferLikeJavaFX)
{
    const Scene plain(std::make_shared<Group>(), 100, 100);
    const Scene deep(std::make_shared<Group>(), 100, 100, true);
    const Scene smooth(std::make_shared<Group>(), 100, 100, true, SceneAntialiasing::BALANCED);
    EXPECT_EQ(plain.getCamera(), nullptr);
    EXPECT_FALSE(plain.isDepthBuffer());
    EXPECT_TRUE(deep.isDepthBuffer());
    EXPECT_EQ(plain.getAntiAliasing(), SceneAntialiasing::DISABLED);
    EXPECT_EQ(smooth.getAntiAliasing(), SceneAntialiasing::BALANCED);
}

TEST_F(SubScenes, ValuesSizesAndRootLikeJavaFX)
{
    auto button = std::make_shared<control::Button>("Inside");
    auto resizableRoot = std::make_shared<layout::StackPane>(button);
    auto sub = std::make_shared<SubScene>(resizableRoot, 200, 150);
    auto box = std::make_shared<shape::Rectangle>(20, 20, 50, 40);
    auto fixedRoot = std::make_shared<layout::Pane>(box);
    auto second = std::make_shared<SubScene>(fixedRoot, 120, 100, true, SceneAntialiasing::DISABLED);
    EXPECT_EQ(sub->getWidth(), 200);
    EXPECT_TRUE(sub->getFill().isNull());
    EXPECT_EQ(sub->getCamera(), nullptr);
    EXPECT_FALSE(sub->isDepthBuffer());
    EXPECT_TRUE(second->isDepthBuffer());
    EXPECT_EQ(sub->getTypeSelector(), "SubScene");
    EXPECT_TRUE(sub->getStyleClass().isEmpty());
    EXPECT_FALSE(sub->isResizable());
    EXPECT_EQ(sub->prefWidth(-1), 200);
    EXPECT_EQ(sub->minWidth(-1), 200);
    EXPECT_EQ(sub->getLayoutBounds(), Bounds(0, 0, 200, 150));
    EXPECT_EQ(resizableRoot->getParent(), nullptr);
    EXPECT_TRUE(resizableRoot->getStyleClass().contains("root"));

    auto root = std::make_shared<layout::HBox>(30, std::make_shared<shape::Rectangle>(40, 40, Color::GRAY), sub, second);
    show(root, 500, 300);
    scene->getStylesheets().add("data:text/css,.button{-fx-font-size:20px;}");
    frame();
    EXPECT_EQ(resizableRoot->getWidth(), 200); // a resizable root has the size of the sub-scene
    EXPECT_EQ(resizableRoot->getHeight(), 150);
    EXPECT_EQ(fixedRoot->getWidth(), 120);
    EXPECT_EQ(button->getFont().getSize(), 20); // the style sheets of the scene apply inside
    EXPECT_EQ(button->getScene(), scene.get());
    EXPECT_EQ(second->getBoundsInParent(), Bounds(300, 0, 120, 100));
    EXPECT_EQ(box->localToScene(20, 20), Point2D(20, 20)); // up to the sub-scene
    EXPECT_EQ(box->localToScene(20, 20, true), Point2D(320, 20));
    EXPECT_EQ(box->sceneToLocal(320, 20, true), Point2D(20, 20));
    EXPECT_THROW(sub->setRoot(nullptr), std::invalid_argument);
    EXPECT_EQ(sub->getRoot(), resizableRoot);
    EXPECT_THROW(second->setRoot(resizableRoot), std::invalid_argument);
}

TEST_F(SubScenes, EventsGoThroughTheSubSceneLikeJavaFX)
{
    auto box = std::make_shared<shape::Rectangle>(20, 20, 50, 40);
    auto fixedRoot = std::make_shared<layout::Pane>(box);
    auto second = std::make_shared<SubScene>(fixedRoot, 120, 100);
    second->setFill(Color::LIGHTBLUE);
    auto root = std::make_shared<layout::HBox>(30, std::make_shared<shape::Rectangle>(40, 40, Color::GRAY), std::make_shared<SubScene>(std::make_shared<Group>(), 200, 150),
                                              second);
    show(root, 500, 300);
    std::string log;
    for (const NodePtr& node : std::vector<NodePtr>{box, fixedRoot, second, root})
        node->addEventHandler(MouseEvent::MOUSE_PRESSED, [&log, raw = node.get()](MouseEvent& e) {
            log += std::string(raw->getTypeSelector()) + " " + std::string(dynamic_cast<Node*>(e.getTarget())->getTypeSelector()) + " " +
                   std::to_string(static_cast<int>(e.getX())) + "," + std::to_string(static_cast<int>(e.getY())) + " " + std::to_string(static_cast<int>(e.getSceneX())) + "," +
                   std::to_string(static_cast<int>(e.getSceneY())) + "\n";
        });
    press(box->localToScreen(30, 30));
    EXPECT_EQ(log, "Rectangle Rectangle 30,30 330,30\nPane Rectangle 30,30 330,30\nSubScene Rectangle 30,30 330,30\nHBox Rectangle 330,30 330,30\n");
}

TEST_F(SubScenes, PaintsItsFillAndItsRootClippedToItsSize)
{
    auto box = std::make_shared<shape::Rectangle>(20, 20, 200, 40); // wider than the sub-scene
    box->setFill(Color::RED);
    auto sub = std::make_shared<SubScene>(std::make_shared<Group>(box), 120, 100);
    sub->setFill(Color::BLUE);
    auto root = std::make_shared<layout::Pane>(sub);
    sub->relocate(50, 10);
    show(root, 300, 200);
    const auto image = scene->snapshot();
    const auto at = [&](int x, int y) { return image->getPixelReader()->getArgb(x, y); };
    EXPECT_EQ(at(50 + 5, 10 + 5), 0xff0000ffU);    // the fill
    EXPECT_EQ(at(50 + 30, 10 + 30), 0xffff0000U);  // the root
    const auto background = at(20, 150);
    EXPECT_NE(background, 0xffff0000U);
    EXPECT_EQ(at(50 + 150, 10 + 30), background); // the box outside the sub-scene is cut off
}
