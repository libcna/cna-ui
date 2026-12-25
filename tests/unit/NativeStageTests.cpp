// SPDX-License-Identifier: MIT
// Stages with native windows of their own, on a platform that only remembers what it was asked for.
#include <format>

#include <gtest/gtest.h>

#include "CNAUI/detail/UiHost.hpp"
#include "CNAUI/detail/UiThread.hpp"
#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/input/Clipboard.hpp"
#include "CNAUI/scene/input/DragEvent.hpp"
#include "CNAUI/scene/image/WritableImage.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/stage/Popup.hpp"
#include "CNAUI/stage/Screen.hpp"
#include "CNAUI/stage/Stage.hpp"

using namespace cnaui;
using geometry::Bounds;
using geometry::Point2D;
using scene::input::MouseEvent;
using stage::Modality;
using stage::Stage;
using stage::StageStyle;

namespace
{
    class Desk;

    /// A window on a desktop that exists in memory only.
    class DeskWindow : public detail::HostPlatform
    {
    public:
        explicit DeskWindow(Desk& desk) : desk_(desk) {}
        void setTitle(const std::string& text) override { title = text; }
        void setContentSize(double width, double height) override { host().resize(width, height); }
        void setDecorated(bool value) override { decorated = value; }
        bool setPosition(double x, double y) override
        {
            place = Point2D(x, y);
            ++moves;
            return true;
        }
        [[nodiscard]] std::optional<Point2D> position() const override { return place; }
        [[nodiscard]] std::optional<Bounds> monitorBounds() const override { return Bounds(0, 0, 1920, 1080); }
        void toFront() override { ++raised; }
        [[nodiscard]] std::vector<Monitor> monitors() const override { return screens; }
        [[nodiscard]] bool showsOverhangs() const override { return overhangs; }
        void setAlwaysOnTop(bool value) override { onTop = value; }
        void setIcon(int width, int height, const std::vector<detail::Pixel>& pixels) override { icon = std::format("{}x{} {}", width, height, pixels.size()); }
        void setOpacity(double value) override { opacity = value; }
        void setIconified(bool value) override
        {
            iconified = value;
            ++iconifications;
        }
        void setSizeLimits(double minWidth, double minHeight, double maxWidth, double maxHeight) override { limits = std::format("{} {} {} {}", minWidth, minHeight, maxWidth, maxHeight); }
        [[nodiscard]] std::unique_ptr<detail::NativeWindow> openWindow(const detail::NativeWindowRequest& request) override;
        [[nodiscard]] virtual detail::UiHost& host() = 0;

        std::string title;
        bool decorated = true;
        Point2D place{640, 300}; ///< where the window system puts a window that was not placed
        int moves = 0, raised = 0, iconifications = 0;
        bool onTop = false, iconified = false, overhangs = false;
        double opacity = 1;
        std::string limits, icon;
        std::vector<Monitor> screens;

    protected:
        Desk& desk_;
    };

    class Desk
    {
    public:
        class Primary final : public DeskWindow
        {
        public:
            using DeskWindow::DeskWindow;
            [[nodiscard]] detail::UiHost& host() override { return ui; }
            detail::UiHost ui{*this};
        };
        class Further final : public detail::NativeWindow, public DeskWindow
        {
        public:
            Further(Desk& desk, detail::NativeWindowRequest asked) : DeskWindow(desk), request(std::move(asked))
            {
                decorated = request.decorated;
                desk_.open.push_back(this);
            }
            ~Further() override { std::erase(desk_.open, this); }
            [[nodiscard]] detail::UiHost& host() override { return ui; }
            void show() override { shown = true; }
            void close() override { shown = false; }
            detail::NativeWindowRequest request;
            detail::UiHost ui{*this};
            bool shown = false;
        };
        Primary primary{*this};
        std::vector<Further*> open;
    };

    std::unique_ptr<detail::NativeWindow> DeskWindow::openWindow(const detail::NativeWindowRequest& request) { return std::make_unique<Desk::Further>(desk_, request); }

