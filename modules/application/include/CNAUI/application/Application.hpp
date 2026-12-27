// SPDX-License-Identifier: MIT
#pragma once

#include <concepts>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "CNAUI/application/HostServices.hpp"
#include "CNAUI/application/Platform.hpp"
#include "CNAUI/detail/UserAgentStyles.hpp"
#include "CNAUI/stage/Stage.hpp"

namespace cnaui::application
{
    /// Base class of standalone applications.
    ///
    ///     int main(int argc, char** argv) { return Application::launch<MyApplication>(argc, argv); }
    ///
    /// The object is created on the UI thread, which is the thread that called launch(); start() and stop() run there too.
    /// init() runs before start() on a thread of its own, the launcher, as in JavaFX: it may make nodes but no stage
    /// (without threads, as on a page built without them, it runs on the UI thread).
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

        [[nodiscard]] const HostServices& getHostServices() const { return hostServices_; }

        /// The default style sheet of all scenes: a file, or the built-in one if it is empty or one of
        /// JavaFX's names. CNAUI has one look of its own, so both names mean the same.
        /// @{
        static constexpr const char* STYLESHEET_CASPIAN = "CASPIAN";
        static constexpr const char* STYLESHEET_MODENA = "MODENA";
        [[nodiscard]] static const std::string& getUserAgentStylesheet() { return cnaui::detail::getUserAgentStylesheet(); }
        static void setUserAgentStylesheet(const std::string& url) { cnaui::detail::setUserAgentStylesheet(url); }
        /// @}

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
        HostServices hostServices_;
    };
}
