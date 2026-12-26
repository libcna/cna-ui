// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "CNAUI/detail/TouchInput.hpp"
#include "CNAUI/detail/render/DrawList.hpp"
#include "CNAUI/scene/Cursor.hpp"
#include "CNAUI/scene/input/InputEvents.hpp"

namespace cnaui::scene
{
    class Scene;
}
namespace cnaui::stage
{
    class PopupWindow;
    class Stage;
    class Window;
}

namespace cnaui::detail
{
    class UiHost;

    /// A further native window with a host of its own, opened by HostPlatform::openWindow(). It is hidden
    /// at first. Destroying it closes it.
    class NativeWindow
    {
    public:
        virtual ~NativeWindow() = default;
        [[nodiscard]] virtual UiHost& host() = 0;
        virtual void show() = 0;
        /// Takes the window off the screen at once. The object may go later.
        virtual void close() = 0;
    };
    struct NativeWindowRequest
    {
        std::string title;
        bool decorated = true;
        bool resizable = true;
        /// The native window of the stage that owns the new one; nullptr without an owner.
        UiHost* owner = nullptr;
        bool modal = false;
    };

    /// What a native window (or a game) does for the user interface inside it. Every method has a
    /// harmless default, because a game keeps control over its window.
    class HostPlatform
    {
    public:
        virtual ~HostPlatform() = default;
        virtual void setTitle(const std::string& title) { (void)title; }
        virtual void setContentSize(double width, double height)
        {
            (void)width;
            (void)height;
        }
        virtual void setResizable(bool resizable) { (void)resizable; }
        /// Returns whether the platform does that.
        virtual bool setFullScreen(bool fullScreen)
        {
            (void)fullScreen;
            return false;
        }
        virtual void setIconified(bool iconified) { (void)iconified; }
        /// Shows or removes the frame that the window system draws around the native window.
        virtual void setDecorated(bool decorated) { (void)decorated; }
        /// Moves the content of the native window to a place on the desktop. False when the platform cannot.
        virtual bool setPosition(double x, double y)
        {
            (void)x;
            (void)y;
            return false;
        }
        /// Where the content of the native window is on the desktop, if the platform can tell.
        [[nodiscard]] virtual std::optional<geometry::Point2D> position() const { return std::nullopt; }
        /// The monitor that the native window is on, in desktop coordinates, if the platform can tell.
        [[nodiscard]] virtual std::optional<geometry::Bounds> monitorBounds() const { return std::nullopt; }
        /// A monitor of the desktop.
        struct Monitor
        {
            geometry::Bounds bounds; ///< in desktop coordinates
            double scale = 1;        ///< device pixels per unit
            std::optional<geometry::Bounds> visual = std::nullopt; ///< without panels and docks, if the platform tells
        };
        /// The part of the monitor of this window that panels and docks leave free; the whole monitor if nobody tells.
        [[nodiscard]] std::optional<geometry::Bounds> workArea() const
        {
            const auto all = monitorBounds();
            if (all)
                for (const auto& monitor : monitors())
                    if (monitor.bounds == *all && monitor.visual)
                        return monitor.visual;
            return all;
        }
        /// All monitors, the primary one first; none if the platform cannot tell.
        [[nodiscard]] virtual std::vector<Monitor> monitors() const { return {}; }
        /// Puts the native window above the others and gives it the focus.
        virtual void toFront() {}
        /// The picture of the native window in task bars and the like; no pixels for that of the platform.
        /// @param pixels as in a texture: premultiplied, row by row.
        virtual void setIcon(int width, int height, const std::vector<Pixel>& pixels)
        {
            (void)width;
            (void)height;
            (void)pixels;
        }
        /// Keeps the native window above those of other applications.
        virtual void setAlwaysOnTop(bool onTop) { (void)onTop; }
        /// Lets what is below the native window shine through; 1 is opaque.
        virtual void setOpacity(double opacity) { (void)opacity; }
        /// The sizes of the content that the user may give the native window; 0 for no limit.
        virtual void setSizeLimits(double minWidth, double minHeight, double maxWidth, double maxHeight)
        {
            (void)minWidth;
            (void)minHeight;
            (void)maxWidth;
            (void)maxHeight;
        }
        /// Whether the platform shows the windows of UiHost::overhangs() in native windows of their own, so
        /// that popups may reach beyond the native window of their stage.
        [[nodiscard]] virtual bool showsOverhangs() const { return false; }
        /// A further native window; nullptr when the platform has only one, as inside a game.
        [[nodiscard]] virtual std::unique_ptr<NativeWindow> openWindow(const NativeWindowRequest& request)
        {
            (void)request;
            return nullptr;
        }
        /// The size of the monitor, while there is no window yet.
        [[nodiscard]] virtual std::pair<double, double> monitorSize() const { return {0, 0}; }
        /// @param cursor nullptr if nothing in the scene has one.
        virtual void setCursor(const scene::Cursor& cursor) { (void)cursor; }
        /// Text input is wanted at @p area (host coordinates), or not at all.
        virtual void setTextInput(const std::optional<geometry::Bounds>& area) { (void)area; }
        /// Runs one whole frame, with input and drawing, while the caller waits for something. False
        /// when the platform cannot do that, because the frames are not its own.
        virtual bool runNestedFrame() { return false; }
        /// The main window was hidden.
        virtual void mainWindowHidden() {}
    };

