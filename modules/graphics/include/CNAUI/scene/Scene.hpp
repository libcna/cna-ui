// SPDX-License-Identifier: MIT
#pragma once

#include <any>
#include <chrono>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "CNAUI/collections/ObservableMap.hpp"
#include "CNAUI/detail/TouchInput.hpp"
#include "CNAUI/scene/SceneAntialiasing.hpp"
#include "CNAUI/scene/input/PickResult.hpp"
#include "CNAUI/scene/Parent.hpp"
#include "CNAUI/scene/input/KeyCombination.hpp"
#include "CNAUI/scene/input/Mnemonic.hpp"

namespace cnaui::detail
{
    class TouchGestures;
}
namespace cnaui::stage
{
    class Window;
}
namespace cnaui::detail
{
    class DragGesture;
    class StyleEngine;
    class UiHost;
}

namespace cnaui::scene
{
    class Camera;
    enum class Direction { NEXT, PREVIOUS, UP, DOWN, LEFT, RIGHT };

    /// The content of a window: a tree of nodes with style sheets, focus and input handling.
    class Scene : public event::EventTarget, public std::enable_shared_from_this<Scene>
    {
    public:
        /// @param width, height negative: as large as the root wants to be.
        explicit Scene(std::shared_ptr<Parent> root, double width = -1, double height = -1, const paint::Paint& fill = paint::Color::WHITE);
        /// With a depth buffer, so that what is nearer covers what is farther, whatever the order of drawing.
        Scene(std::shared_ptr<Parent> root, double width, double height, bool depthBuffer, SceneAntialiasing antiAliasing = SceneAntialiasing::DISABLED);
        ~Scene() override;
        Scene(const Scene&) = delete;
        Scene& operator=(const Scene&) = delete;

        CNAUI_PROPERTY(std::shared_ptr<Parent>, Root, root)
        CNAUI_PROPERTY(paint::Paint, Fill, fill)
        CNAUI_PROPERTY(Cursor, Cursor, cursor)
        /// Where the scene begins in its window: below the title bar of a stage inside the primary one.
        CNAUI_READ_ONLY_PROPERTY(double, X, x)
        CNAUI_READ_ONLY_PROPERTY(double, Y, y)
        CNAUI_READ_ONLY_PROPERTY(double, Width, width)
        CNAUI_READ_ONLY_PROPERTY(double, Height, height)
        CNAUI_READ_ONLY_PROPERTY(stage::Window*, Window, window)
        /// The node that has the focus. Its listeners are told last, when the nodes know of the change already.
        [[nodiscard]] const beans::property::ReadOnlyProperty<Node*>& focusOwnerProperty() const { return focusOwner_; }
        [[nodiscard]] beans::property::ReadOnlyProperty<Node*>& focusOwnerProperty() { return focusOwner_; }
        [[nodiscard]] Node* getFocusOwner() const { return currentOwner_; }
        /// The direction of nodes that inherit it. INHERIT is LEFT_TO_RIGHT, or in a popup the direction of its owner.
        CNAUI_PROPERTY(geometry::NodeOrientation, NodeOrientation, nodeOrientation)
        CNAUI_READ_ONLY_PROPERTY(geometry::NodeOrientation, EffectiveNodeOrientation, effectiveNodeOrientation)
        /// @internal
        void setInheritedOrientation(geometry::NodeOrientation orientation);
        /// See Parent::getStylesheets().
        [[nodiscard]] collections::ObservableList<std::string>& getStylesheets() { return stylesheets_; }
        /// Replaces the default style sheet of the application for this scene; empty: it does not.
        CNAUI_PROPERTY(std::string, UserAgentStylesheet, userAgentStylesheet)
        [[nodiscard]] SceneAntialiasing getAntiAliasing() const { return antiAliasing_; }
        [[nodiscard]] bool isDepthBuffer() const { return depthBuffer_; }
        /// The camera that the scene is seen through; none: a ParallelCamera.
        CNAUI_PROPERTY(std::shared_ptr<Camera>, Camera, camera)
        /// Actions for keys that no node consumed.
        /// What runs for a combination of keys that no node has used: `getAccelerators().put(KeyCodeCombination(KeyCode::S,
        /// KeyCombination::SHORTCUT_DOWN), [save] { save->fire(); })`.
        [[nodiscard]] collections::ObservableMap<input::KeyCombination, std::function<void()>>& getAccelerators() { return accelerators_; }
        using MnemonicPtr = std::shared_ptr<input::Mnemonic>;
        /// Keys that activate a node if no node consumed them. Several nodes with the same keys get the
        /// focus one after the other instead.
        void addMnemonic(MnemonicPtr mnemonic);
        void removeMnemonic(const MnemonicPtr& mnemonic);
        [[nodiscard]] const std::map<input::KeyCombination, std::vector<MnemonicPtr>>& getMnemonics() const { return mnemonics_; }
        CNAUI_PROPERTY(std::any, UserData, userData)
        /// Data of the application or of extensions.
        [[nodiscard]] std::map<std::string, std::any>& getProperties() { return properties_; }
        [[nodiscard]] bool hasProperties() const { return !properties_.empty(); }
        [[nodiscard]] NodePtr lookup(const std::string& selector) const { return getRoot()->lookup(selector); }
        template <typename T>
        [[nodiscard]] std::shared_ptr<T> lookup(const std::string& selector) const
        {
            return std::dynamic_pointer_cast<T>(lookup(selector));
        }

