// SPDX-License-Identifier: MIT
#include "CNAUI/application/Application.hpp"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <exception>
#include <stdexcept>
#include <thread>
#ifdef __linux__
#include <pthread.h>
#endif

#include "CNAUI/detail/Toolkit.hpp"
#include "CNAUI/detail/UiThread.hpp"
#include "Runtime.hpp"

namespace cnaui::application
{
    Application::Parameters::Parameters(std::vector<std::string> raw) : raw_(std::move(raw))
    {
        for (const auto& argument : raw_)
            if (const auto equals = argument.find('='); argument.starts_with("--") && equals != std::string::npos && equals > 2)
                named_[argument.substr(2, equals - 2)] = argument.substr(equals + 1);
            else
                unnamed_.push_back(argument);
    }

    namespace
    {
        void report(const std::exception_ptr& error)
        {
            try
            {
                std::rethrow_exception(error);
            }
            catch (const std::exception& e)
            {
                std::fprintf(stderr, "CNAUI: exception on the application thread: %s\n", e.what());
            }
            catch (...)
            {
                std::fprintf(stderr, "CNAUI: unknown exception on the application thread\n");
            }
        }
    }

    int Application::run(const std::function<std::unique_ptr<Application>()>& create, int argc, char** argv)
    {
        auto& runtime = Runtime::instance();
        auto& thread = detail::UiThread::instance();
        if (thread.isAttached())
            throw std::logic_error("Application launch must not be called more than once");
        thread.attach();
        struct Cleanup
        {
            ~Cleanup()
            {
                Runtime::instance() = {};
                detail::UiThread::instance().setExceptionHandler({});
                detail::UiThread::instance().detach();
            }
        } const cleanup;

        const auto toolkit = detail::createToolkit();
        auto& host = toolkit->host();
        stage::Stage primaryStage;
        primaryStage.makePrimary(host);
        // What the application has built goes before the application itself: while nodes are destroyed, listeners
        // may still run that refer to it, as a lambda with `this` does.
        // The last one first: popups come after their owners, and hiding a window may take others with it.
        const auto closeAll = [&primaryStage] {
            for (auto& windows = stage::Window::getWindows(); !windows.isEmpty();)
            {
                auto* window = windows.getLast();
                window->hide();
                if (!windows.isEmpty() && windows.getLast() == window)
                    break; // it refuses to go
            }
            // Stages that kept themselves alive while they were shown go now, with the application still there.
            detail::UiThread::instance().pump();
            primaryStage.setScene(nullptr);
        };
        // As JavaFX does, an exception that init() or start() throws is reported and ends the program with the code 1.
        const auto failed = [](const char* method, const std::exception_ptr& error) {
            std::fprintf(stderr, "Exception in Application %s method\n", method);
            try
            {
                std::rethrow_exception(error);
            }
            catch (const std::exception& e)
            {
                std::fprintf(stderr, "Caused by: %s\n", e.what());
            }
            catch (...)
            {
                std::fprintf(stderr, "Caused by: an unknown exception\n");
            }
            return 1;
        };
        const auto application = create();
        // The arguments after the program's name; none when launch() was called without any (argc 0, argv null).
        std::vector<std::string> arguments;
        if (argv != nullptr)
            for (int i = 1; i < argc; ++i)
                arguments.emplace_back(argv[i] != nullptr ? argv[i] : "");
        application->parameters_ = Parameters(std::move(arguments));
        // As in JavaFX 21 (tools/javafx-probes/InitThreadLab): init() runs on a thread of its own, the launcher, which may
        // make nodes but no stage; the UI thread goes on with what is posted to it, and start() waits for init() to end.
        // Without threads, on a page built without them, init() runs on the UI thread.
        std::exception_ptr initError;
        const auto initialize = [&application, &initError] {
            try
            {
                application->init();
            }
            catch (...)
            {
                initError = std::current_exception();
            }
        };
#if defined(__EMSCRIPTEN__) && !defined(__EMSCRIPTEN_PTHREADS__)
        initialize();
#else
        {
            std::atomic<bool> initialized = false;
            std::thread launcher([&] {
#ifdef __linux__
                pthread_setname_np(pthread_self(), "JavaFX-Launcher");
#endif
                initialize();
                initialized = true;
            });
            while (!initialized)
            {
                thread.pump();
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            launcher.join();
        }
#endif
        if (initError)
            return failed("init", initError);
        try
        {
            application->start(primaryStage);
        }
        catch (...)
        {
            const int code = failed("start", std::current_exception());
            closeAll();
            return code;
        }

        // From here on an exception ends the action that threw it, not the application.
        thread.setExceptionHandler(report);
        bool shown = false;
        runtime.frame = [&]() -> bool {
            if (runtime.exiting)
                return false;
            try
            {
                // The application ends with its last window, as in JavaFX.
                const bool open = host.mainWindow() != nullptr || toolkit->hasWindows();
                shown = shown || open;
                if (shown && !open && runtime.implicitExit)
                {
                    runtime.exiting = true;
                    return false;
                }
                if (!open)
                    std::this_thread::sleep_for(std::chrono::milliseconds(10));
                else if (!toolkit->frame())
                {
                    if (toolkit->isQuitting())
                        runtime.exiting = true;
                    else
                        host.closeRequested();
                }
                thread.pump();
                host.pulse();
            }
            catch (...)
            {
                report(std::current_exception());
            }
            return !runtime.exiting;
        };
        toolkit->setFrameRunner(runtime.frame);
        while (runtime.frame())
            ;
        application->stop();
        closeAll();
        return 0;
    }
}
