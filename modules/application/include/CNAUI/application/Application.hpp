// SPDX-License-Identifier: MIT
#pragma once

#include <concepts>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "CNAUI/application/Platform.hpp"
#include "CNAUI/stage/Stage.hpp"

namespace cnaui::application
{
    /// Base class of standalone applications.
    ///
    ///     int main(int argc, char** argv) { return Application::launch<MyApplication>(argc, argv); }
    ///
    /// The object is created, init(), start() and stop() run on the UI thread, which is the thread
    /// that called launch(). (JavaFX runs init() on a thread of its own.)
    class Application
    {
    public:
        /// Command line arguments; `--name=value` ones are "named".
        class Parameters
        {
        public:
            Parameters() = default;
            explicit Parameters(std::vector<std::string> raw);
            [[nodiscard]] const std::vector<std::string>& getRaw() const { return raw_; }
            [[nodiscard]] const std::vector<std::string>& getUnnamed() const { return unnamed_; }
            [[nodiscard]] const std::map<std::string, std::string>& getNamed() const { return named_; }

        private:
            std::vector<std::string> raw_, unnamed_;
            std::map<std::string, std::string> named_;
        };

        virtual ~Application() = default;
        Application(const Application&) = delete;
        Application& operator=(const Application&) = delete;

        virtual void init() {}
        /// Builds the user interface. The stage lives until the application has ended.
        virtual void start(stage::Stage& primaryStage) = 0;
        virtual void stop() {}
        [[nodiscard]] const Parameters& getParameters() const { return parameters_; }

        /// Runs the application and returns when it has ended; see Platform::setImplicitExit().
        template <std::derived_from<Application> App>
        static int launch(int argc = 0, char** argv = nullptr)
        {
            return run([] { return std::unique_ptr<Application>(std::make_unique<App>()); }, argc, argv);
        }

    protected:
        Application() = default;

    private:
        static int run(const std::function<std::unique_ptr<Application>()>& create, int argc, char** argv);
        Parameters parameters_;
    };
}
