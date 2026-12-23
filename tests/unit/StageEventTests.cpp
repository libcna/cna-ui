// SPDX-License-Identifier: MIT
// The events of windows in their order, and what the windows tell meanwhile, next to JavaFX 21
// (~/deps/cnaui-javafx-probes/StageLab.java). Its output stands below.
#include "UiFixture.hpp"

#include <cmath>
#include <map>

#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/stage/PopupWindow.hpp"

using namespace cnaui::scene;
using cnaui::stage::Popup;
using cnaui::stage::Stage;
using cnaui::stage::Window;
using cnaui::stage::WindowEvent;

namespace
{
    const char* const JAVAFX = R"fx(
setScene: scene.window null->set primary.scene null->set
show: primary:filter-SHOWING primary.onShowing primary:SHOWING(showing true) primary:filter-SHOWN primary.onShown primary:SHOWN(showing true) primary.showing=true
show again: nothing
windows: 1 showing true owner null modality NONE style DECORATED title null resizable true iconified false maximized false fullscreen false top false opacity 1.0
close request, not consumed: primary:filter-CLOSE_REQUEST primary:CLOSE_REQUEST(showing true) primary:filter-HIDING primary.onHiding primary:HIDING(showing false) primary:filter-HIDDEN primary.onHidden primary:HIDDEN(showing false) primary.showing=false
still showing: false
close request, consumed: primary:filter-CLOSE_REQUEST primary.onCloseRequest primary:CLOSE_REQUEST(showing false)
hide: nothing
hide again: nothing
windows: 0
show after hide: primary:filter-SHOWING primary.onShowing primary:SHOWING(showing true) primary:filter-SHOWN primary.onShown primary:SHOWN(showing true) primary.showing=true
close: primary:filter-HIDING primary.onHiding primary:HIDING(showing false) primary:filter-HIDDEN primary.onHidden primary:HIDDEN(showing false) primary.showing=false
scene to null while hidden: scene.window set->null primary.scene set->null
show without a scene: primary:filter-SHOWING primary.onShowing primary:SHOWING(showing true) primary:filter-SHOWN primary.onShown primary:SHOWN(showing true) primary.showing=true
scene while showing: scene.window null->set primary.scene null->set
another scene: scene.window set->null primary.scene set->set
the first scene to another stage: scene.window null->set other.scene null->set | other:filter-SHOWING other.onShowing other:SHOWING(showing true) other:filter-SHOWN other.onShown other:SHOWN(showing true) other.showing=true | scene.window set->null other.scene set->null scene.window null->set primary.scene set->set | other has null other:filter-HIDING other.onHiding other:HIDING(showing false) other:filter-HIDDEN other.onHidden other:HIDDEN(showing false) other.showing=false
child with an owner: child.scene null->set child:filter-SHOWING child.onShowing child:SHOWING(showing true) child:filter-SHOWN child.onShown child:SHOWN(showing true) child.showing=true | windows 2 owner true
hide the owner: primary:filter-HIDING primary.onHiding primary:HIDING(showing false) primary:filter-HIDDEN primary.onHidden primary:HIDDEN(showing false) child:filter-HIDING child.onHiding child:HIDING(showing false) child:filter-HIDDEN child.onHidden child:HIDDEN(showing false) child.showing=false primary.showing=false
child showing: false windows 0
show the owner again: primary:filter-SHOWING primary.onShowing primary:SHOWING(showing true) primary:filter-SHOWN primary.onShown primary:SHOWN(showing true) primary.showing=true
child showing: false
initOwner after show: child:filter-SHOWING child.onShowing child:SHOWING(showing true) child:filter-SHOWN child.onShown child:SHOWN(showing true) child.showing=true !IllegalStateException
initModality after show: !IllegalStateException
initStyle after show: !IllegalStateException
hide child, init: child:filter-HIDING child.onHiding child:HIDING(showing false) child:filter-HIDDEN child.onHidden child:HIDDEN(showing false) child.showing=false !IllegalStateException
showAndWait from start(): returned showing false
showAndWait of a showing stage: !IllegalStateException
showAndWait of the primary: !IllegalStateException
popup: popup:filter-SHOWING popup.onShowing popup:SHOWING(showing true) popup:filter-SHOWN popup.onShown popup:SHOWN(showing true) popup.showing=true | windows 2 owner true autoHide false hideOnEscape true autoFix true consume true
popup show again: nothing
hide the owner of a popup: primary:filter-HIDING primary.onHiding primary:HIDING(showing false) primary:filter-HIDDEN primary.onHidden primary:HIDDEN(showing false) popup:filter-HIDING popup.onHiding popup:HIDING(showing false) popup:filter-HIDDEN popup.onHidden popup:HIDDEN(showing false) popup.showing=false primary.showing=false
popup showing: false
popup without a showing owner: nothing
implicit exit: false
)fx";

    /// The line of a step; @p which counts the steps of that name, from 0.
    std::string javafx(const std::string& name, int which)
    {
        const std::string all = JAVAFX;
        auto at = all.find("\n" + name + ": ");
        for (; which > 0 && at != std::string::npos; --which)
            at = all.find("\n" + name + ": ", at + 1);
        if (at == std::string::npos)
            return "(JavaFX has no line " + name + ")";
        const auto from = at + name.size() + 3;
        return all.substr(from, all.find('\n', from) - from);
    }
}

