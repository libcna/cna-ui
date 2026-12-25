// SPDX-License-Identifier: MIT
#include "CNAUI/concurrent/Worker.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <thread>

#include "CNAUI/detail/UiThread.hpp"

namespace cnaui::concurrent
{
    WorkerBase::WorkerBase()
        : state_(this, "state", State::READY), exception_(this, "exception", nullptr), workDone_(this, "workDone", -1.0), totalWork_(this, "totalWork", -1.0), progress_(this, "progress", -1.0),
          running_(this, "running", false), message_(this, "message", std::string()), title_(this, "title", std::string())
    {
    }

    void WorkerBase::changeState(State state)
    {
        if (state == getState())
            return;
        state_.store(state);
        if (getState() != state)
            return; // a listener went on
        running_.store(state == State::SCHEDULED || state == State::RUNNING);
        const auto tell = [this](const event::EventType<WorkerStateEvent>& type) {
            WorkerStateEvent event(type);
            event::Event::fireEvent(*this, event);
        };
        switch (state)
        {
        case State::READY: tell(WorkerStateEvent::WORKER_STATE_READY); return ready();
        case State::SCHEDULED: tell(WorkerStateEvent::WORKER_STATE_SCHEDULED); return scheduled();
        case State::RUNNING: tell(WorkerStateEvent::WORKER_STATE_RUNNING); return running();
        case State::SUCCEEDED: tell(WorkerStateEvent::WORKER_STATE_SUCCEEDED); succeeded(); break;
        case State::CANCELLED: tell(WorkerStateEvent::WORKER_STATE_CANCELLED); cancelled(); break;
        case State::FAILED: tell(WorkerStateEvent::WORKER_STATE_FAILED); failed(); break;
        default: return;
        }
        finished();
    }

    void WorkerBase::dropHandlers()
    {
        setOnScheduled(nullptr);
        setOnRunning(nullptr);
        setOnSucceeded(nullptr);
        setOnCancelled(nullptr);
        setOnFailed(nullptr);
        eventHandlers().removeAll();
    }

    void WorkerBase::storeProgress(double workDone, double totalWork)
    {
        const auto known = [](double v) { return std::isfinite(v) && v >= 0 ? v : -1.0; };
        const double total = known(totalWork), done = std::min(known(workDone), total);
        workDone_.store(done);
        totalWork_.store(total);
        progress_.store(done < 0 ? -1 : total == 0 ? 1 : done / total);
    }
}

namespace cnaui::detail
{
    void onUiThread(std::function<void()> action)
    {
        auto& ui = UiThread::instance();
        ui.isCurrent() ? action() : ui.post(std::move(action));
    }
    void onNewThread(std::function<void()> action)
    {
#if defined(__EMSCRIPTEN__) && !defined(__EMSCRIPTEN_PTHREADS__)
        // A page built without threads has none to give.
        (void)action;
        throw std::runtime_error("CNAUI: this page is built without threads (Emscripten without -pthread); give the Service an executor, "
                                 "such as one that runs the work through Platform::runLater");
#else
        std::thread(std::move(action)).detach();
#endif
    }
}
