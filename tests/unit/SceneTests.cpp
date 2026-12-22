// SPDX-License-Identifier: MIT
#include <format>

#include <gtest/gtest.h>

#include "CNAUI/detail/UiHost.hpp"
#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/canvas/Canvas.hpp"
#include "CNAUI/scene/effect/Effects.hpp"
#include "CNAUI/scene/layout/GridPane.hpp"
#include "CNAUI/scene/transform/Affine.hpp"
#include "CNAUI/event/ActionEvent.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/robot/Robot.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/TextField.hpp"
#include "UiFixture.hpp"
#include "CNAUI/stage/Popup.hpp"
#include "CNAUI/stage/Stage.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::layout;
using geometry::Bounds;
using geometry::Point2D;
using input::KeyCode;
using input::KeyEvent;
using input::MouseButton;
using input::MouseEvent;

namespace
{
    std::shared_ptr<Pane> pane(const std::string& id, double x, double y, double w, double h)
    {
        auto p = std::make_shared<Pane>();
        p->setId(id);
        p->setPrefSize(w, h);
        p->relocate(x, y);
        return p;
    }

    /// root 200x200; a (10,10 100x100) with b (10,10 50x50) inside; c (120,10 50x50)
    class SceneTest : public ::testing::Test
    {
    protected:
        SceneTest()
        {
            a->getChildren().add(b);
            root->getChildren().addAll(a, c);
            root->setId("root");
            scene = std::make_shared<Scene>(root, 200, 200);
            scene->pulse();
        }
        void logMouse(const std::shared_ptr<Node>& node)
        {
            node->addEventHandler(MouseEvent::ANY, [this, id = node->getId()](MouseEvent& e) {
                const auto* target = dynamic_cast<const Node*>(e.getTarget());
                log += id + ":" + std::string(e.getEventType().getName()).substr(6) + "@" + (target != nullptr ? target->getId() : "?") + " ";
            });
        }
        std::string take() { return std::exchange(log, {}); }
        std::shared_ptr<Pane> root = std::make_shared<Pane>(), a = pane("a", 10, 10, 100, 100), b = pane("b", 10, 10, 50, 50), c = pane("c", 120, 10, 50, 50);
        std::shared_ptr<Scene> scene;
        std::string log;
    };
}

TEST(NodeTest, TransformsAndBounds) // numbers from JavaFX 21
{
    auto r = pane("r", 0, 0, 10, 20);
    Group group(r);
    r->autosize();
    r->setScaleX(2);
    r->setTranslateX(5);
    r->setRotate(90);
    const Bounds b = r->getBoundsInParent();
    EXPECT_NEAR(b.getMinX(), 0, 1e-9);
    EXPECT_NEAR(b.getMinY(), 0, 1e-9);
    EXPECT_NEAR(b.getWidth(), 20, 1e-9);
    EXPECT_NEAR(b.getHeight(), 20, 1e-9);
    const Point2D p = r->parentToLocal(r->localToParent({3, 4}));
    EXPECT_NEAR(p.getX(), 3, 1e-9);
    EXPECT_NEAR(p.getY(), 4, 1e-9);
}

TEST(NodeTest, ChildrenRules)
{
    auto child = pane("x", 0, 0, 1, 1), parent = pane("p", 0, 0, 1, 1), other = pane("o", 0, 0, 1, 1);
    parent->getChildren().add(child);
    EXPECT_THROW(parent->getChildren().add(child), std::invalid_argument);
    EXPECT_THROW(child->getChildren().add(parent), std::invalid_argument);
    EXPECT_THROW(parent->getChildren().add(nullptr), std::invalid_argument);
    other->getChildren().add(child);
    EXPECT_EQ(parent->getChildren().size(), 0);
    EXPECT_EQ(child->getParent(), other.get());
    other.reset();
    EXPECT_EQ(child->getParent(), nullptr);
}

TEST_F(SceneTest, HoverEntersFromOutsideIn)
{
    for (const auto& n : {a, b, c})
        logMouse(n);
    scene->mouseMoved({30, 30}, {});
    EXPECT_TRUE(a->isHover());
    EXPECT_TRUE(b->isHover());
    EXPECT_EQ(take(), "a:ENTERED@a b:ENTERED@b a:ENTERED_TARGET@b b:MOVED@b a:MOVED@b ");
    scene->mouseMoved({130, 30}, {});
    EXPECT_FALSE(a->isHover());
    const auto text = take();
    EXPECT_LT(text.find("a:EXITED@a"), text.find("b:EXITED@b"));
    EXPECT_LT(text.find("b:EXITED@b"), text.find("c:ENTERED@c"));
}

