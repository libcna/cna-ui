// SPDX-License-Identifier: MIT
#include "UiFixture.hpp"

#include <functional>
#include <future>
#include <thread>

#include "CNAUI/concurrent/ScheduledService.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/Group.hpp"

using namespace cnaui::concurrent;
using cnaui::util::Duration;
using State = WorkerBase::State;

namespace
{
    template <typename V>
    class FunctionTask final : public Task<V>
    {
    public:
        explicit FunctionTask(std::function<V(FunctionTask&)> work) : work_(std::move(work)) {}
        using Task<V>::updateMessage;
        using Task<V>::updateProgress;
        using Task<V>::updateTitle;
        using Task<V>::updateValue;

    protected:
        V call() override { return work_(*this); }

    private:
        std::function<V(FunctionTask&)> work_;
    };
    template <typename V>
    std::shared_ptr<FunctionTask<V>> task(std::function<V(FunctionTask<V>&)> work)
    {
        return std::make_shared<FunctionTask<V>>(std::move(work));
    }

    template <typename Base>
    class Counting final : public Base
    {
    public:
        std::function<int(int)> work = [](int n) { return n; };
        int made = 0;

    protected:
        std::shared_ptr<Task<int>> createTask() override
        {
            return task<int>([work = work, n = ++made](auto& self) {
                self.updateMessage("run");
                self.updateProgress(1, 2);
                return work(n);
            });
        }
    };
}

class Concurrent : public cnaui::test::UiTest
{
protected:
    void waitFor(const std::function<bool()>& done)
    {
        const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(10);
        while (!done() && std::chrono::steady_clock::now() < end)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            cnaui::detail::UiThread::instance().pump(now);
        }
        ASSERT_TRUE(done());
    }
    /// Notes the states of a worker, and whether they were seen on this thread.
    void watch(WorkerBase& worker)
    {
        worker.addEventHandler(WorkerStateEvent::ANY, [this, thread = std::this_thread::get_id()](WorkerStateEvent& event) {
            EXPECT_EQ(thread, std::this_thread::get_id());
            log += std::string(event.getEventType().getName()).substr(13, 2) + " ";
        });
    }
    std::string log;
};

TEST_F(Concurrent, TaskSucceeds)
{
    auto t = task<int>([](auto& self) {
        self.updateMessage("m");
        self.updateTitle("t");
        self.updateProgress(3, 10);
        self.updateProgress(20, 10); // more than all
        return 42;
    });
    EXPECT_EQ(t->getState(), State::READY);
    EXPECT_EQ(t->getProgress(), -1);
    watch(*t);
    int result = 0;
    t->setOnSucceeded([&] { result = t->getValue(); });
    std::thread([t] { t->run(); }).join();
    EXPECT_EQ(t->getState(), State::READY); // nothing happens behind the back of the UI thread
    EXPECT_EQ(t->get(), 42);
    frame();
    EXPECT_EQ(result, 42);
    EXPECT_EQ(log, "SC RU SU ");
    EXPECT_FALSE(t->isRunning());
    EXPECT_EQ(t->getWorkDone(), 10);
    EXPECT_EQ(t->getProgress(), 1);
    EXPECT_EQ(t->getMessage(), "m");
    EXPECT_EQ(t->getTitle(), "t");
    t->run(); // once only
    EXPECT_EQ(log, "SC RU SU ");
    EXPECT_FALSE(t->cancel());
}

TEST_F(Concurrent, FinishedTaskLetsGoOfItsHandlers)
{
    auto t = task<int>([](auto&) { return 7; });
    const std::weak_ptr<Task<int>> weak = t;
    int result = 0;
    t->setOnSucceeded([&result, t] { result = t->getValue(); }); // the idiom of JavaFX; a cycle in C++
    t->addEventHandler(WorkerStateEvent::WORKER_STATE_SUCCEEDED, [t](WorkerStateEvent&) {});
    std::thread([t] { t->run(); }).join();
    frame();
    EXPECT_EQ(result, 7);
    EXPECT_FALSE(t->getOnSucceeded());
    t.reset();
    EXPECT_TRUE(weak.expired());
}

TEST_F(Concurrent, TaskFailsOrIsCancelled)
{
    auto bad = task<void>([](auto&) { throw std::runtime_error("bad"); });
    watch(*bad);
    std::thread([bad] { bad->run(); }).join();
    frame();
    EXPECT_EQ(log, "SC RU FA ");
    EXPECT_THROW(std::rethrow_exception(bad->getException()), std::runtime_error);
    EXPECT_THROW((void)bad->get(), std::runtime_error);

    log.clear();
    std::promise<void> running;
    auto endless = task<int>([&](auto& self) {
        running.set_value();
        while (!self.isCancelled())
            std::this_thread::yield();
        self.updateMessage("too late");
        return 1;
    });
    watch(*endless);
    std::thread thread([endless] { endless->run(); });
    running.get_future().wait();
    EXPECT_TRUE(endless->cancel());
    EXPECT_FALSE(endless->cancel());
    EXPECT_EQ(endless->getState(), State::CANCELLED);
    thread.join();
    frame();
    EXPECT_EQ(log, "CA ");
    EXPECT_EQ(endless->getValue(), 0);
    EXPECT_EQ(endless->getMessage(), "");
    EXPECT_THROW((void)endless->get(), std::runtime_error);
}