        CNAUI_ON_EVENT(MouseClicked, input::MouseEvent, MOUSE_CLICKED)
        CNAUI_ON_EVENT(MousePressed, input::MouseEvent, MOUSE_PRESSED)
        CNAUI_ON_EVENT(MouseReleased, input::MouseEvent, MOUSE_RELEASED)
        CNAUI_ON_EVENT(MouseMoved, input::MouseEvent, MOUSE_MOVED)
        CNAUI_ON_EVENT(MouseDragged, input::MouseEvent, MOUSE_DRAGGED)
        CNAUI_ON_EVENT(MouseEntered, input::MouseEvent, MOUSE_ENTERED)
        CNAUI_ON_EVENT(MouseExited, input::MouseEvent, MOUSE_EXITED)
        CNAUI_ON_EVENT(DragDetected, input::MouseEvent, DRAG_DETECTED)
        CNAUI_ON_EVENT(DragEntered, input::DragEvent, DRAG_ENTERED)
        CNAUI_ON_EVENT(DragExited, input::DragEvent, DRAG_EXITED)
        CNAUI_ON_EVENT(DragOver, input::DragEvent, DRAG_OVER)
        CNAUI_ON_EVENT(DragDropped, input::DragEvent, DRAG_DROPPED)
        CNAUI_ON_EVENT(DragDone, input::DragEvent, DRAG_DONE)
        CNAUI_ON_EVENT(MouseDragEntered, input::MouseDragEvent, MOUSE_DRAG_ENTERED)
        CNAUI_ON_EVENT(MouseDragExited, input::MouseDragEvent, MOUSE_DRAG_EXITED)
        CNAUI_ON_EVENT(MouseDragOver, input::MouseDragEvent, MOUSE_DRAG_OVER)
        CNAUI_ON_EVENT(MouseDragReleased, input::MouseDragEvent, MOUSE_DRAG_RELEASED)
        CNAUI_ON_EVENT(Scroll, input::ScrollEvent, SCROLL)
        CNAUI_ON_EVENT(ScrollStarted, input::ScrollEvent, SCROLL_STARTED)
        CNAUI_ON_EVENT(ScrollFinished, input::ScrollEvent, SCROLL_FINISHED)
        CNAUI_ON_EVENT(TouchPressed, input::TouchEvent, TOUCH_PRESSED)
        CNAUI_ON_EVENT(TouchMoved, input::TouchEvent, TOUCH_MOVED)
        CNAUI_ON_EVENT(TouchReleased, input::TouchEvent, TOUCH_RELEASED)
        CNAUI_ON_EVENT(TouchStationary, input::TouchEvent, TOUCH_STATIONARY)
        CNAUI_ON_EVENT(ZoomStarted, input::ZoomEvent, ZOOM_STARTED)
        CNAUI_ON_EVENT(Zoom, input::ZoomEvent, ZOOM)
        CNAUI_ON_EVENT(ZoomFinished, input::ZoomEvent, ZOOM_FINISHED)
        CNAUI_ON_EVENT(RotationStarted, input::RotateEvent, ROTATION_STARTED)
        CNAUI_ON_EVENT(Rotate, input::RotateEvent, ROTATE)
        CNAUI_ON_EVENT(RotationFinished, input::RotateEvent, ROTATION_FINISHED)
        CNAUI_ON_EVENT(SwipeLeft, input::SwipeEvent, SWIPE_LEFT)
        CNAUI_ON_EVENT(SwipeRight, input::SwipeEvent, SWIPE_RIGHT)
        CNAUI_ON_EVENT(SwipeUp, input::SwipeEvent, SWIPE_UP)
        CNAUI_ON_EVENT(SwipeDown, input::SwipeEvent, SWIPE_DOWN)
        CNAUI_ON_EVENT(ContextMenuRequested, input::ContextMenuEvent, CONTEXT_MENU_REQUESTED)
        CNAUI_ON_EVENT(InputMethodTextChanged, input::InputMethodEvent, INPUT_METHOD_TEXT_CHANGED)
        CNAUI_ON_EVENT(KeyPressed, input::KeyEvent, KEY_PRESSED)
        CNAUI_ON_EVENT(KeyReleased, input::KeyEvent, KEY_RELEASED)
        CNAUI_ON_EVENT(KeyTyped, input::KeyEvent, KEY_TYPED)