TEST_F(SceneTest, ClickGoesToCommonAncestor)
{
    std::vector<std::string> clicks;
    for (const auto& n : {a, b})
        n->setOnMouseClicked([&clicks, id = n->getId()](MouseEvent& e) { clicks.push_back(id + std::to_string(e.getClickCount())); });
    scene->mousePressed({30, 30}, MouseButton::PRIMARY, {});
    EXPECT_TRUE(b->isPressed());
    scene->mouseReleased({30, 30}, MouseButton::PRIMARY, {});
    EXPECT_FALSE(b->isPressed());
    scene->mousePressed({30, 30}, MouseButton::PRIMARY, {});
    scene->mouseReleased({30, 30}, MouseButton::PRIMARY, {});
    EXPECT_EQ(clicks, (std::vector<std::string>{"b1", "a1", "b2", "a2"}));
    clicks.clear();
    scene->mousePressed({30, 30}, MouseButton::PRIMARY, {});
    scene->mouseReleased({90, 90}, MouseButton::PRIMARY, {});
    ASSERT_EQ(clicks.size(), 1U);
    EXPECT_EQ(clicks[0][0], 'a');
}

TEST_F(SceneTest, DragStaysWithPressedNode)
{
    int dragged = 0, detected = 0, enteredC = 0, releasedB = 0;
    b->setOnMouseDragged([&] { ++dragged; });
    b->setOnDragDetected([&] { ++detected; });
    b->setOnMouseReleased([&] { ++releasedB; });
    c->setOnMouseEntered([&] { ++enteredC; });
    scene->mousePressed({30, 30}, MouseButton::PRIMARY, {});
    scene->mouseMoved({60, 60}, {});
    scene->mouseMoved({130, 30}, {});
    EXPECT_EQ(dragged, 2);
    EXPECT_EQ(detected, 1);
    EXPECT_EQ(enteredC, 0);
    scene->mouseReleased({130, 30}, MouseButton::PRIMARY, {});
    EXPECT_EQ(releasedB, 1);
    EXPECT_EQ(enteredC, 1);
}

TEST_F(SceneTest, DisabledNodesGiveEventsToTheirParent)
{
    std::string target;
    a->setOnMousePressed([&](MouseEvent& e) { target = dynamic_cast<const Node*>(e.getTarget())->getId(); });
    b->setDisable(true);
    EXPECT_TRUE(b->isDisabled());
    scene->mousePressed({30, 30}, MouseButton::PRIMARY, {});
    EXPECT_EQ(target, "a");
}

TEST_F(SceneTest, LocalCoordinatesFollowTheSource)
{
    Point2D inB, inA;
    b->setOnMousePressed([&](MouseEvent& e) { inB = {e.getX(), e.getY()}; });
    a->setOnMousePressed([&](MouseEvent& e) { inA = {e.getX(), e.getY()}; });
    scene->mousePressed({35, 36}, MouseButton::PRIMARY, {});
    EXPECT_EQ(inB, Point2D(15, 16));
    EXPECT_EQ(inA, Point2D(25, 26));
}

TEST_F(SceneTest, FocusTraversalAndRepair)
{
    for (const auto& n : {a, b, c})
        n->setFocusTraversable(true);
    a->requestFocus();
    EXPECT_EQ(scene->getFocusOwner(), a.get());
    scene->keyPressed(KeyCode::TAB, {});
    EXPECT_EQ(scene->getFocusOwner(), b.get());
    scene->keyPressed(KeyCode::TAB, {});
    scene->keyPressed(KeyCode::TAB, {});
    EXPECT_EQ(scene->getFocusOwner(), a.get());
    scene->keyPressed(KeyCode::TAB, {.shift = true});
    EXPECT_EQ(scene->getFocusOwner(), c.get());
    EXPECT_TRUE(scene->traverse(Direction::LEFT));
    EXPECT_NE(scene->getFocusOwner(), c.get());
    b->requestFocus();
    b->setDisable(true);
    scene->pulse();
    EXPECT_EQ(scene->getFocusOwner(), c.get());
    root->getChildren().remove(c);
    scene->pulse();
    EXPECT_EQ(scene->getFocusOwner(), a.get());
}

