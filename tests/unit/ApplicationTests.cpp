// SPDX-License-Identifier: MIT
#include <gtest/gtest.h>

#include <thread>

#include "CNAUI/application/Application.hpp"
#include "CNAUI/detail/Toolkit.hpp"
#include "CNAUI/scene/layout/Pane.hpp"

using cnaui::application::Application;
using cnaui::application::Platform;
using cnaui::stage::Stage;

namespace
{
    int framesToRun = 0;
    std::string journal;

    class FakeToolkit final : public cnaui::detail::Toolkit, private cnaui::detail::HostPlatform
    {
    public:
        cnaui::detail::UiHost& host() override { return host_; }
        bool frame() override { return --framesToRun > 0; }
        void setFrameRunner(std::function<bool()> runner) override { runner_ = std::move(runner); }

    private:
        bool runNestedFrame() override { return runner_(); }
        cnaui::detail::UiHost host_{*this};
        std::function<bool()> runner_;
    };

    struct App : Application
    {
        void init() override { journal += "init "; }
        void start(Stage& stage) override
        {
            EXPECT_TRUE(Platform::isFxApplicationThread());
            EXPECT_EQ(getParameters().getNamed().at("name"), "value");
            EXPECT_EQ(getParameters().getUnnamed(), std::vector<std::string>{"file"});
            stage.setScene(std::make_shared<cnaui::scene::Scene>(std::make_shared<cnaui::scene::layout::Pane>(), 100, 100));
            stage.show();
            journal += "start ";
            std::thread([] { Platform::runLater([] { journal += Platform::isFxApplicationThread() ? "later " : "wrong thread "; }); }).join();
        }
        void stop() override { journal += "stop"; }
    };
    template <typename A>
    void run()
    {
        char name[] = "app", named[] = "--name=value", plain[] = "file";
        char* argv[] = {name, named, plain};
        journal.clear();
        EXPECT_EQ(Application::launch<A>(3, argv), 0);
    }
}

namespace cnaui::detail
{
    std::unique_ptr<Toolkit> createToolkit() { return std::make_unique<FakeToolkit>(); }
}

TEST(ApplicationTest, EndsWhenTheWindowIsClosed)
{
    framesToRun = 5;
    run<App>();
    EXPECT_EQ(journal, "init start later stop");
    EXPECT_FALSE(Platform::isFxApplicationThread());
}

TEST(ApplicationTest, ExitAndErrors)
{
    struct Exiting : App
    {
        void start(Stage& stage) override
        {
            App::start(stage);
            Platform::runLater([] { throw std::runtime_error("expected in this test"); });
            Platform::runLater([] {
                journal += "exit ";
                Platform::exit();
            });
        }
    };
    framesToRun = 1000;
    run<Exiting>();
    EXPECT_EQ(journal, "init start later exit stop");
    EXPECT_GT(framesToRun, 900);
}

TEST(ApplicationTest, ShowAndWaitRunsNestedFrames)
{
    struct Dialogs : App
    {
        void start(Stage& stage) override
        {
            App::start(stage);
            Platform::runLater([] {
                Stage dialog;
                dialog.setScene(std::make_shared<cnaui::scene::Scene>(std::make_shared<cnaui::scene::layout::Pane>(), 10, 10));
                Platform::runLater([&dialog] {
                    journal += "close ";
                    dialog.close();
                });
                dialog.showAndWait();
                journal += "closed ";
                int key = 0;
                Platform::runLater([&key] { Platform::exitNestedEventLoop(&key, 42); });
                journal += std::to_string(std::any_cast<int>(Platform::enterNestedEventLoop(&key))) + " ";
                Platform::exit();
            });
        }
    };
    framesToRun = 1000;
    run<Dialogs>();
    EXPECT_EQ(journal, "init start later close closed 42 stop");
}