TEST_F(Concurrent, Services)
{
    Counting<Service<int>> s;
    watch(s);
    s.start();
    EXPECT_EQ(s.getState(), State::SCHEDULED);
    EXPECT_TRUE(s.isRunning());
    EXPECT_THROW(s.start(), std::logic_error);
    EXPECT_THROW(s.reset(), std::logic_error);
    waitFor([&] { return s.getState() == State::SUCCEEDED; });
    EXPECT_EQ(s.getValue(), 1);
    EXPECT_EQ(s.getProgress(), 0.5);
    EXPECT_EQ(s.getMessage(), "run");
    s.restart();
    EXPECT_EQ(s.getValue(), 0);
    waitFor([&] { return s.getState() == State::SUCCEEDED; });
    EXPECT_EQ(s.getValue(), 2);
    EXPECT_EQ(log, "SC RU SU RE SC RU SU ");
    s.reset();
    EXPECT_EQ(s.getState(), State::READY);
    EXPECT_EQ(s.getProgress(), -1);
    EXPECT_EQ(s.getMessage(), "");
    // An executor of one's own that never gets to it.
    std::function<void()> later;
    s.setExecutor([&](std::function<void()> work) { later = std::move(work); });
    s.start();
    EXPECT_TRUE(s.cancel());
    EXPECT_EQ(s.getState(), State::CANCELLED);
    later();
    EXPECT_EQ(s.getState(), State::CANCELLED);
}

TEST_F(Concurrent, ScheduledServices)
{
    using Repeating = Counting<ScheduledService<int>>;
    Repeating s;
    s.setExecutor([](const std::function<void()>& work) { work(); }); // on this thread, for exact times
    s.setDelay(Duration::millis(50));
    s.setPeriod(Duration::millis(100));
    s.work = [](int n) { return n == 2 ? throw std::runtime_error("second") : n; };
    const auto pass = [&](int millis) { frame(std::chrono::milliseconds(millis)); };
    s.start();
    pass(40);
    EXPECT_EQ(s.getState(), State::SCHEDULED);
    pass(20);
    EXPECT_EQ(s.getLastValue(), 1);
    EXPECT_EQ(s.getState(), State::SCHEDULED);
    pass(90);
    EXPECT_EQ(s.getCurrentFailureCount(), 0);
    pass(10); // the second run fails
    EXPECT_EQ(s.getCurrentFailureCount(), 1);
    EXPECT_NEAR(s.getCumulativePeriod().toMillis(), 169.31, 0.01);
    pass(160);
    EXPECT_EQ(s.getLastValue(), 1);
    pass(10);
    EXPECT_EQ(s.getLastValue(), 3);
    EXPECT_EQ(s.getCumulativePeriod(), Duration::millis(100));
    s.cancel();
    pass(1000);
    EXPECT_EQ(s.getLastValue(), 3);
    EXPECT_EQ(s.getState(), State::CANCELLED);

    Repeating f;
    f.setExecutor([](const std::function<void()>& work) { work(); });
    f.work = [](int) -> int { throw std::runtime_error("always"); };
    f.setPeriod(Duration::millis(10));
    f.setBackoffStrategy(&Repeating::LINEAR_BACKOFF_STRATEGY);
    f.setMaximumFailureCount(3);
    f.start();
    for (int i = 0; i < 20; ++i)
        pass(20);
    EXPECT_EQ(f.made, 3);
    EXPECT_EQ(f.getState(), State::FAILED);
}

// tools/javafx-probes/FxThreadLab: what another thread may not do while a UI thread runs (JavaFX's IllegalStateException).
TEST_F(Concurrent, OtherThreadsKeepOffShownScenesLikeJavaFX)
{
    using namespace cnaui::scene;
    auto inScene = std::make_shared<Group>(std::make_shared<shape::Rectangle>(10, 10));
    auto detached = std::make_shared<Group>();
    auto rect = std::make_shared<shape::Rectangle>(10, 10);
    show(std::make_shared<layout::VBox>(inScene, rect));
    auto notShown = std::make_shared<Scene>(std::make_shared<Group>());
    std::vector<std::string> said;
    const auto attempt = [&said](const std::string& name, const std::function<void()>& action) {
        try
        {
            action();
            said.push_back(name + ": ok");
        }
        catch (const std::logic_error& e)
        {
            const std::string what = e.what();
            said.push_back(name + ": " + what.substr(0, what.find("; currentThread = ")) + (what.find("; currentThread = ") != std::string::npos ? " (thread named)" : ""));
        }
    };
    std::thread([&] {
        attempt("children in a shown scene", [&] { inScene->getChildren().add(std::make_shared<shape::Rectangle>(5, 5)); });
        attempt("children in no scene", [&] { detached->getChildren().add(std::make_shared<shape::Rectangle>(5, 5)); });
        attempt("children in a scene not shown", [&] { std::dynamic_pointer_cast<Group>(notShown->getRoot())->getChildren().add(std::make_shared<shape::Rectangle>(5, 5)); });
        attempt("fill of a shape", [&] { rect->setFill(paint::Color::RED); });
        attempt("new Stage", [] { cnaui::stage::Stage another; });
        attempt("new Scene", [] { Scene another(std::make_shared<Group>()); });
        attempt("setTitle", [this] { stage.setTitle("t"); });
        attempt("show", [this] { stage.show(); });
    }).join();
    EXPECT_EQ(said, (std::vector<std::string>{"children in a shown scene: Not on FX application thread (thread named)", "children in no scene: ok", "children in a scene not shown: ok",
                                              "fill of a shape: ok", "new Stage: Not on FX application thread (thread named)", "new Scene: ok",
                                              "setTitle: This operation is permitted on the event thread only (thread named)", "show: Not on FX application thread (thread named)"}));
    // On the UI thread all of it is allowed.
    EXPECT_NO_THROW(inScene->getChildren().add(std::make_shared<shape::Rectangle>(5, 5)));
    EXPECT_NO_THROW(stage.setTitle("t"));
}