TEST_F(SceneTest, KeysAndAccelerators)
{
    int typed = 0, saved = 0;
    a->setFocusTraversable(true);
    a->requestFocus();
    a->setOnKeyTyped([&](KeyEvent& e) { typed += e.getCharacter() == "x"; });
    scene->getAccelerators().put(input::KeyCombination::valueOf("Shortcut+S"), [&] { ++saved; });
    scene->keyTyped("x", {});
    EXPECT_EQ(typed, 1);
    EXPECT_FALSE(scene->keyPressed(KeyCode::S, {}));
    EXPECT_TRUE(scene->keyPressed(KeyCode::S, {.control = true}));
    EXPECT_EQ(saved, 1);
}

TEST_F(SceneTest, HandlerMayRemoveItsNode)
{
    b->setOnMousePressed([&] {
        a->getChildren().clear();
        b.reset();
    });
    scene->mousePressed({30, 30}, MouseButton::PRIMARY, {});
    scene->mouseMoved({40, 40}, {});
    scene->mouseReleased({40, 40}, MouseButton::PRIMARY, {});
    EXPECT_EQ(b, nullptr);
}

TEST_F(SceneTest, StylesCascade)
{
    scene->getStylesheets().add("data:text/css,.root { -fx-accent: red; } #a { -fx-background-color: -fx-accent; -fx-padding: 1 2 3 4; } "
                                "#a > Pane:hover { -fx-opacity: 0.5; } .x { -fx-pref-width: 2em; }");
    scene->pulse();
    ASSERT_EQ(a->getBackground().getFills().size(), 1U);
    EXPECT_EQ(a->getBackground().getFills()[0].getFill(), paint::Paint(paint::Color::RED));
    EXPECT_EQ(a->getPadding(), geometry::Insets(1, 2, 3, 4));
    EXPECT_EQ(b->getOpacity(), 1);
    scene->mouseMoved({30, 30}, {});
    scene->pulse();
    EXPECT_EQ(b->getOpacity(), 0.5);
    scene->mouseMoved({130, 30}, {});
    scene->pulse();
    EXPECT_EQ(b->getOpacity(), 1);
    a->setStyle("-fx-accent: blue");
    scene->pulse();
    EXPECT_EQ(a->getBackground().getFills()[0].getFill(), paint::Paint(paint::Color::BLUE));
    EXPECT_EQ(scene->lookup("#a > #b"), b);
    EXPECT_EQ(root->lookupAll(".root Pane").size(), 3U);
}

namespace
{
    struct FakePlatform : detail::HostPlatform
    {
        void setTitle(const std::string& t) override { title = t; }
        void mainWindowHidden() override { hidden = true; }
        std::string title;
        bool hidden = false;
    };
    class HostTest : public SceneTest
    {
    protected:
        HostTest()
        {
            stage.makePrimary(host);
            stage.setTitle("Main");
            stage.setScene(scene);
            stage.show();
            host.resize(200, 200);
            host.setFocused(true);
            host.pulse();
        }
        FakePlatform platform;
        detail::UiHost host{platform};
        stage::Stage stage;
    };
}

TEST_F(HostTest, PrimaryStage)
{
    EXPECT_EQ(platform.title, "Main");
    EXPECT_TRUE(stage.isShowing());
    EXPECT_TRUE(stage.isFocused());
    EXPECT_FALSE(host.frame().batches.empty());
    const auto number = host.frameNumber();
    host.pulse();
    (void)host.frame();
    EXPECT_EQ(host.frameNumber(), number);
    a->setOpacity(0.5);
    host.pulse();
    (void)host.frame();
    EXPECT_EQ(host.frameNumber(), number + 1);

    stage.setOnCloseRequest([](stage::WindowEvent& e) { e.consume(); });
    EXPECT_FALSE(host.closeRequested());
    EXPECT_TRUE(stage.isShowing());
    stage.setOnCloseRequest({});
    EXPECT_TRUE(host.closeRequested());
    EXPECT_TRUE(platform.hidden);
}

TEST_F(HostTest, PopupHidesOnOutsideClick)
{
    stage::Popup popup;
    popup.getContent().add(pane("p", 0, 0, 40, 40));
    popup.setAutoHide(true);
    int pressed = 0;
    a->setOnMousePressed([&] { ++pressed; });
    popup.show(*a, 150, 150);
    host.pulse();
    EXPECT_EQ(popup.getX(), 150);
    EXPECT_TRUE(host.mousePressed({160, 160}));
    host.mouseReleased({160, 160});
    EXPECT_TRUE(popup.isShowing());
    EXPECT_TRUE(host.mousePressed({30, 30}));
    host.mouseReleased({30, 30});
    EXPECT_FALSE(popup.isShowing());
    EXPECT_EQ(pressed, 0); // the click that closed the popup did nothing else
    host.mousePressed({30, 30});
    EXPECT_EQ(pressed, 1);
}