class StagesLikeJavaFX : public cnaui::test::UiTest
{
protected:
    std::shared_ptr<std::string> shared = std::make_shared<std::string>();
    std::string& log = *shared;
    std::vector<cnaui::util::Subscription> kept;
    std::map<std::string, int> seen;
    std::map<std::string, std::string> known;
    void TearDown() override
    {
        for (auto& subscription : kept)
            subscription.unsubscribe();
        kept.clear();
        UiTest::TearDown();
    }
    void watch(const std::string& tag, Window& w)
    {
        const auto out = shared;
        const auto kind = [](const WindowEvent& e) {
            std::string name(e.getEventType().getName());
            return name.starts_with("WINDOW_") ? name.substr(7) : name;
        };
        kept.push_back(w.showingProperty().subscribe([out, tag](const bool&, const bool& now) { *out += tag + ".showing=" + (now ? "true" : "false") + " "; }));
        kept.push_back(w.addEventHandler(WindowEvent::ANY, [out, tag, kind, &w](WindowEvent& e) { *out += tag + ":" + kind(e) + "(showing " + (w.isShowing() ? "true" : "false") + ") "; }));
        kept.push_back(w.addEventFilter(WindowEvent::ANY, [out, tag, kind](WindowEvent& e) { *out += tag + ":filter-" + kind(e) + " "; }));
        w.setOnShowing([out, tag](WindowEvent&) { *out += tag + ".onShowing "; });
        w.setOnShown([out, tag](WindowEvent&) { *out += tag + ".onShown "; });
        w.setOnHiding([out, tag](WindowEvent&) { *out += tag + ".onHiding "; });
        w.setOnHidden([out, tag](WindowEvent&) { *out += tag + ".onHidden "; });
        kept.push_back(w.sceneProperty().subscribe([out, tag](const std::shared_ptr<Scene>& a, const std::shared_ptr<Scene>& b) {
            *out += tag + ".scene " + (a ? "set" : "null") + "->" + (b ? "set" : "null") + " ";
        }));
    }
    void step(const std::string& name, const std::function<void()>& action)
    {
        log.clear();
        try
        {
            action();
        }
        catch (const std::exception&)
        {
            log += "!IllegalStateException ";
        }
        while (!log.empty() && log.back() == ' ')
            log.pop_back();
        const std::string ours = log.empty() ? "nothing" : log, expected = javafx(name, seen[name]++);
        if (const auto different = known.find(name); different != known.end())
            EXPECT_EQ(ours, different->second) << name << ", where JavaFX has: " << expected;
        else
            EXPECT_EQ(ours, expected) << name;
    }
};

TEST_F(StagesLikeJavaFX, AWindowThatWasNeverShownHasNoPlace)
{
    show(std::make_shared<layout::StackPane>(), 400, 300);
    Stage other;
    EXPECT_TRUE(std::isnan(other.getX()));
    EXPECT_TRUE(std::isnan(other.getY()));
    EXPECT_TRUE(std::isnan(other.getWidth()));
    EXPECT_TRUE(std::isnan(other.getHeight()));
    other.setScene(std::make_shared<Scene>(std::make_shared<layout::StackPane>(), 120, 60));
    EXPECT_TRUE(std::isnan(other.getWidth()));
    other.show();
    EXPECT_FALSE(std::isnan(other.getX()));
    EXPECT_FALSE(std::isnan(other.getY()));
    EXPECT_GE(other.getWidth(), 120);
    EXPECT_GE(other.getHeight(), 60);
    const double x = other.getX(), y = other.getY();
    other.hide();
    EXPECT_EQ(other.getX(), x); // it keeps where it was
    EXPECT_EQ(other.getY(), y);
    // A place that the program gave is kept, also the corner of the screen.
    Stage corner;
    corner.setScene(std::make_shared<Scene>(std::make_shared<layout::StackPane>(), 120, 60));
    corner.setX(0);
    corner.setY(0);
    corner.show();
    EXPECT_EQ(corner.getX(), 0);
    EXPECT_EQ(corner.getY(), 0);
    Popup popup;
    EXPECT_TRUE(std::isnan(popup.getX()));
    EXPECT_TRUE(std::isnan(popup.getWidth()));
}

