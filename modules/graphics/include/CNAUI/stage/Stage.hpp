// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <optional>
#include <string>

#include "CNAUI/stage/Window.hpp"

namespace cnaui::detail
{
    class NativeWindow;
}

namespace cnaui::stage
{
    class PopupWindow;
    enum class StageStyle { DECORATED, UNDECORATED, TRANSPARENT, UTILITY, UNIFIED };
    enum class Modality { NONE, WINDOW_MODAL, APPLICATION_MODAL };

    /// A top-level window.
    ///
    /// The primary stage, passed to Application::start(), is the native window of the application. Another
    /// stage gets a native window of its own where the platform has them, as in a standalone application
    /// on a desktop. Elsewhere, as inside a game, it appears as a framed, movable window inside the
    /// primary one.
    ///
    /// A stage that was made with std::make_shared keeps itself alive from show() until it is hidden, as a window
    /// of JavaFX that is showing is not collected: `auto dialog = std::make_shared<Stage>(); ... dialog->show();`
    /// needs nobody to hold it. A stage that is a local variable or a member is hidden when it is destroyed.
    class Stage : public Window, public std::enable_shared_from_this<Stage>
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
        void hide() override;
        void close() { hide(); }
        void toFront();
        /// Puts the stage below the others, above the primary one.
        void toBack();

        CNAUI_PROPERTY(std::string, Title, title)
        CNAUI_BOOL_PROPERTY(Resizable, resizable)
        CNAUI_BOOL_PROPERTY(FullScreen, fullScreen)
        CNAUI_BOOL_PROPERTY(Iconified, iconified)
        CNAUI_BOOL_PROPERTY(Maximized, maximized)
        CNAUI_PROPERTY(double, MinWidth, minWidth)
        CNAUI_PROPERTY(double, MinHeight, minHeight)
        /// The size limits hold for what the application and, except for the primary stage, the user
        /// asks for: CNA has no limits for native windows.
        CNAUI_PROPERTY(double, MaxWidth, maxWidth)
        CNAUI_PROPERTY(double, MaxHeight, maxHeight)
        /// The keys that end the full screen mode; Escape unless set. KeyCombination::NO_MATCH: none.
        CNAUI_PROPERTY(scene::input::KeyCombination, FullScreenExitKeyCombination, fullScreenExitKey)

        /// Shown for some seconds when the primary stage becomes full screen. Unset: how to leave that
        /// mode; empty: nothing.
        CNAUI_PROPERTY(std::optional<std::string>, FullScreenExitHint, fullScreenExitHint)
        /// Keeps the stage above the others. The primary one is always below them, and its native
        /// window cannot be kept above those of other applications.
        CNAUI_BOOL_PROPERTY(AlwaysOnTop, alwaysOnTop)
        /// The largest one is the picture of a native window; the first one is shown in the title bar of a
        /// stage inside a window.
        [[nodiscard]] collections::ObservableList<std::shared_ptr<scene::image::Image>>& getIcons() { return icons_; }
        [[nodiscard]] const collections::ObservableList<std::shared_ptr<scene::image::Image>>& getIcons() const { return icons_; }

        void initStyle(StageStyle style);
        [[nodiscard]] StageStyle getStyle() const { return style_; }
        void initModality(Modality modality);
        [[nodiscard]] Modality getModality() const { return modality_; }
        void initOwner(Window* owner);
        [[nodiscard]] Window* getOwner() const { return owner_; }

        /// @internal The stage given to Application::start().
        void makePrimary(detail::UiHost& host);
        [[nodiscard]] bool isPrimary() const { return primaryHost_ != nullptr; }
        /// @internal Whether the stage has a native window of its own, as opposed to a place inside one.
        [[nodiscard]] bool isNative() const { return primaryHost_ != nullptr || nativeWindow_ != nullptr; }

    protected:
        [[nodiscard]] std::pair<double, double> limitSize(double width, double height) const override;

    private:
        void requireHidden() const;
        void limitsChanged();
        void iconsChanged();
        void maximize();
        void enterFullScreen();
        css::OwnedProperty<std::string> title_;
        css::OwnedProperty<bool> resizable_, fullScreen_, iconified_, maximized_;
        css::OwnedProperty<double> minWidth_, minHeight_, maxWidth_, maxHeight_;
        css::OwnedProperty<scene::input::KeyCombination> fullScreenExitKey_;
        css::OwnedProperty<std::optional<std::string>> fullScreenExitHint_;
        css::OwnedProperty<bool> alwaysOnTop_;
        collections::ObservableList<std::shared_ptr<scene::image::Image>> icons_;
        std::shared_ptr<Stage> shownSelf_; ///< while showing, if the stage is owned by shared pointers
        std::shared_ptr<PopupWindow> exitHint_;
        util::ScopedSubscription exitHintEnd_, exitHintPlace_;
        geometry::Bounds restored_; ///< where a maximized stage goes back to
        StageStyle style_;
        Modality modality_ = Modality::NONE;
        Window* owner_ = nullptr;
        detail::UiHost* primaryHost_ = nullptr;
        std::unique_ptr<detail::NativeWindow> nativeWindow_; ///< of a stage other than the primary one, while it is shown
    };
}
