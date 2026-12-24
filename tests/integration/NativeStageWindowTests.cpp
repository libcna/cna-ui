// SPDX-License-Identifier: MIT
// A standalone application whose stages have native windows, with CNA's real platform. What the windows are
// like is asked of SDL, where the build has it.
#include <gtest/gtest.h>

#include <cstdio>
#include <functional>
#include <vector>

#include "CNAUI/application/Application.hpp"
#include "CNAUI/application/Platform.hpp"
#include "CNAUI/detail/UiHost.hpp"
#include "CNAUI/scene/control/ComboBox.hpp"
#include "CNAUI/scene/control/TextField.hpp"
#include "CNAUI/scene/layout/VBox.hpp"

#if defined(CNAUI_TEST_HAS_SDL3)
#include <SDL3/SDL.h>
#endif

using namespace cnaui;
using stage::Modality;
using stage::Stage;
using stage::StageStyle;

namespace
{
    struct Seen
    {
        int windows = -1, afterClosing = -1;
        bool primaryFound = false, primaryFrameless = false, dialogFrameless = false, dialogBelongsToPrimary = false, ownHost = false, hostGone = false;
        int dialogWidth = 0, dialogHeight = 0, primaryWidth = 0;
        int primaryX = -1, primaryY = -1;
        bool placesKnown = false;
        double stageX = -1;
        std::string typed;
        bool blocked = false, focusedField = false;
        int overhangs = -1, windowsWithList = -1, windowsBefore = -1, listBelowStage = -1;
        int keyboardOnPopup = -1; ///< whether the window system gave the keyboard to the window of the list
        std::string chosen;
    };
    Seen seen;

#if defined(CNAUI_TEST_HAS_SDL3)
    std::vector<SDL_Window*> nativeWindows()
    {
        int count = 0;
        SDL_Window** all = SDL_GetWindows(&count);
        std::vector<SDL_Window*> result(all, all + (all != nullptr ? count : 0));
        SDL_free(all);
        return result;
    }
#endif

    /// Runs the steps in frames that follow each other.
    void inTurn(std::shared_ptr<std::vector<std::function<void()>>> steps, std::size_t at = 0)
    {
        application::Platform::runLater([steps, at] {
            (*steps)[at]();
            if (at + 1 < steps->size())
                inTurn(steps, at + 1);
        });
    }

    class TwoStages final : public application::Application
    {
    public:
        void start(Stage& primary) override
        {
            primary.initStyle(StageStyle::UNDECORATED);
            list_ = std::make_shared<scene::control::ComboBox<std::string>>();
            for (int i = 0; i < 10; ++i)
                list_->getItems().add("item " + std::to_string(i));
            primary.setScene(std::make_shared<scene::Scene>(std::make_shared<scene::layout::VBox>(list_), 336, 168));
            primary.setX(120); // before it is shown: the window is made there
            primary.setY(90);
            primary.show();
            auto steps = std::make_shared<std::vector<std::function<void()>>>();
            // A list that is longer than the window is shown beyond it, where the platform has windows for that.
            steps->push_back([] {});
            steps->push_back([this] {
#if defined(CNAUI_TEST_HAS_SDL3)
                seen.windowsBefore = static_cast<int>(nativeWindows().size());
#endif
                list_->show();
            });
            steps->push_back([] {});
            steps->push_back([] {});
            steps->push_back([this, &primary] {
                const auto& overhangs = primary.host()->overhangs();
                seen.overhangs = static_cast<int>(overhangs.size());
                seen.listBelowStage = !overhangs.empty() && overhangs.front().bounds.getMaxY() > primary.host()->height() ? 1 : 0;
#if defined(CNAUI_TEST_HAS_SDL3)
                seen.windowsWithList = static_cast<int>(nativeWindows().size());
                // Typed text goes where the keyboard is: a window of the list that took it would swallow it, as it did
                // in X11 without a window manager, where SDL gives the keyboard to every window it shows (reported).
                if (SDL_Window* keyboard = SDL_GetKeyboardFocus())
                    seen.keyboardOnPopup = (SDL_GetWindowFlags(keyboard) & SDL_WINDOW_POPUP_MENU) != 0 ? 1 : 0;
#endif
                // The pointer is on the last item, which is below the window of the stage if the list reaches there.
                const geometry::Point2D last(60, overhangs.empty() ? 0 : overhangs.front().bounds.getMaxY() - 8);
                if (!overhangs.empty())
                {
                    primary.host()->mouseMoved(last);
                    primary.host()->mousePressed(last);
                    primary.host()->mouseReleased(last);
                }
                seen.chosen = list_->getValue();
                list_->hide();
            });
            steps->push_back([] {});
            steps->push_back([this, &primary] {
                dialog_ = std::make_unique<Stage>(StageStyle::UNDECORATED);
                dialog_->initOwner(&primary);
                dialog_->initModality(Modality::APPLICATION_MODAL);
                field_ = std::make_shared<scene::control::TextField>();
                dialog_->setScene(std::make_shared<scene::Scene>(std::make_shared<scene::layout::VBox>(field_), 448, 366));
                dialog_->show();
                field_->requestFocus();
            });
            steps->push_back([] {}); // a frame for the window system
            steps->push_back([this, &primary] {
                seen.ownHost = dialog_->host() != nullptr && dialog_->host() != primary.host();
                seen.blocked = primary.host()->blocker() == dialog_->host();
                seen.dialogWidth = static_cast<int>(dialog_->getWidth());
                seen.dialogHeight = static_cast<int>(dialog_->getHeight());
                seen.primaryWidth = static_cast<int>(primary.getWidth());
                seen.stageX = primary.getX();
                seen.focusedField = field_->isFocused();
                // Keys go to the stage whose native window has the keyboard.
                dialog_->host()->keyTyped("a");
                seen.typed = field_->getText();
#if defined(CNAUI_TEST_HAS_SDL3)
                const auto all = nativeWindows();
                seen.windows = static_cast<int>(all.size());
                for (SDL_Window* window : all)
                {
                    int width = 0, height = 0;
                    SDL_GetWindowSize(window, &width, &height);
                    const bool frameless = (SDL_GetWindowFlags(window) & SDL_WINDOW_BORDERLESS) != 0;
                    if (width == 448 && height == 366)
                    {
                        seen.dialogFrameless = frameless;
                        seen.dialogBelongsToPrimary = SDL_GetWindowParent(window) != nullptr;
                    }
                    else if (width == 336 && height == 168)
                    {
                        seen.primaryFound = true;
                        seen.primaryFrameless = frameless;
                        SDL_GetWindowPosition(window, &seen.primaryX, &seen.primaryY);
                        const char* driver = SDL_GetCurrentVideoDriver();
                        seen.placesKnown = driver != nullptr && std::string(driver) == "x11";
                    }
                }
#endif
                dialog_->close();
            });
            steps->push_back([] {});
            steps->push_back([&primary] {
#if defined(CNAUI_TEST_HAS_SDL3)
                seen.afterClosing = static_cast<int>(nativeWindows().size());
#endif
                seen.hostGone = primary.host()->blocker() == nullptr;
                application::Platform::exit();
            });
            inTurn(steps);
        }