        /// Begins a drag-and-drop gesture. Only for handlers of DRAG_DETECTED, which must put
        /// something on the dragboard; otherwise the gesture does not begin.
        template <typename... Mode>
            requires(std::convertible_to<Mode, input::TransferMode> && ...)
        input::Dragboard& startDragAndDrop(Mode... modes)
        {
            return beginDrag({input::TransferMode(modes)...});
        }
        template <std::size_t N>
        input::Dragboard& startDragAndDrop(const std::array<input::TransferMode, N>& modes)
        {
            return beginDrag({modes.begin(), modes.end()});
        }
        /// Sends MouseDragEvents to the nodes below the pointer until the button is released. Only for
        /// handlers of DRAG_DETECTED.
        void startFullDrag();

        void buildEventDispatchChain(event::EventDispatchChain& chain) override;
        using EventTarget::eventDispatcherProperty;
        using EventTarget::getEventDispatcher;
        using EventTarget::setEventDispatcher;
        [[nodiscard]] geometry::Point2D sceneToScreen(geometry::Point2D p) const;

        /// Moves the focus from @p from (or the focus owner). False when there is nowhere to go.
        bool traverse(Direction direction, Node* from = nullptr);

        /// @name Used by the window that shows the scene
        /// @{
        /// Brings styles and layout up to date.
        void pulse();
        /// Whether something changed since the last call of paint().
        [[nodiscard]] bool isFrameNeeded() const { return frameNeeded_; }
        void requestFrame() { frameNeeded_ = true; }
        /// Runs @p listener each time before or after the scene is laid out.
        util::Subscription addPreLayoutPulseListener(std::function<void()> listener) { return preLayout_.add(std::move(listener)); }
        util::Subscription addPostLayoutPulseListener(std::function<void()> listener) { return postLayout_.add(std::move(listener)); }
        void removePreLayoutPulseListener(util::Subscription listener) { listener.unsubscribe(); }
        void removePostLayoutPulseListener(util::Subscription listener) { listener.unsubscribe(); }
        /// A picture of the scene as it looks now, drawn into @p image if there is one.
        std::shared_ptr<image::WritableImage> snapshot(std::shared_ptr<image::WritableImage> image = nullptr);
        /// Calls @p callback with the picture after the events that are waiting now.
        template <std::invocable<const SnapshotResult<Scene>&> F>
        void snapshot(F callback, std::shared_ptr<image::WritableImage> image)
        {
            snapshotLater(std::move(callback), std::move(image));
        }
        void paint(detail::Painter& painter);
        void resize(double width, double height);
        /// Sizes a scene without a given size to its content.
        void initializeSize();

