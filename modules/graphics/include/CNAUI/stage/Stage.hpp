// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <string>

#include "CNAUI/stage/Window.hpp"

namespace cnaui::stage
{
    enum class StageStyle { DECORATED, UNDECORATED, TRANSPARENT, UTILITY };
    enum class Modality { NONE, WINDOW_MODAL, APPLICATION_MODAL };

    /// A top-level window.
    ///
    /// The primary stage, passed to Application::start(), is the native window. Every other stage
    /// appears as a framed, movable window inside the primary one.
    class Stage : public Window
    {
    public:
        explicit Stage(StageStyle style = StageStyle::DECORATED);
        ~Stage() override;

        void setScene(std::shared_ptr<scene::Scene> scene) { setSceneInternal(std::move(scene)); }
        [[nodiscard]] beans::property::Property<std::shared_ptr<scene::Scene>>& sceneProperty() { return scene_; }

        void show();
        /// Shows the stage and returns when it has been closed. Only in standalone applications: a
        /// stage inside a game cannot stop the game's loop, so there this throws std::logic_error;
        /// use show() and setOnHidden() instead.
        void showAndWait();
        void close() { hide(); }
        void toFront();

        CNAUI_PROPERTY(std::string, Title, title)
        CNAUI_BOOL_PROPERTY(Resizable, resizable)
        CNAUI_BOOL_PROPERTY(FullScreen, fullScreen)
        CNAUI_BOOL_PROPERTY(Iconified, iconified)
        CNAUI_BOOL_PROPERTY(Maximized, maximized)
        CNAUI_PROPERTY(double, MinWidth, minWidth)
        CNAUI_PROPERTY(double, MinHeight, minHeight)

        void initStyle(StageStyle style);
        [[nodiscard]] StageStyle getStyle() const { return style_; }
        void initModality(Modality modality);
        [[nodiscard]] Modality getModality() const { return modality_; }
        void initOwner(Window* owner);
        [[nodiscard]] Window* getOwner() const { return owner_; }

        /// @internal The stage given to Application::start().
        void makePrimary(detail::UiHost& host) { primaryHost_ = &host; }
        [[nodiscard]] bool isPrimary() const { return primaryHost_ != nullptr; }

    private:
        void requireHidden() const;
        css::OwnedProperty<std::string> title_;
        css::OwnedProperty<bool> resizable_, fullScreen_, iconified_, maximized_;
        css::OwnedProperty<double> minWidth_, minHeight_;
        StageStyle style_;
        Modality modality_ = Modality::NONE;
        Window* owner_ = nullptr;
        detail::UiHost* primaryHost_ = nullptr;
    };
}