    private:
        std::unique_ptr<Stage> dialog_;
        std::shared_ptr<scene::control::TextField> field_;
        std::shared_ptr<scene::control::ComboBox<std::string>> list_;
    };
}

TEST(NativeStageWindows, DialogLargerThanItsOwner)
{
    seen = {};
    char name[] = "test";
    char* arguments[] = {name};
    ASSERT_EQ(application::Application::launch<TwoStages>(1, arguments), 0);
    EXPECT_TRUE(seen.ownHost);
    EXPECT_TRUE(seen.blocked);
    EXPECT_TRUE(seen.hostGone);
    EXPECT_EQ(seen.dialogWidth, 448);
    EXPECT_EQ(seen.dialogHeight, 366);
    EXPECT_EQ(seen.primaryWidth, 336);
    EXPECT_EQ(seen.typed, "a");
    // Where the platform has no windows for popups, the list stays inside the stage.
    EXPECT_EQ(seen.overhangs == 1, seen.listBelowStage == 1);
    if (seen.overhangs == 1)
        EXPECT_EQ(seen.chosen, "item 9");
    else
        std::printf("the platform has no windows for popups; the list stays inside its stage\n");
#if defined(CNAUI_TEST_HAS_SDL3)
    EXPECT_EQ(seen.windowsWithList - seen.windowsBefore, seen.overhangs);
    if (seen.overhangs == 1)
    {
        EXPECT_NE(seen.keyboardOnPopup, 1);
    }
    EXPECT_EQ(seen.windows - seen.afterClosing, 1);
    EXPECT_TRUE(seen.dialogFrameless);
    // CNA's renderer for memory, which the tests use by default, has no window that SDL knows. With a real one,
    // as under `xvfb-run -a env CNA_GRAPHICS_RENDERER=OPENGLES3 SDL_VIDEODRIVER=x11`, the rest is checked too.
    if (seen.primaryFound)
    {
        EXPECT_EQ(seen.windows, 2);
        EXPECT_TRUE(seen.primaryFrameless);
        EXPECT_TRUE(seen.dialogBelongsToPrimary);
        if (seen.placesKnown) // without a window manager, as under xvfb-run, the window is exactly there
        {
            EXPECT_EQ(seen.primaryX, 120);
            EXPECT_EQ(seen.primaryY, 90);
            EXPECT_EQ(seen.stageX, 120);
        }
    }
    else
        std::printf("the primary stage has no window that SDL knows; not checked\n");
#endif
}

namespace
{
    struct Ending
    {
        bool otherOpenAfterPrimaryClosed = false, primaryKnown = false, primaryHidden = false, primaryShownAgain = false;
        int frames = 0;
    };
    Ending ending;