    class NativeStages : public ::testing::Test
    {
    protected:
        NativeStages()
        {
            detail::UiThread::instance().attach();
            primary.makePrimary(desk.primary.ui);
        }
        ~NativeStages() override
        {
            primary.setScene(nullptr);
            detail::UiThread::instance().detach();
        }
        static std::shared_ptr<scene::Scene> content(double width, double height, std::shared_ptr<scene::layout::Pane> root = std::make_shared<scene::layout::Pane>())
        {
            return std::make_shared<scene::Scene>(std::move(root), width, height);
        }
        void showPrimary(double width = 336, double height = 168)
        {
            primary.setScene(content(width, height));
            primary.show();
            desk.primary.ui.setFocused(true);
            frame();
        }
        void frame()
        {
            now += std::chrono::milliseconds(16);
            detail::UiThread::instance().pump(now);
            desk.primary.ui.pulse();
            (void)desk.primary.ui.frame();
            for (auto* window : std::vector<Desk::Further*>(desk.open))
            {
                window->ui.pulse();
                (void)window->ui.frame();
            }
        }
        Desk desk;
        Stage primary;
        detail::UiThread::Clock::time_point now = detail::UiThread::Clock::now();
    };
}

TEST_F(NativeStages, SecondStageHasAWindowOfItsOwn)
{
    primary.initStyle(StageStyle::UNDECORATED);
    showPrimary();
    EXPECT_FALSE(desk.primary.decorated);

    Stage dialog(StageStyle::UNDECORATED);
    dialog.initOwner(&primary);
    dialog.initModality(Modality::APPLICATION_MODAL);
    dialog.setTitle("Create");
    dialog.setScene(content(448, 366)); // larger than its owner
    dialog.show();
    ASSERT_EQ(desk.open.size(), 1U);
    auto* window = desk.open.front();
    EXPECT_EQ(dialog.host(), &window->ui);
    EXPECT_TRUE(window->shown);
    EXPECT_FALSE(window->decorated);
    EXPECT_TRUE(window->request.modal);
    EXPECT_EQ(window->request.owner, &desk.primary.ui);
    EXPECT_EQ(window->title, "Create");
    EXPECT_EQ(dialog.getWidth(), 448);
    EXPECT_EQ(dialog.getHeight(), 366);
    EXPECT_EQ(window->ui.width(), 448);
    // In the middle of the monitor and a third from its top, like JavaFX.
    EXPECT_EQ(dialog.getX(), (1920 - 448) / 2);
    EXPECT_EQ(dialog.getY(), (1080 - 366) / 3);
    EXPECT_EQ(window->place, Point2D(736, 238));

    dialog.hide();
    EXPECT_FALSE(dialog.isShowing());
    EXPECT_FALSE(window->shown);
    frame();
    EXPECT_TRUE(desk.open.empty()); // the window itself goes a little later
}

TEST_F(NativeStages, PlacesAreThoseOfTheDesktop)
{
    primary.setX(100);
    primary.setY(50);
    showPrimary(300, 200);
    EXPECT_EQ(desk.primary.place, Point2D(100, 50));
    EXPECT_EQ(stage::Screen::getPrimary().getBounds().getWidth(), 1920);

    auto root = std::static_pointer_cast<scene::layout::Pane>(primary.getScene()->getRoot());
    auto button = std::make_shared<scene::control::Button>("b");
    button->relocate(20, 30);
    root->getChildren().add(button);
    frame();
    EXPECT_EQ(button->localToScreen(0, 0), Point2D(120, 80));
    std::string log;
    button->setOnMousePressed([&](MouseEvent& e) { log += std::format("{},{} on screen {},{}", e.getSceneX(), e.getSceneY(), e.getScreenX(), e.getScreenY()); });
    desk.primary.ui.mousePressed({25, 35});
    desk.primary.ui.mouseReleased({25, 35});
    EXPECT_EQ(log, "25,35 on screen 125,85");

    // A popup stays where it is in its window when the window moves.
    stage::Popup popup;
    popup.getContent().add(std::make_shared<scene::layout::Pane>());
    popup.show(*button, 130, 90);
    EXPECT_EQ(popup.getX(), 130);
    desk.primary.ui.nativeMoved({400, 300}); // the user has dragged the native window
    EXPECT_EQ(primary.getX(), 400);
    EXPECT_EQ(primary.getY(), 300);
    EXPECT_EQ(popup.getX(), 430);
    EXPECT_EQ(popup.getY(), 340);
    EXPECT_EQ(button->localToScreen(0, 0), Point2D(420, 330));
    const int before = desk.primary.moves;
    primary.setX(410); // the application moves it
    EXPECT_EQ(desk.primary.moves, before + 1);
    EXPECT_EQ(desk.primary.place, Point2D(410, 300));
    EXPECT_EQ(popup.getX(), 440);
}