TEST_F(HostTest, SecondaryStageIsModalAndMovable)
{
    stage::Stage dialog;
    dialog.initModality(stage::Modality::APPLICATION_MODAL);
    auto content = pane("d", 0, 0, 80, 40);
    dialog.setScene(std::make_shared<Scene>(content));
    dialog.show();
    host.pulse();
    (void)host.frame();
    EXPECT_EQ(content->getWidth(), 80);
    EXPECT_FALSE(stage.isFocused());
    EXPECT_TRUE(dialog.isFocused());
    int pressed = 0;
    a->setOnMousePressed([&] { ++pressed; });
    host.mousePressed({15, 15});
    host.mouseReleased({15, 15});
    EXPECT_EQ(pressed, 0);
    const double x = dialog.getX(), y = dialog.getY();
    host.mousePressed({x + 10, y + 10});
    host.mouseMoved({x + 15, y + 17});
    host.mouseReleased({x + 15, y + 17});
    EXPECT_EQ(dialog.getX(), x + 5);
    EXPECT_EQ(dialog.getY(), y + 7);
    dialog.close();
    EXPECT_TRUE(stage.isFocused());
}

TEST(Nodes, TransformProperties)
{
    auto outer = std::make_shared<Pane>(), inner = std::make_shared<Pane>();
    outer->getChildren().add(inner);
    int local = 0, whole = 0;
    inner->localToParentTransformProperty().addListener([&](const beans::Observable&) { ++local; });
    inner->localToSceneTransformProperty().addListener([&](const beans::Observable&) { ++whole; });
    outer->setTranslateX(5);
    EXPECT_EQ(local, 0);
    EXPECT_EQ(whole, 1);
    inner->setTranslateX(7);
    EXPECT_EQ(local, 1);
    EXPECT_EQ(whole, 2);
    EXPECT_EQ(inner->localToSceneTransformProperty().get().getTx(), 12);
    EXPECT_EQ(inner->localToParentTransformProperty().get().getTx(), 7);
}

TEST_F(SceneTest, EventsMadeByTheApplication)
{
    using cnaui::event::ActionEvent;
    const auto& child = b;
    const auto& pane = a;

    const ActionEvent action(child, pane.get());
    EXPECT_EQ(action.getSource(), child.get());
    EXPECT_EQ(action.getTarget(), pane.get());
    EXPECT_EQ(ActionEvent(nullptr, 5).getTarget(), nullptr);

    child->setOnKeyPressed([&](KeyEvent& e) { log += e.getText() + (e.isShiftDown() ? "+shift " : " ") + (e.getEventType() == KeyEvent::KEY_PRESSED ? "pressed " : "? "); });
    child->fireEvent(KeyEvent(KeyEvent::KEY_PRESSED, "", "a", KeyCode::A, true, false, false, false));
    const KeyEvent key(child, child, KeyEvent::KEY_RELEASED, "", "", KeyCode::ENTER, false, true, false, false);
    EXPECT_EQ(key.getSource(), child.get());
    EXPECT_TRUE(key.isControlDown());

    child->setOnMouseClicked([&](MouseEvent& e) {
        log += std::format("click {} at {},{} in {},{} {}{}", e.getClickCount(), e.getSceneX(), e.getSceneY(), e.getX(), e.getY(), e.isControlDown() ? "ctrl " : "", e.isSynthesized() ? "synthesized" : "");
    });
    child->fireEvent(MouseEvent(MouseEvent::MOUSE_CLICKED, 30, 25, 30, 25, MouseButton::PRIMARY, 2, false, true, false, false, true, false, false, true, false, true, nullptr));
    EXPECT_EQ(log, "a+shift pressed click 2 at 30,25 in 10,5 ctrl synthesized");
    const MouseEvent wide(child, child, MouseEvent::MOUSE_PRESSED, 0, 0, 0, 0, MouseButton::BACK, 1, false, false, false, false, false, false, false, true, false, false, true, true, nullptr);
    EXPECT_TRUE(wide.isBackButtonDown());
    EXPECT_TRUE(wide.isPopupTrigger());
}