    /// Closes its primary stage while another stage is open, shows it again and closes both.
    class LastStage final : public application::Application
    {
    public:
        void start(Stage& primary) override
        {
            primary.setScene(std::make_shared<scene::Scene>(std::make_shared<scene::layout::VBox>(), 300, 200));
            primary.show();
            auto steps = std::make_shared<std::vector<std::function<void()>>>();
            steps->push_back([this] {
                other_ = std::make_unique<Stage>();
                other_->setScene(std::make_shared<scene::Scene>(std::make_shared<scene::layout::VBox>(), 200, 100));
                other_->show();
            });
            steps->push_back([&primary] { primary.close(); });
            steps->push_back([] {});
            steps->push_back([this, &primary] {
                ending.otherOpenAfterPrimaryClosed = other_->isShowing() && !primary.isShowing();
#if defined(CNAUI_TEST_HAS_SDL3)
                for (SDL_Window* window : nativeWindows())
                {
                    int width = 0, height = 0;
                    SDL_GetWindowSize(window, &width, &height);
                    if (width == 300 && height == 200)
                    {
                        ending.primaryKnown = true;
                        ending.primaryHidden = (SDL_GetWindowFlags(window) & SDL_WINDOW_HIDDEN) != 0;
                    }
                }
#endif
                primary.show();
            });
            steps->push_back([] {});
            steps->push_back([this, &primary] {
                ending.primaryShownAgain = primary.isShowing();
#if defined(CNAUI_TEST_HAS_SDL3)
                for (SDL_Window* window : nativeWindows())
                {
                    int width = 0, height = 0;
                    SDL_GetWindowSize(window, &width, &height);
                    if (width == 300 && height == 200)
                        ending.primaryShownAgain = ending.primaryShownAgain && (SDL_GetWindowFlags(window) & SDL_WINDOW_HIDDEN) == 0;
                }
#endif
                primary.close();
                other_->close(); // the last one: the application ends by itself
            });
            for (int i = 0; i < 200; ++i) // if it does not end, this does it, and the test fails
                steps->push_back([] { ++ending.frames; });
            steps->push_back([] { application::Platform::exit(); });
            inTurn(steps);
        }

    private:
        std::unique_ptr<Stage> other_;
    };
}

TEST(NativeStageWindows, ApplicationEndsWithItsLastStage)
{
    ending = {};
    char name[] = "test";
    char* arguments[] = {name};
    ASSERT_EQ(application::Application::launch<LastStage>(1, arguments), 0);
    EXPECT_TRUE(ending.otherOpenAfterPrimaryClosed);
    EXPECT_TRUE(ending.primaryShownAgain);
    EXPECT_LT(ending.frames, 20);
    if (ending.primaryKnown) // with a renderer that has a window, see above
    {
        EXPECT_TRUE(ending.primaryHidden);
    }
}

namespace
{
    struct Hiding
    {
        bool known = false, hidden = false, shownAgain = false, alive = false;
    };
    Hiding hiding;

    /// Hides its only stage without ending, and shows it again.
    class StaysWithoutWindows final : public application::Application
    {
    public:
        void start(Stage& primary) override
        {
            application::Platform::setImplicitExit(false);
            primary.setScene(std::make_shared<scene::Scene>(std::make_shared<scene::layout::VBox>(), 310, 210));
            primary.show();
            auto steps = std::make_shared<std::vector<std::function<void()>>>();
            const auto flags = [](bool& known) {
                std::uint64_t result = 0;
#if defined(CNAUI_TEST_HAS_SDL3)
                for (SDL_Window* window : nativeWindows())
                {
                    int width = 0, height = 0;
                    SDL_GetWindowSize(window, &width, &height);
                    if (width == 310 && height == 210)
                    {
                        known = true;
                        result = SDL_GetWindowFlags(window);
                    }
                }
#else
                (void)known;
#endif
                return result;
            };
            steps->push_back([] {});
            steps->push_back([&primary] { primary.hide(); });
            for (int i = 0; i < 5; ++i)
                steps->push_back([] {});
            steps->push_back([&primary, flags] {
                hiding.alive = !primary.isShowing();
#if defined(CNAUI_TEST_HAS_SDL3)
                hiding.hidden = (flags(hiding.known) & SDL_WINDOW_HIDDEN) != 0;
#endif
                primary.show();
            });
            steps->push_back([] {});
            steps->push_back([&primary, flags] {
                bool known = false;
                hiding.shownAgain = primary.isShowing();
#if defined(CNAUI_TEST_HAS_SDL3)
                const auto now = flags(known);
                hiding.shownAgain = hiding.shownAgain && (!known || (now & SDL_WINDOW_HIDDEN) == 0);
#endif
                application::Platform::setImplicitExit(true);
                application::Platform::exit();
            });
            inTurn(steps);
        }
    };
}

TEST(NativeStageWindows, ApplicationWithoutWindowsGoesOn)
{
    hiding = {};
    char name[] = "test";
    char* arguments[] = {name};
    ASSERT_EQ(application::Application::launch<StaysWithoutWindows>(1, arguments), 0);
    EXPECT_TRUE(hiding.alive);
    EXPECT_TRUE(hiding.shownAgain);
    if (hiding.known) // with a renderer that has a window, see above
    {
        EXPECT_TRUE(hiding.hidden);
    }
}