TEST_F(StagesLikeJavaFX, EventsInTheirOrder)
{
    Stage& primary = stage;
    const auto out = shared;
    watch("primary", primary);
    auto first = std::make_shared<Scene>(std::make_shared<layout::StackPane>(std::make_shared<control::Button>("x")), 200, 100);
    kept.push_back(first->windowProperty().subscribe([out](Window* const& a, Window* const& b) { *out += std::string("scene.window ") + (a != nullptr ? "set" : "null") + "->" + (b != nullptr ? "set" : "null") + " "; }));
    const int before = Window::getWindows().size();
    step("setScene", [&] { primary.setScene(first); });
    step("show", [&] { primary.show(); });
    step("show again", [&] { primary.show(); });
    EXPECT_EQ(Window::getWindows().size(), before + 1);
    step("close request, not consumed", [&] {
        WindowEvent request(primary, WindowEvent::WINDOW_CLOSE_REQUEST);
        primary.fireEvent(request);
    });
    EXPECT_FALSE(primary.isShowing());
    step("close request, consumed", [&] {
        primary.setOnCloseRequest([out](WindowEvent& e) {
            *out += "primary.onCloseRequest ";
            e.consume();
        });
        WindowEvent request(primary, WindowEvent::WINDOW_CLOSE_REQUEST);
        primary.fireEvent(request);
    });
    step("hide", [&] { primary.hide(); });
    step("hide again", [&] { primary.hide(); });
    EXPECT_EQ(Window::getWindows().size(), before);
    step("show after hide", [&] { primary.show(); });
    step("close", [&] { primary.close(); });
    step("scene to null while hidden", [&] { primary.setScene(nullptr); });
    step("show without a scene", [&] { primary.show(); });
    step("scene while showing", [&] { primary.setScene(first); });
    step("another scene", [&] { primary.setScene(std::make_shared<Scene>(std::make_shared<layout::StackPane>(), 50, 50)); });
    step("the first scene to another stage", [&] {
        Stage other;
        watch("other", other);
        other.setScene(first);
        log += "| ";
        other.show();
        log += "| ";
        primary.setScene(first);
        log += std::string("| other has ") + (other.getScene() ? "a scene" : "null") + " ";
        other.hide();
    });

    Stage child;
    watch("child", child);
    step("child with an owner", [&] {
        child.initOwner(&primary);
        child.setScene(std::make_shared<Scene>(std::make_shared<layout::StackPane>(), 80, 40));
        child.show();
        log += "| windows " + std::to_string(Window::getWindows().size() - before) + " owner " + (child.getOwner() == &primary ? "true" : "false");
    });
    step("hide the owner", [&] { primary.hide(); });
    EXPECT_FALSE(child.isShowing());
    step("show the owner again", [&] { primary.show(); });
    EXPECT_FALSE(child.isShowing());
    step("initOwner after show", [&] {
        child.show();
        child.initOwner(nullptr);
    });
    step("initModality after show", [&] { child.initModality(cnaui::stage::Modality::WINDOW_MODAL); });
    step("initStyle after show", [&] { child.initStyle(cnaui::stage::StageStyle::UTILITY); });
    child.hide();
    Popup popup;
    watch("popup", popup);
    step("popup", [&] {
        popup.getContent().add(std::make_shared<control::Button>("p"));
        popup.show(primary);
        log += "| windows " + std::to_string(Window::getWindows().size() - before) + " owner " + (popup.getOwnerWindow() == &primary ? "true" : "false") + " autoHide " +
               (popup.isAutoHide() ? "true" : "false") + " hideOnEscape " + (popup.isHideOnEscape() ? "true" : "false") + " autoFix " + (popup.isAutoFix() ? "true" : "false") + " consume " +
               (popup.getConsumeAutoHidingEvents() ? "true" : "false");
    });
    step("popup show again", [&] { popup.show(primary); });
    step("hide the owner of a popup", [&] { primary.hide(); });
    EXPECT_FALSE(popup.isShowing());
    step("popup without a showing owner", [&] { popup.show(primary); });
}