    /// Composes the windows of one native window: the main scene and everything above it.
    /// It routes input to them and turns them into one DrawList. Knows nothing about CNA.
    class UiHost
    {
    public:
        explicit UiHost(HostPlatform& platform) : platform_(platform) {}
        ~UiHost();
        UiHost(const UiHost&) = delete;
        UiHost& operator=(const UiHost&) = delete;

        [[nodiscard]] HostPlatform& platform() const { return platform_; }
        /// @param scale device pixels per unit.
        void resize(double width, double height, double scale = 1.0);
        [[nodiscard]] double width() const { return width_; }
        [[nodiscard]] double height() const { return height_; }
        [[nodiscard]] double scale() const { return scale_; }
        void setFocused(bool focused);

        /// Brings all scenes up to date. Call once per frame before frame().
        void pulse();
        /// The picture; painted again only when something changed.
        [[nodiscard]] const DrawList& frame();
        /// Whether the renderer of frame() lights shapes in space itself (DrawList::litMeshes, decision 19).
        void setMeshesLitByRenderer(bool lit) { list_.litMeshes = lit; }
        [[nodiscard]] std::uint64_t frameNumber() const { return frameNumber_; }
        /// Whether frame() will paint again.
        [[nodiscard]] bool isFrameNeeded() const { return dirty_; }
        /// A window above the main one that reaches beyond the native window, as a menu of a small dialog.
        struct Overhang
        {
            const stage::Window* window;
            geometry::Bounds bounds; ///< in host coordinates
            DrawList picture;        ///< of the window alone, the corner of its bounds at the origin
        };
        /// These windows as of the last frame(). The platform shows them, if it can: see
        /// HostPlatform::showsOverhangs().
        [[nodiscard]] const std::vector<Overhang>& overhangs() const { return overhangs_; }

        using Point2D = geometry::Point2D;
        using Modifiers = scene::input::Modifiers;
        /// Input in host coordinates. The result tells whether the user interface used it.
        /// @{
        bool mouseMoved(Point2D p, const Modifiers& modifiers = {});
        bool mousePressed(Point2D p, scene::input::MouseButton button = scene::input::MouseButton::PRIMARY, const Modifiers& modifiers = {});
        bool mouseReleased(Point2D p, scene::input::MouseButton button = scene::input::MouseButton::PRIMARY, const Modifiers& modifiers = {});
        void mouseLeft();
        /// All fingers on the screen, whenever one of them moves, comes or leaves; those that leave a last time.
        bool touched(std::vector<TouchInput> fingers, const Modifiers& modifiers = {});
        bool scrolled(Point2D p, double deltaX, double deltaY, const Modifiers& modifiers = {});
        bool keyPressed(scene::input::KeyCode code, const Modifiers& modifiers = {});
        bool keyReleased(scene::input::KeyCode code, const Modifiers& modifiers = {});
        bool keyTyped(const std::string& text, const Modifiers& modifiers = {});
        /// @param caret, selected byte offset and length of the part of the composed text that is being converted.
        bool textComposed(const std::string& text, int caret, int selected = 0);
        /// @}
        /// Whether the pointer is over a node or a popup, or a button pressed there is still held.
        [[nodiscard]] bool wantsMouse(Point2D p) const;
        /// Whether a node has the focus and uses the keyboard.
        [[nodiscard]] bool wantsKeyboard() const;

        /// Files from another application, dropped on the window at once.
        bool filesDropped(Point2D p, const std::vector<std::string>& files);
        /// Whether a drag-and-drop gesture is going on.
        [[nodiscard]] bool isDragging() const;