TEST_F(NativeStages, TitleBarOfTheApplicationMovesTheWindow)
{
    showPrimary(300, 200);
    auto root = std::static_pointer_cast<scene::layout::Pane>(primary.getScene()->getRoot());
    root->resize(300, 200);
    Point2D grip;
    root->setOnMousePressed([&](MouseEvent& e) { grip = {primary.getX() - e.getScreenX(), primary.getY() - e.getScreenY()}; });
    root->setOnMouseDragged([&](MouseEvent& e) {
        primary.setX(e.getScreenX() + grip.getX());
        primary.setY(e.getScreenY() + grip.getY());
    });
    auto& ui = desk.primary.ui;
    const Point2D start = primary.getX() == 0 ? Point2D(640, 300) : Point2D(primary.getX(), primary.getY());
    ui.mousePressed({10, 10});
    // The pointer goes 30 to the right and 20 down on the desktop; the window follows, so in the window it
    // is at the same place again afterwards.
    ui.mouseMoved({40, 30});
    EXPECT_EQ(primary.getX(), start.getX() + 30);
    EXPECT_EQ(primary.getY(), start.getY() + 20);
    ui.mouseMoved({10, 10});
    EXPECT_EQ(primary.getX(), start.getX() + 30); // no jump back
    EXPECT_EQ(primary.getY(), start.getY() + 20);
    ui.mouseReleased({10, 10});
    EXPECT_EQ(desk.primary.place, Point2D(start.getX() + 30, start.getY() + 20));
}

TEST_F(NativeStages, ModalStageKeepsInputFromOtherWindows)
{
    showPrimary(300, 200);
    auto root = std::static_pointer_cast<scene::layout::Pane>(primary.getScene()->getRoot());
    root->resize(300, 200);
    int presses = 0;
    root->setOnMousePressed([&](MouseEvent&) { ++presses; });
    auto& ui = desk.primary.ui;
    ui.mousePressed({10, 10});
    ui.mouseReleased({10, 10});
    EXPECT_EQ(presses, 1);

    Stage dialog;
    dialog.initOwner(&primary);
    dialog.initModality(Modality::WINDOW_MODAL);
    dialog.setScene(content(200, 100));
    dialog.show();
    ASSERT_EQ(desk.open.size(), 1U);
    EXPECT_EQ(ui.blocker(), &desk.open.front()->ui);
    EXPECT_EQ(desk.open.front()->ui.blocker(), nullptr);
    ui.mousePressed({10, 10});
    ui.mouseReleased({10, 10});
    EXPECT_EQ(presses, 1);
    EXPECT_EQ(desk.open.front()->raised, 1); // the click shows where the answer is expected
    EXPECT_FALSE(ui.closeRequested());
    EXPECT_TRUE(primary.isShowing());

    // A stage of the modal one can be used.
    Stage inner;
    inner.initOwner(&dialog);
    inner.setScene(content(100, 50));
    inner.show();
    ASSERT_EQ(desk.open.size(), 2U);
    EXPECT_EQ(desk.open.back()->ui.blocker(), nullptr);
    inner.hide();

    dialog.hide();
    EXPECT_EQ(ui.blocker(), nullptr);
    ui.mousePressed({10, 10});
    ui.mouseReleased({10, 10});
    EXPECT_EQ(presses, 2);
}

TEST_F(NativeStages, CloseButtonOfTheWindowSystem)
{
    showPrimary();
    Stage other;
    other.setScene(content(200, 100));
    other.show();
    ASSERT_EQ(desk.open.size(), 1U);
    bool refuse = true;
    other.setOnCloseRequest([&](stage::WindowEvent& e) {
        if (refuse)
            e.consume();
    });
    EXPECT_FALSE(desk.open.front()->ui.closeRequested());
    EXPECT_TRUE(other.isShowing());
    refuse = false;
    EXPECT_TRUE(desk.open.front()->ui.closeRequested());
    EXPECT_FALSE(other.isShowing());
    other.show(); // a stage can be shown again
    EXPECT_TRUE(other.isShowing());
    EXPECT_TRUE(desk.open.back()->shown);
}

TEST_F(NativeStages, MaximizedStageFillsTheMonitor)
{
    primary.setX(100);
    primary.setY(50);
    showPrimary(300, 200);
    primary.setMaximized(true);
    EXPECT_EQ(desk.primary.place, Point2D(0, 0));
    EXPECT_EQ(primary.getWidth(), 1920);
    EXPECT_EQ(primary.getHeight(), 1080);
    EXPECT_EQ(desk.primary.ui.width(), 1920);
    primary.setMaximized(false);
    EXPECT_EQ(desk.primary.place, Point2D(100, 50));
    EXPECT_EQ(primary.getWidth(), 300);
    EXPECT_EQ(primary.getHeight(), 200);
}

