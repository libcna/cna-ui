// SPDX-License-Identifier: MIT
#include <gtest/gtest.h>

#include <filesystem>
#include <stdexcept>

#include <thread>

#include "CNAUI/application/HostServices.hpp"
#include "CNAUI/application/Application.hpp"
#include "CNAUI/detail/Toolkit.hpp"
#include "CNAUI/scene/control/ToggleButton.hpp"
#include "CNAUI/scene/control/ToggleGroup.hpp"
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
    // No screen reader gets anything from CNAUI, and the property says so.
    EXPECT_FALSE(Platform::isAccessibilityActive());
    EXPECT_FALSE(Platform::accessibilityActiveProperty().get());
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

TEST(ApplicationTest, ScenesGoBeforeTheApplication)
{
    using namespace cnaui::scene::control;
    struct Tools : App
    {
        void start(Stage& stage) override
        {
            App::start(stage);
            const auto group = std::make_shared<ToggleGroup>();
            auto button = std::make_shared<ToggleButton>("tool");
            button->setToggleGroup(group);
            button->setSelected(true);
            // As a port of JavaFX code writes it: the listener refers to the application and keeps one toggle on.
            group->selectedToggleProperty().addListener([this](const auto&, const auto& old, const auto& now) {
                if (now == nullptr)
                {
                    old->setSelected(true);
                    journal += " " + name;
                }
            });
            stage.getScene()->setRoot(std::make_shared<cnaui::scene::layout::Pane>(button));
        }
        std::string name = "the application still lives when its toggle goes";
    };
    framesToRun = 3;
    run<Tools>();
    EXPECT_EQ(journal, "init start later stop the application still lives when its toggle goes");
}