        using Modifiers = input::Modifiers;
        /// These return whether a node reacted to the input; see docs/architecture/cna-integration.md.
        bool mouseMoved(geometry::Point2D p, const Modifiers& modifiers);
        bool mousePressed(geometry::Point2D p, input::MouseButton button, const Modifiers& modifiers);
        bool mouseReleased(geometry::Point2D p, input::MouseButton button, const Modifiers& modifiers);
        void mouseLeft();
        /// The fingers on the screen, those that have just left it included.
        bool touched(const std::vector<detail::TouchInput>& fingers, const Modifiers& modifiers);
        bool scrolled(geometry::Point2D p, double deltaX, double deltaY, const Modifiers& modifiers);
        bool keyPressed(input::KeyCode code, const Modifiers& modifiers);
        bool keyReleased(input::KeyCode code, const Modifiers& modifiers);
        bool keyTyped(const std::string& text, const Modifiers& modifiers);
        bool textComposed(const std::string& text, int caret, int selected = 0);
        /// Whether a point is on a node, that is not on the empty background.
        [[nodiscard]] bool isOverNode(geometry::Point2D p) const;
        /// @internal The innermost node at a point that is not disabled.
        [[nodiscard]] Node* pickNode(geometry::Point2D p) const { return pick(p); }
        /// @internal The width and height the scene was made with; negative where they follow the root.
        [[nodiscard]] double getUserWidth() const { return userWidth_; }
        [[nodiscard]] double getUserHeight() const { return userHeight_; }
        /// @internal What a pointer at @p p has below it.
        [[nodiscard]] input::PickResult pickResult(geometry::Point2D p) const;
        /// @internal Where in the scene a ray through @p p meets what is below it, when the scene is picked along rays.
        [[nodiscard]] std::optional<geometry::Point3D> pointInSpace(geometry::Point2D p) const;
        /// The same as isOverNode() including containers without a background.
        [[nodiscard]] bool isOverAnyNode(geometry::Point2D p) const { return pick(p) != nullptr; }
        [[nodiscard]] bool isMouseButtonDown() const { return buttons_.any(); }
        [[nodiscard]] Cursor currentCursor() const;
        void setWindowFocused(bool focused);
        /// @}

        /// @internal A scene above a game: without its fill and the background of the root, and the
        /// keyboard belongs to the game until the user clicks a control. The root has the
        /// pseudo-class `overlay`.
        void setOverlay(bool overlay);
        [[nodiscard]] bool isOverlay() const { return overlay_; }
        /// @internal
        [[nodiscard]] detail::StyleEngine& styleEngine() { return *styleEngine_; }
        void requestFocus(Node* node);
        void checkFocusOwner() { focusCheckNeeded_ = true; requestFrame(); }
        void forget(Node& node);
        void setMnemonicsShown(bool shown);
        [[nodiscard]] bool hasParentStylesheets() const;
        void setPositionInternal(double x, double y)
        {
            x_.store(x);
            y_.store(y);
        }
        void setWindowInternal(stage::Window* window) { window_.store(window); }
        input::Dragboard& beginDrag(const std::shared_ptr<event::EventTarget>& source, std::optional<std::set<input::TransferMode>> modes);
        /// @internal The gesture that a handler of the last mouse event has begun, once.
        [[nodiscard]] std::shared_ptr<detail::DragGesture> takeGesture();

    private:
        void snapshotLater(std::function<void(const SnapshotResult<Scene>&)> callback, std::shared_ptr<image::WritableImage> image);
        friend class detail::DragGesture;
        void detectDrag(Node* target, const Modifiers& modifiers);
        input::Dragboard& beginDrag(std::set<input::TransferMode> modes) { return beginDrag(shared_from_this(), std::move(modes)); }
        template <typename T>
        class Internal final : public css::OwnedProperty<T>
        {
        public:
            using css::OwnedProperty<T>::OwnedProperty;
            void store(T value) { this->storeValue(std::move(value)); }
        };
        using WeakNode = std::weak_ptr<Node>;
        void updateOrientation();
        geometry::NodeOrientation inheritedOrientation_ = geometry::NodeOrientation::LEFT_TO_RIGHT;
        css::OwnedProperty<geometry::NodeOrientation> nodeOrientation_{this, "nodeOrientation", geometry::NodeOrientation::INHERIT, [this] { updateOrientation(); }};
        css::StoredProperty<geometry::NodeOrientation> effectiveNodeOrientation_{this, "effectiveNodeOrientation", geometry::NodeOrientation::LEFT_TO_RIGHT};
        std::shared_ptr<detail::TouchGestures> touches_;

