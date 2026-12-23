// SPDX-License-Identifier: MIT
#pragma once

#include <any>
#include <map>
#include <memory>
#include <string>
#include <utility>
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
        /// As in JavaFX; the window that the event is fired at becomes the source anyway.
        WindowEvent(const Window& source, const event::EventType<WindowEvent>& type) : Event(type) { (void)source; }
        WindowEvent(const std::shared_ptr<Window>& source, const event::EventType<WindowEvent>& type) : Event(type) { (void)source; }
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

        /// Device pixels per unit, set by the user's desktop or the game.
        CNAUI_READ_ONLY_PROPERTY(double, OutputScaleX, outputScaleX)
        CNAUI_READ_ONLY_PROPERTY(double, OutputScaleY, outputScaleY)
        CNAUI_PROPERTY(std::any, UserData, userData)
        /// Data of the application or of extensions.
        [[nodiscard]] std::map<std::string, std::any>& getProperties() { return properties_; }
        [[nodiscard]] bool hasProperties() const { return !properties_.empty(); }
        /// The windows that are showing, popups included. Only for reading.
        [[nodiscard]] static collections::ObservableList<Window*>& getWindows();

        CNAUI_ON_EVENT(Showing, WindowEvent, WINDOW_SHOWING)
        CNAUI_ON_EVENT(Shown, WindowEvent, WINDOW_SHOWN)
        CNAUI_ON_EVENT(Hiding, WindowEvent, WINDOW_HIDING)
        CNAUI_ON_EVENT(Hidden, WindowEvent, WINDOW_HIDDEN)
        CNAUI_ON_EVENT(CloseRequest, WindowEvent, WINDOW_CLOSE_REQUEST)
        /// A WINDOW_CLOSE_REQUEST that nobody consumes hides the window, so that an application can fire one itself.
        event::Event* dispatchEvent(event::Event& event, event::EventDispatchChain& tail) override;

        virtual void hide();
        /// Fits the window to the preferred size of its content.
        void sizeToScene();
        /// Moves a stage with a native window to the middle of the monitor, and any other window to the middle
        /// of the native window that it is in.
        void centerOnScreen();
        /// Brings the window above the others, which gives it the focus.
        void requestFocus();
        using EventTarget::eventDispatcherProperty;
        using EventTarget::getEventDispatcher;
        using EventTarget::setEventDispatcher;
        void buildEventDispatchChain(event::EventDispatchChain& chain) override { chain.prepend(*this, nullptr); }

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
        /// Called in a frame before the scene is laid out again.
        virtual void aboutToLayOut() {}
        /// The size nearest to the given one that the window may have.
        [[nodiscard]] virtual std::pair<double, double> limitSize(double width, double height) const { return {width, height}; }
        void sizeRequested();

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
        Internal<double> outputScaleX_, outputScaleY_;
        css::OwnedProperty<std::any> userData_;
        std::map<std::string, std::any> properties_;
        bool explicitWidth_ = false, explicitHeight_ = false, resizing_ = false;

    private:
        /// Shows or hides in earnest. isShowing() tells the new state already; the listeners of the property come last.
        void showingChanged();
        bool showMain_ = false; ///< whether the window that is being shown is the main one of its host
        friend class detail::UiHost;
        void moved();
        void setOutputScale(double scale);
        detail::UiHost* host_ = nullptr;
    };
}