TEST_F(NativeStages, PanelsOfTheDesktopStayFree)
{
    // A panel of 32 at the top of the monitor, as under GNOME.
    desk.primary.screens = {{Bounds(0, 0, 1920, 1080), 1, Bounds(0, 32, 1920, 1048)}};
    showPrimary(300, 200);
    EXPECT_EQ(cnaui::stage::Screen::getPrimary().getBounds(), Bounds(0, 0, 1920, 1080));
    EXPECT_EQ(cnaui::stage::Screen::getPrimary().getVisualBounds(), Bounds(0, 32, 1920, 1048));
    primary.setMaximized(true);
    EXPECT_EQ(desk.primary.place, Point2D(0, 32));
    EXPECT_EQ(primary.getWidth(), 1920);
    EXPECT_EQ(primary.getHeight(), 1048);
}

TEST_F(NativeStages, PropertiesOfTheNativeWindow)
{
    primary.setMinWidth(200);
    primary.setMinHeight(100);
    primary.setAlwaysOnTop(true);
    primary.setOpacity(0.5);
    showPrimary(300, 200);
    auto& window = desk.primary;
    EXPECT_EQ(window.limits, "200 100 0 0"); // 0: no limit
    EXPECT_TRUE(window.onTop);
    EXPECT_EQ(window.opacity, 0.5);
    primary.setMaxWidth(800);
    EXPECT_EQ(window.limits, "200 100 800 0");
    primary.setAlwaysOnTop(false);
    EXPECT_FALSE(window.onTop);
    primary.setOpacity(1);
    EXPECT_EQ(window.opacity, 1);

    primary.getIcons().addAll(std::make_shared<scene::image::WritableImage>(16, 16), std::make_shared<scene::image::WritableImage>(48, 48));
    EXPECT_EQ(window.icon, "48x48 2304"); // the largest one
    primary.getIcons().clear();
    EXPECT_EQ(window.icon, "0x0 0");

    primary.setIconified(true);
    EXPECT_TRUE(window.iconified);
    EXPECT_EQ(window.iconifications, 1);
    // The user brings the window back: the stage follows, and the window is not told what it knows.
    window.ui.nativeIconified(false);
    EXPECT_FALSE(primary.isIconified());
    EXPECT_EQ(window.iconifications, 1);
}

TEST_F(NativeStages, PopupBeyondItsWindow)
{
    primary.setX(100);
    primary.setY(50);
    showPrimary(200, 100);
    auto& ui = desk.primary.ui;
    auto root = std::static_pointer_cast<scene::layout::Pane>(primary.getScene()->getRoot());
    auto anchor = std::make_shared<scene::layout::Pane>();
    root->getChildren().add(anchor);
    const auto open = [&](stage::Popup& popup, int& presses) {
        auto content = std::make_shared<scene::layout::Pane>();
        content->setPrefSize(120, 80);
        content->setStyle("-fx-background-color: red;");
        content->setOnMousePressed([&presses](MouseEvent&) { ++presses; });
        popup.getContent().add(content);
        popup.show(*anchor, 250, 120); // at 150, 70 of the window, which has 200 x 100
    };

    // A platform with one window keeps the popup inside.
    stage::Popup inside;
    int none = 0;
    open(inside, none);
    EXPECT_EQ(inside.getX(), 180);
    EXPECT_EQ(inside.getY(), 70);
    frame();
    EXPECT_TRUE(ui.overhangs().empty());
    inside.hide();

    desk.primary.overhangs = true;
    stage::Popup popup;
    int presses = 0;
    open(popup, presses);
    EXPECT_EQ(popup.getX(), 250);
    EXPECT_EQ(popup.getY(), 120);
    frame();
    ASSERT_EQ(ui.overhangs().size(), 1U);
    const auto& overhang = ui.overhangs().front();
    EXPECT_EQ(overhang.window, &popup);
    EXPECT_EQ(overhang.bounds, Bounds(150, 70, 120, 80));
    EXPECT_FALSE(overhang.picture.batches.empty());
    // The pointer is over the part outside of the window of the stage.
    ui.mouseMoved({260, 140});
    ui.mousePressed({260, 140});
    ui.mouseReleased({260, 140});
    EXPECT_EQ(presses, 1);
    popup.hide();
    frame();
    EXPECT_TRUE(ui.overhangs().empty());
}