        /// The user wants to close the native window. False when the application refused.
        bool closeRequested();
        /// The native window was moved by the user or by the window system.
        void nativeMoved(Point2D position);
        /// The native window was minimized or brought back by the user or by the window system.
        void nativeIconified(bool iconified);
        /// Whether the main window is taking over the state of the native one, which then needs no telling.
        [[nodiscard]] bool isFollowingNative() const { return followingNative_; }
        /// Where the content of the native window is on the desktop: the place of the main window. Places of
        /// windows and "screen" coordinates of events count from the same corner as this.
        [[nodiscard]] Point2D screenOrigin() const;
        /// The host of a modal stage in another native window that keeps input away from this one, or nullptr. Only a
        /// modal stage shown after this one's window blocks it, as in JavaFX.
        [[nodiscard]] UiHost* blocker() const;

        /// Called by the windows. @{
        void add(stage::Window& window, bool main);
        void remove(stage::Window& window);
        void raise(stage::Window& window);
        void lower(stage::Window& window);
        [[nodiscard]] stage::Window* mainWindow() const { return main_; }
        [[nodiscard]] const std::vector<stage::Window*>& layers() const { return layers_; }
        void requestFrame() { dirty_ = true; }
        /// The picture of the user interface stays, but a DevicePicture in it has changed: it is drawn once more.
        void requestRedraw() { ++frameNumber_; }
        /// The main window has another place: the other windows of the host go with it, and so does the
        /// native window.
        void mainMoved();
        /// The host whose window has the focus, or the one created last; nullptr without any.
        [[nodiscard]] static UiHost* current();
        /// The same, or a host whose first window is still to come.
        [[nodiscard]] static UiHost* currentOrNext();
        void announce();
        /// @}
        /// The frame around stages other than the main one.
        [[nodiscard]] static geometry::Insets frameInsets(const stage::Window& window);

    private:
        [[nodiscard]] std::vector<stage::Window*> windows() const; ///< from the bottom to the top
        [[nodiscard]] Point2D origin(const stage::Window& window) const;
        [[nodiscard]] geometry::Bounds outerBounds(const stage::Window& window) const;
        [[nodiscard]] stage::Window* windowAt(Point2D p) const;
        [[nodiscard]] stage::Window* activeWindow() const;
        [[nodiscard]] stage::Stage* modalStage() const;
        void updateFocus();
        void moveFocusOfMouse(stage::Window* window);
        void paintFrame(class Painter& painter, const stage::Window& window) const;
        void keepOnTop();
        [[nodiscard]] bool isAlive(const stage::Window* window) const;

        void showMnemonics(bool shown);
        void moveGesture(Point2D p, const Modifiers& modifiers);
        void takeGesture(scene::Scene& scene);

        HostPlatform& platform_;
        Point2D lastOrigin_;         ///< screenOrigin() when the other windows were placed
        bool followingNative_ = false; ///< the main window is taking the place of the native one
        std::shared_ptr<class DragGesture> gesture_;
        Point2D mouse_;
        stage::Window* main_ = nullptr;
        std::vector<stage::Window*> layers_;
        double width_ = 0, height_ = 0, scale_ = 1;
        bool focused_ = false;
        std::uint64_t shownOrder_ = 0; ///< when the main window was shown: a later one has a larger number
        bool dirty_ = true;
        std::uint64_t frameNumber_ = 0;
        DrawList list_;
        std::vector<Overhang> overhangs_;
        void paintWindow(class Painter& painter, const stage::Window& window, const stage::Stage* modal) const;
        stage::Window* mouseWindow_ = nullptr;   ///< the pointer is above it
        stage::Window* captureWindow_ = nullptr; ///< a button was pressed there
        /// The edges of a stage at p that resize it: -1 left or top, 1 right or bottom.
        struct Edges
        {
            int x = 0, y = 0;
            [[nodiscard]] bool any() const { return x != 0 || y != 0; }
        };
        [[nodiscard]] Edges edgesAt(const stage::Window& window, Point2D p) const;
        [[nodiscard]] Edges hoveredEdges() const;
        void dragStage(Point2D p);
        stage::Stage* movedStage_ = nullptr;     ///< dragged by its title bar or its edges
        Edges movedEdges_;
        geometry::Bounds movedFrom_;             ///< its place when an edge was pressed
        Point2D moveOffset_;
        bool swallowRelease_ = false;
        scene::Cursor cursor_;
        stage::Window* touchWindow_ = nullptr; ///< under the first finger, for all of them
        std::optional<geometry::Bounds> textArea_;
    };
}