        void rootChanged();
        void stylesheetsChanged();
        [[nodiscard]] Node* pick(geometry::Point2D p) const;
        [[nodiscard]] static std::vector<Node*> chainOf(Node* node);
        void updateHover(geometry::Point2D p, const Modifiers& modifiers);
        [[nodiscard]] input::MouseEvent mouseEvent(const event::EventType<input::MouseEvent>& type, geometry::Point2D p, input::MouseButton button, const Modifiers& modifiers) const;
        bool send(Node* target, event::Event& event);
        void setButton(input::MouseButton button, bool down);
        void changeFocus(Node* node);
        bool fireMnemonic(const input::KeyEvent& event);
        void requestContextMenu();
        [[nodiscard]] static bool canFocus(const Node& node);
        /// The nodes that Tab reaches, in their order, below @p within (the root if null). A sub scene is a cycle of its own,
        /// as in JavaFX 21 (SubSceneEventLab): the nodes inside one are left out of those around it.
        [[nodiscard]] std::vector<Node*> traversableNodes(Node* within = nullptr) const;

        std::unique_ptr<detail::StyleEngine> styleEngine_;
        css::OwnedProperty<std::shared_ptr<Parent>> root_;
        std::shared_ptr<Parent> attachedRoot_;
        css::OwnedProperty<paint::Paint> fill_;
        css::OwnedProperty<std::shared_ptr<Camera>> camera_{this, "camera", nullptr, [this] { cameraChanged(); }};
        std::shared_ptr<Camera> attachedCamera_;
        void cameraChanged();
        bool depthBuffer_ = false;
        SceneAntialiasing antiAliasing_ = SceneAntialiasing::DISABLED;
        css::OwnedProperty<Cursor> cursor_;
        Internal<double> x_{this, "x", 0.0}, y_{this, "y", 0.0};
        css::OwnedProperty<std::string> userAgentStylesheet_{this, "userAgentStylesheet", "", [this] { stylesheetsChanged(); }};
        Internal<double> width_, height_;
        Internal<stage::Window*> window_;
        Internal<Node*> focusOwner_;
        Node* currentOwner_ = nullptr; ///< what getFocusOwner() tells, set before any listener hears of a change
        NodePtr leavingOwner_;         ///< the focus owner that left the scene, kept until the next frame decides
        int focusChange_ = 0;          ///< counts the changes of the focus, so that one that a listener asks for wins
        void updateFocusWithin(Node* owner);
        collections::ObservableList<std::string> stylesheets_;
        collections::ObservableMap<input::KeyCombination, std::function<void()>> accelerators_;
        std::map<input::KeyCombination, std::vector<MnemonicPtr>> mnemonics_;
        css::OwnedProperty<std::any> userData_{this, "userData", std::any()};
        std::map<std::string, std::any> properties_;
        cnaui::detail::ListenerList<> preLayout_, postLayout_;
        double requestedWidth_, requestedHeight_;
        const double userWidth_, userHeight_; ///< as made: negative for a size that follows the root

        bool frameNeeded_ = true;
        bool focusCheckNeeded_ = false;
        bool traversing_ = false, windowFocused_ = false;
        bool overlay_ = false;
        std::vector<WeakNode> hovered_, pressedChain_; ///< from the root to the innermost node
        WeakNode pressTarget_;
        input::MouseEvent::Buttons buttons_;
        geometry::Point2D mouse_, pressPosition_;
        std::chrono::steady_clock::time_point pressTime_;
        input::MouseButton lastButton_ = input::MouseButton::NONE;
        int clickCount_ = 0;
        bool still_ = false;
        bool dragDetected_ = false, detecting_ = false;
        std::shared_ptr<detail::DragGesture> gesture_;
        bool pressOnScene_ = false;
    };
}