TEST_F(NativeStages, MonitorsAreScreens)
{
    showPrimary();
    EXPECT_EQ(stage::Screen::getScreens().size(), 1); // the platform tells only where its window is
    desk.primary.screens = {{Bounds(0, 0, 1920, 1080), 1}, {Bounds(1920, 0, 2560, 1440), 1.5}};
    ASSERT_EQ(stage::Screen::getScreens().size(), 2);
    EXPECT_EQ(stage::Screen::getPrimary().getBounds().getWidth(), 1920);
    const auto second = stage::Screen::getScreens().get(1);
    EXPECT_EQ(second.getBounds().getMinX(), 1920);
    EXPECT_EQ(second.getDpi(), 144);
    EXPECT_EQ(stage::Screen::getScreensForRectangle(1900, 10, 100, 100).size(), 2U);
    EXPECT_EQ(stage::Screen::getScreensForRectangle(2000, 10, 100, 100), std::vector{second});
    EXPECT_TRUE(stage::Screen::getScreensForRectangle(-500, 0, 100, 100).empty());
}

TEST_F(NativeStages, DragFromOneWindowToAnother)
{
    using namespace scene::input;
    primary.setX(100);
    primary.setY(50);
    showPrimary(300, 200);
    auto root = std::static_pointer_cast<scene::layout::Pane>(primary.getScene()->getRoot());
    auto source = std::make_shared<scene::layout::Pane>();
    source->setPrefSize(40, 40);
    source->setStyle("-fx-background-color: red;");
    root->getChildren().add(source);
    frame();
    source->setOnDragDetected([&](MouseEvent& e) {
        source->startDragAndDrop(TransferMode::COPY_OR_MOVE).setContent(ClipboardContent().putString("hello"));
        e.consume();
    });
    std::string log;
    source->setOnDragDone([&](DragEvent& e) { log += std::string(" done ") + (e.getTransferMode() ? std::string(e.getTransferMode()->name()) : "nothing"); });

    Stage other;
    auto target = std::make_shared<scene::layout::Pane>();
    other.setScene(content(200, 100, target));
    other.setX(500);
    other.setY(50);
    other.show();
    ASSERT_EQ(desk.open.size(), 1U);
    frame();
    target->setOnDragOver([&](DragEvent& e) {
        if (e.getDragboard().hasString())
            e.acceptTransferModes(TransferMode::COPY);
        log += std::format("over {},{}", e.getX(), e.getY());
    });
    target->setOnDragDropped([&](DragEvent& e) {
        log += " dropped " + e.getDragboard().getString();
        e.setDropCompleted(true);
    });

    auto& ui = desk.primary.ui;
    ui.mouseMoved({10, 10});
    ui.mousePressed({10, 10});
    ui.mouseMoved({30, 10});
    ui.mouseMoved({60, 12});
    // On the desktop the pointer is now at 530, 70: 30, 20 of the other window. The mouse still belongs to the
    // window that the button was pressed in.
    ui.mouseMoved({430, 20});
    ui.mouseReleased({430, 20});
    EXPECT_EQ(log, "over 30,20 dropped hello done COPY");
}

// JavaFX 21, tools/javafx-probes/TwoModalsLab.java (twomodals-fx.txt): of two modal stages of one owner the later takes
// the input and the earlier waits; a stage shown after a modal one is not blocked by it. CNAUI let both modal stages
// block each other, which froze a DirectoryChooser with its "New Folder" question.
TEST_F(NativeStages, TheLaterOfTwoModalStagesTakesTheInputLikeJavaFX)
{
    showPrimary(300, 200);
    Stage first, second;
    for (Stage* each : {&first, &second})
    {
        each->initOwner(&primary);
        each->initModality(Modality::APPLICATION_MODAL);
        each->setScene(content(200, 100));
    }
    first.show();
    second.show();
    ASSERT_EQ(desk.open.size(), 2U);
    auto &firstUi = desk.open[0]->ui, &secondUi = desk.open[1]->ui;
    EXPECT_EQ(firstUi.blocker(), &secondUi);
    EXPECT_EQ(secondUi.blocker(), nullptr);
    EXPECT_NE(desk.primary.ui.blocker(), nullptr);
    second.hide();
    EXPECT_EQ(firstUi.blocker(), nullptr);
    first.hide();
    EXPECT_EQ(desk.primary.ui.blocker(), nullptr);

    Stage modal, plain;
    modal.initOwner(&primary);
    modal.initModality(Modality::APPLICATION_MODAL);
    modal.setScene(content(200, 100));
    modal.show();
    auto& modalUi = desk.open.back()->ui;
    plain.setScene(content(200, 100));
    plain.show();
    auto& plainUi = desk.open.back()->ui;
    EXPECT_EQ(modalUi.blocker(), nullptr);
    EXPECT_EQ(plainUi.blocker(), nullptr); // shown after the modal one
    EXPECT_EQ(desk.primary.ui.blocker(), &modalUi);
}

