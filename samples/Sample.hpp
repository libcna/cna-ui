// SPDX-License-Identifier: MIT
// The samples of CNAUI: one page for each JavaFX class that CNAUI has, showing what it does in all its cases.
#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include <CNAUI/scene/Node.hpp>

namespace cnaui::stage
{
    class Stage;
}
namespace cnaui::application
{
    class Application;
}

namespace samples
{
    /// What a page can use besides its own nodes.
    class Context
    {
    public:
        virtual ~Context() = default;
        /// Writes a line to the log under the page: what happened, which value came out.
        virtual void log(const std::string& line) = 0;
        /// The window of the samples, as an owner of dialogs and popups.
        [[nodiscard]] virtual cnaui::stage::Stage& stage() = 0;
        /// The application of the samples: its parameters and host services.
        [[nodiscard]] virtual const cnaui::application::Application& application() = 0;
    };

    /// One page: a JavaFX class (or a group of small ones), what it shows, and how its content is made.
    struct Sample
    {
        std::string package;     ///< the JavaFX package, as javafx.scene.control
        std::string name;        ///< the class, as Button
        std::string description; ///< one or two sentences: what the page shows
        std::function<cnaui::scene::NodePtr(Context&)> build;
    };

    /// All pages, in the order in which they were registered.
    [[nodiscard]] std::vector<Sample>& all();

    /// Keeps @p object alive as long as @p node: the state of a page, which its bindings and handlers refer to.
    template <typename T>
    std::shared_ptr<T> keep(cnaui::scene::Node& node, std::shared_ptr<T> object)
    {
        node.getProperties()["samples.state." + std::to_string(node.getProperties().size())] = std::shared_ptr<void>(object);
        return object;
    }

    /// Plays @p animation (or starts an AnimationTimer) while @p node is in a scene and stops it when the node leaves, so that a page that is left does not go on
    /// animating. The animation lives as long as the node.
    template <typename A>
    std::shared_ptr<A> whileShown(cnaui::scene::Node& node, std::shared_ptr<A> animation)
    {
        keep(node, animation);
        struct Watch
        {
            cnaui::util::ScopedSubscription subscription;
        };
        auto watch = keep(node, std::make_shared<Watch>());
        watch->subscription = node.sceneProperty().subscribe([raw = animation.get()](const auto& scene) {
            if (!scene)
                raw->stop();
            else if constexpr (requires { raw->play(); })
                raw->play();
            else
                raw->start(); // an AnimationTimer
        });
        return animation;
    }

    struct Registration
    {
        explicit Registration(Sample sample) { all().push_back(std::move(sample)); }
    };
}

#define CNAUI_SAMPLE_CONCAT2(a, b) a##b
#define CNAUI_SAMPLE_CONCAT(a, b) CNAUI_SAMPLE_CONCAT2(a, b)
/// Registers a page: CNAUI_SAMPLE("javafx.scene.control", "Button", "What it shows.", [](samples::Context& context) { ... }).
#define CNAUI_SAMPLE(package, name, description, ...) \
    static const samples::Registration CNAUI_SAMPLE_CONCAT(sampleRegistration, __LINE__){samples::Sample{package, name, description, __VA_ARGS__}};
