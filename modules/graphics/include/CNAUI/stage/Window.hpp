// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <vector>

#include "CNAUI/event/EventTarget.hpp"
#include "CNAUI/scene/Scene.hpp"

namespace cnaui::detail
{
    class UiHost;
}

namespace cnaui::stage
{
    class Window;

    class WindowEvent : public event::Event
    {
    public:
        static const event::EventType<WindowEvent> ANY;
        static const event::EventType<WindowEvent> WINDOW_SHOWING;
        static const event::EventType<WindowEvent> WINDOW_SHOWN;
        static const event::EventType<WindowEvent> WINDOW_HIDING;
        static const event::EventType<WindowEvent> WINDOW_HIDDEN;
        /// The user asked to close the window; consuming the event keeps it open.
        static const event::EventType<WindowEvent> WINDOW_CLOSE_REQUEST;
        explicit WindowEvent(const event::EventType<WindowEvent>& type) : Event(type) {}
    };
    inline constexpr event::EventType<WindowEvent> WindowEvent::ANY{event::Event::ANY, "WINDOW"};
    inline constexpr event::EventType<WindowEvent> WindowEvent::WINDOW_SHOWING{WindowEvent::ANY, "WINDOW_SHOWING"};
    inline constexpr event::EventType<WindowEvent> WindowEvent::WINDOW_SHOWN{WindowEvent::ANY, "WINDOW_SHOWN"};
    inline constexpr event::EventType<WindowEvent> WindowEvent::WINDOW_HIDING{WindowEvent::ANY, "WINDOW_HIDING"};
    inline constexpr event::EventType<WindowEvent> WindowEvent::WINDOW_HIDDEN{WindowEvent::ANY, "WINDOW_HIDDEN"};
    inline constexpr event::EventType<WindowEvent> WindowEvent::WINDOW_CLOSE_REQUEST{WindowEvent::ANY, "WINDOW_CLOSE_REQUEST"};

    /// Something that shows a scene: a stage or a popup.
    ///
    /// All windows of an application share one native window, the one of the primary stage (or the
    /// game's). Other windows are drawn above its scene and are clipped to it. "Screen" coordinates
    /// are therefore those of the content area of the native window.
    class Window : public event::EventTarget
    {
    public:
        ~Window() override;
        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;

        CNAUI_READ_ONLY_PROPERTY(std::shared_ptr<scene::Scene>, Scene, scene)
        CNAUI_PROPERTY(double, X, x)
        CNAUI_PROPERTY(double, Y, y)
        CNAUI_PROPERTY(double, Width, width)
        CNAUI_PROPERTY(double, Height, height)
        CNAUI_PROPERTY(double, Opacity, opacity)
        CNAUI_READ_ONLY_BOOL_PROPERTY(Showing, showing)
        CNAUI_READ_ONLY_BOOL_PROPERTY(Focused, focused)

        CNAUI_ON_EVENT(Showing, WindowEvent, WINDOW_SHOWING)
        CNAUI_ON_EVENT(Shown, WindowEvent, WINDOW_SHOWN)
        CNAUI_ON_EVENT(Hiding, WindowEvent, WINDOW_HIDING)
        CNAUI_ON_EVENT(Hidden, WindowEvent, WINDOW_HIDDEN)
        CNAUI_ON_EVENT(CloseRequest, WindowEvent, WINDOW_CLOSE_REQUEST)

        virtual void hide();
        /// Fits the window to the preferred size of its content.
        void sizeToScene();
        void buildEventDispatchChain(event::EventDispatchChain& chain) override { chain.append(*this, *this, nullptr); }

        /// @internal
        [[nodiscard]] detail::UiHost* host() const { return host_; }
        void setFocusedInternal(bool focused);
        /// @internal Called by the host when the content area got another size.
        void contentResized(double width, double height);

    protected:
        Window();
        void setSceneInternal(std::shared_ptr<scene::Scene> scene);
        /// Shows the window inside @p host.
        void showIn(detail::UiHost& host, bool main);
        virtual void sceneChanged() {}

        class SceneProperty final : public css::OwnedProperty<std::shared_ptr<scene::Scene>>
        {
        public:
            using OwnedProperty::OwnedProperty;
        };
        template <typename T>
        class Internal final : public css::OwnedProperty<T>
        {
        public:
            using css::OwnedProperty<T>::OwnedProperty;
            void store(T value) { this->storeValue(std::move(value)); }
        };
        SceneProperty scene_;
        std::shared_ptr<scene::Scene> attachedScene_;
        Internal<double> x_, y_, width_, height_;
        css::OwnedProperty<double> opacity_;
        Internal<bool> showing_, focused_;
        bool explicitWidth_ = false, explicitHeight_ = false, resizing_ = false;

    private:
        friend class detail::UiHost;
        void sizeRequested();
        detail::UiHost* host_ = nullptr;
    };
}