TEST(Overloads, SmallOnes)
{
    layout::GridPane grid(5, 6);
    EXPECT_EQ(grid.getHgap(), 5);
    EXPECT_EQ(grid.getVgap(), 6);

    canvas::Canvas canvas(10, 10);
    auto& g = canvas.getGraphicsContext2D();
    g.translate(3, 4);
    transform::Affine affine;
    EXPECT_EQ(&g.getTransform(affine), &affine);
    EXPECT_EQ(affine.getTx(), 3);
    EXPECT_EQ(affine.getTy(), 4);
    g.setLineDashes(2, 3.5);
    EXPECT_EQ(g.getLineDashes(), (std::vector<double>{2, 3.5}));

    effect::FloatMap map(2, 2);
    map.setSamples(1, 1, 0.1F, 0.2F, 0.3F);
    EXPECT_FLOAT_EQ(map.getSample(1, 1, 2), 0.3F);
    EXPECT_FLOAT_EQ(map.getSample(1, 1, 3), 0);
}

class Robots : public cnaui::test::UiTest
{
};

TEST_F(Robots, MouseKeysAndPixels)
{
    using cnaui::scene::robot::Robot;
    auto field = std::make_shared<control::TextField>();
    field->relocate(10, 10);
    auto button = std::make_shared<control::Button>("Go");
    button->relocate(10, 60);
    auto square = std::make_shared<layout::Pane>();
    square->setStyle("-fx-background-color: red;");
    square->relocate(150, 10);
    square->setPrefSize(40, 40);
    auto pane = std::make_shared<layout::Pane>(field, button, square);
    pane->setStyle("-fx-background-color: white;");
    show(pane, 300, 120);
    frame();
    int fired = 0, scrolled = 0;
    button->setOnAction([&] { ++fired; });
    pane->setOnScroll([&](input::ScrollEvent& event) { scrolled += static_cast<int>(event.getDeltaY()); });

    Robot robot;
    const Point2D origin = scene->sceneToScreen({0, 0});
    robot.mouseMove(origin.getX() + 20, origin.getY() + 70);
    EXPECT_EQ(robot.getMousePosition(), Point2D(origin.getX() + 20, origin.getY() + 70));
    EXPECT_TRUE(button->isHover());
    robot.mouseClick(MouseButton::PRIMARY);
    EXPECT_EQ(fired, 1);
    robot.mouseMove(Point2D(origin.getX() + 20, origin.getY() + 20));
    robot.mousePress(MouseButton::PRIMARY);
    robot.mouseRelease(MouseButton::PRIMARY);
    EXPECT_TRUE(field->isFocused());
    robot.keyType(KeyCode::A);
    robot.keyPress(KeyCode::SHIFT);
    robot.keyType(KeyCode::B);
    robot.keyRelease(KeyCode::SHIFT);
    robot.keyType(KeyCode::DIGIT1);
    robot.keyType(KeyCode::SPACE);
    EXPECT_EQ(field->getText(), "aB1 ");
    robot.keyPress(KeyCode::CONTROL);
    robot.keyType(KeyCode::A); // selects all and writes nothing
    robot.keyRelease(KeyCode::CONTROL);
    EXPECT_EQ(field->getSelectedText(), "aB1 ");
    robot.keyType(KeyCode::BACK_SPACE);
    EXPECT_EQ(field->getText(), "");
    robot.mouseMove(origin.getX() + 250, origin.getY() + 100);
    robot.mouseWheel(2); // down
    EXPECT_EQ(scrolled, -80);

    frame();
    EXPECT_EQ(robot.getPixelColor(origin.getX() + 170, origin.getY() + 30), paint::Color::RED);
    EXPECT_EQ(robot.getPixelColor(origin.getX() + 250, origin.getY() + 100), paint::Color::WHITE);
    EXPECT_EQ(robot.getPixelColor(origin.getX() - 50, origin.getY() - 50), paint::Color::BLACK); // no window there
    const auto picture = robot.getScreenCapture(nullptr, origin.getX() + 140, origin.getY(), 20, 20);
    EXPECT_EQ(picture->getWidth(), 20);
    EXPECT_EQ(picture->getPixelReader()->getColor(5, 15), paint::Color::WHITE);
    EXPECT_EQ(picture->getPixelReader()->getColor(15, 15), paint::Color::RED);
    EXPECT_EQ(robot.getScreenCapture(picture, cnaui::geometry::Rectangle2D(origin.getX(), origin.getY(), 20, 20)), picture); // the same image again
}