// JavaFX 21, tools/javafx-probes/HostLab.java (hostlab-fx.txt): the document base is the current directory as Java writes a
// file's URI ("file:/path/", escaped), and addresses are resolved as Java's URI.resolve() does it.
TEST(HostServices, AddressesLikeJavaFX)
{
    const cnaui::application::HostServices services;
    const auto current = std::filesystem::current_path().generic_string();
    EXPECT_TRUE(services.getDocumentBase().starts_with("file:/") && !services.getDocumentBase().starts_with("file://")) << services.getDocumentBase();
    if (current.find_first_of(" %#?") == std::string::npos)
    {
        EXPECT_EQ(services.getDocumentBase(), "file:" + current + (current.ends_with('/') ? "" : "/"));
    }
    EXPECT_TRUE(services.getCodeBase().starts_with("file:/") && services.getCodeBase().ends_with("/")); // JavaFX: that of a jar
    const std::string base = "http://example.com/a/b/c.html";
    std::string seen;
    for (const char* r : {"d.html", "../d.html?x=1", "/d/./e/", "..", "#top", "mailto:someone", "", "?q", "//other.org/x", "d e.html"})
    {
        seen += std::string("resolve [") + r + "] ";
        try
        {
            seen += services.resolveURI(base, r);
        }
        catch (const std::invalid_argument& e)
        {
            seen += std::string("!IllegalArgumentException: ") + e.what();
        }
        seen += "\n";
    }
    EXPECT_EQ(seen, R"(resolve [d.html] http://example.com/a/b/d.html
resolve [../d.html?x=1] http://example.com/a/d.html?x=1
resolve [/d/./e/] http://example.com/d/./e/
resolve [..] http://example.com/a/
resolve [#top] http://example.com/a/b/c.html#top
resolve [mailto:someone] mailto:someone
resolve [] http://example.com/a/b/
resolve [?q] http://example.com/a/b/?q
resolve [//other.org/x] http://other.org/x
resolve [d e.html] !IllegalArgumentException: Illegal character in path at index 1: d e.html
)");
    EXPECT_EQ(services.resolveURI("http://example.com/a/b/c.html?q#f", "#top"), "http://example.com/a/b/c.html?q#top");
    EXPECT_EQ(services.resolveURI("http://example.com/a/b/c.html?q#f", "d.html"), "http://example.com/a/b/d.html");
    EXPECT_EQ(services.resolveURI("http://example.com", "x"), "http://example.com/x");
    EXPECT_EQ(services.resolveURI(services.getDocumentBase(), "splash.jpg"), services.getDocumentBase() + "splash.jpg");
    EXPECT_THROW((void)services.resolveURI("file:/tmp/x/", "../y z.txt"), std::invalid_argument);
}

TEST(PlatformTest, Features)
{
    using cnaui::application::ConditionalFeature;
    EXPECT_TRUE(Platform::isSupported(ConditionalFeature::FXML));
    EXPECT_FALSE(Platform::isSupported(ConditionalFeature::WEB));
    EXPECT_TRUE(Platform::isSupported(ConditionalFeature::MEDIA)); // the package is there, as JavaFX's javadoc defines MEDIA
    EXPECT_FALSE(Platform::canStartNestedEventLoop());
    EXPECT_FALSE(Platform::isKeyLocked(cnaui::scene::input::KeyCode::CAPS).has_value());
    EXPECT_THROW((void)Platform::isKeyLocked(cnaui::scene::input::KeyCode::A), std::invalid_argument);
}

namespace
{
    class FailingStart : public Application
    {
    public:
        void start(Stage& stage) override
        {
            stage.setScene(std::make_shared<cnaui::scene::Scene>(std::make_shared<cnaui::scene::layout::Pane>(), 100, 100));
            stage.show();
            throw std::runtime_error("the document could not be read");
        }
        void stop() override { journal += "stop"; }
    };
    class FailingInit : public Application
    {
    public:
        void init() override { throw std::runtime_error("no settings"); }
        void start(Stage&) override { journal += "start"; }
    };
}

// As JavaFX does, an exception from init() or start() is reported and the program ends with the code 1, without stop().
TEST(ApplicationTest, AnExceptionInStartOrInitEndsTheProgramLikeJavaFX)
{
    char name[] = "app";
    char* argv[] = {name};
    for (const bool init : {false, true})
    {
        journal.clear();
        testing::internal::CaptureStderr();
        const int code = init ? Application::launch<FailingInit>(1, argv) : Application::launch<FailingStart>(1, argv);
        const std::string said = testing::internal::GetCapturedStderr();
        EXPECT_EQ(code, 1);
        EXPECT_EQ(journal, "");
        EXPECT_NE(said.find(init ? "Exception in Application init method" : "Exception in Application start method"), std::string::npos) << said;
        EXPECT_NE(said.find(init ? "no settings" : "the document could not be read"), std::string::npos) << said;
        EXPECT_FALSE(Platform::isFxApplicationThread());
    }
}

namespace
{
    // JavaFX 21, tools/javafx-probes/InitThreadLab-fx.txt
    struct InitApp : Application
    {
        InitApp() { journal += Platform::isFxApplicationThread() ? "constructor on the UI thread, " : "constructor elsewhere, "; }
        void init() override
        {
            journal += Platform::isFxApplicationThread() ? "init on the UI thread, " : "init elsewhere, ";
            auto label = std::make_shared<cnaui::scene::control::ToggleButton>("made in init");
            journal += label->getText() + ", ";
            try
            {
                Stage stage;
                journal += "a stage, ";
            }
            catch (const std::logic_error&)
            {
                journal += "no stage, ";
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            journal += "init ends, ";
        }
        void start(Stage& stage) override
        {
            journal += Platform::isFxApplicationThread() ? "start on the UI thread" : "start elsewhere";
            stage.setScene(std::make_shared<cnaui::scene::Scene>(std::make_shared<cnaui::scene::layout::Pane>(), 100, 100));
            stage.show();
        }
    };
}

TEST(ApplicationTest, InitRunsOnTheLauncherLikeJavaFX)
{
    framesToRun = 2;
    run<InitApp>();
    EXPECT_EQ(journal, "constructor on the UI thread, init elsewhere, made in init, no stage, init ends, start on the UI thread");
}

// Review: launch() without arguments (argc 0, argv null) gives the application no parameters, without arithmetic on a null pointer.
TEST(ApplicationTest, LaunchWithoutArguments)
{
    struct Bare : Application
    {
        void start(Stage& stage) override
        {
            EXPECT_TRUE(getParameters().getRaw().empty());
            EXPECT_TRUE(getParameters().getUnnamed().empty());
            stage.setScene(std::make_shared<cnaui::scene::Scene>(std::make_shared<cnaui::scene::layout::Pane>(), 10, 10));
            stage.show();
            journal += "started ";
        }
    };
    journal.clear();
    framesToRun = 3;
    EXPECT_EQ(Application::launch<Bare>(), 0);
    EXPECT_EQ(journal, "started ");
}