// JavaFX 21, tools/javafx-probes/StagePlaceLab.java (stageplace-fx.txt): a stage that the application has not placed
// is put in the middle of the screen across and a third of the free height down, the primary stage too.
TEST_F(NativeStages, StagesNotPlacedAreCenteredLikeJavaFX)
{
    showPrimary(300, 200);
    EXPECT_EQ(primary.getX(), 810); // round((1920 - 300) / 2)
    EXPECT_EQ(primary.getY(), 293); // round((1080 - 200) / 3)
    EXPECT_EQ(desk.primary.place, Point2D(810, 293));
    Stage other;
    other.setScene(content(777, 501));
    other.show();
    EXPECT_EQ(other.getX(), 572); // round(571.5)
    EXPECT_EQ(other.getY(), 193); // round(193)
}

// JavaFX 21, StagePlaceLab: a stage without a scene and without a size of its own is 320 x 200; one with a size keeps it.
TEST_F(NativeStages, StagesWithoutASceneLikeJavaFX)
{
    primary.show();
    frame();
    EXPECT_EQ(primary.getWidth(), 320);
    EXPECT_EQ(primary.getHeight(), 200);
    Stage sized;
    sized.setWidth(250);
    sized.setHeight(150);
    sized.show();
    EXPECT_EQ(sized.getWidth(), 250);
    EXPECT_EQ(sized.getHeight(), 150);
    Stage other;
    other.show();
    EXPECT_EQ(other.getWidth(), 320);
    EXPECT_EQ(other.getHeight(), 200);
}

// JavaFX 21, NodeSizes of Learn JavaFX 17 (Listing 6-6): right after show() and after sizeToScene() the nodes have their
// sizes; CNAUI laid them out at the next pulse only.
TEST_F(NativeStages, NodesHaveTheirSizesAfterShowLikeJavaFX)
{
    auto button = std::make_shared<scene::control::Button>("Hello JavaFX!");
    primary.setScene(std::make_shared<scene::Scene>(std::make_shared<scene::layout::HBox>(button)));
    primary.show();
    EXPECT_EQ(button->getWidth(), 105); // prefWidth(-1) 104.1376953125
    EXPECT_EQ(button->getHeight(), 24);
    button->setWrapText(true);
    button->setPrefWidth(80);
    primary.sizeToScene();
    EXPECT_EQ(button->getWidth(), 80);
    EXPECT_EQ(button->getHeight(), 40);
}

// JavaFX 21 (tools/javafx-probes/SizeToSceneLab, the book's TextCentering): sizeToScene() keeps the size a scene was
// made with and follows the root only where none was given.
TEST_F(NativeStages, SizeToSceneKeepsTheSizeOfTheSceneLikeJavaFX)
{
    const std::pair<double, double> made[] = {{200, 50}, {200, -1}, {-1, -1}};
    const std::pair<double, double> expected[] = {{200, 50}, {200, 40}, {100, 40}};
    primary.setScene(std::make_shared<scene::Scene>(std::make_shared<scene::Group>()));
    primary.show();
    for (std::size_t i = 0; i < std::size(made); ++i)
    {
        auto scene = std::make_shared<scene::Scene>(std::make_shared<scene::Group>(std::make_shared<scene::shape::Rectangle>(100, 40)), made[i].first, made[i].second);
        Stage window; // a new one each time, as in the lab
        window.setScene(scene);
        window.show();
        EXPECT_EQ(scene->getWidth(), expected[i].first) << i;
        EXPECT_EQ(scene->getHeight(), expected[i].second) << i;
        window.sizeToScene();
        EXPECT_EQ(scene->getWidth(), expected[i].first) << i;
        EXPECT_EQ(scene->getHeight(), expected[i].second) << i;
    }
}
