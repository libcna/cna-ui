// SPDX-License-Identifier: MIT
#pragma once

#include <limits>
#include <any>
#include <concepts>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "CNAUI/beans/property/Properties.hpp"
#include "CNAUI/css/StyleableProperty.hpp"
#include "CNAUI/detail/PropertyMacros.hpp"
#include "CNAUI/detail/StyleMap.hpp"
#include "CNAUI/detail/render/Painter.hpp"
#include "CNAUI/event/EventTarget.hpp"
#include "CNAUI/scene/AccessibleAction.hpp"
#include "CNAUI/scene/AccessibleAttribute.hpp"
#include "CNAUI/scene/AccessibleRole.hpp"
#include "CNAUI/scene/CacheHint.hpp"
#include "CNAUI/scene/DepthTest.hpp"
#include "CNAUI/scene/Cursor.hpp"
#include "CNAUI/scene/effect/Effect.hpp"
#include "CNAUI/scene/input/DragEvent.hpp"
#include "CNAUI/scene/input/InputEvents.hpp"
#include "CNAUI/scene/input/InputMethodRequests.hpp"
#include "CNAUI/scene/input/RotateEvent.hpp"
#include "CNAUI/scene/input/SwipeEvent.hpp"
#include "CNAUI/scene/input/TouchEvent.hpp"
#include "CNAUI/scene/input/ZoomEvent.hpp"
#include "CNAUI/scene/transform/Transform.hpp"

namespace cnaui::detail
{
    class StyleEngine;
}

namespace cnaui::scene::input
{
    class Mnemonic;
}
namespace cnaui::scene::image
{
    class WritableImage;
}
namespace cnaui::scene
{
    class SnapshotParameters;
    template <typename T>
    class SnapshotResult;
}
namespace cnaui::scene
{
    class Node;
    class Parent;
    class Scene;
    using NodePtr = std::shared_ptr<Node>;

    /// Base class of everything in a scene graph.
    ///
    /// Nodes are created with std::make_shared and owned by their parent (or by you, while they
    /// have none). They must only be used on the UI thread once they are part of a scene that is
    /// shown. Coordinates, sizes and events work as in JavaFX.
    class Node : public std::enable_shared_from_this<Node>, public event::EventTarget, public css::Styleable
    {
    public:
        using Bounds = geometry::Bounds;
        using Point2D = geometry::Point2D;
        using Point3D = geometry::Point3D;

        ~Node() override;
        Node(const Node&) = delete;
        Node& operator=(const Node&) = delete;

        /// @name Identity and style
        /// @{
        CNAUI_PROPERTY(std::string, Id, id)
        /// Inline CSS declarations.
        CNAUI_PROPERTY(std::string, Style, style)
        [[nodiscard]] collections::ObservableList<std::string>& getStyleClass() { return styleClass_; }
        [[nodiscard]] const collections::ObservableList<std::string>& getStyleClass() const { return styleClass_; }
        /// Switches a pseudo-class such as `:selected` on or off.
        void pseudoClassStateChanged(css::PseudoClass pseudoClass, bool active);
        [[nodiscard]] bool hasPseudoClass(css::PseudoClass pseudoClass) const;
        /// The states the node is in now; a copy.
        [[nodiscard]] std::vector<css::PseudoClass> getPseudoClassStates() const
        {
            std::vector<css::PseudoClass> result;
            for (const int id : pseudoClasses_)
                result.push_back(css::PseudoClass::withId(id));
            return result;
        }
        [[nodiscard]] const std::vector<int>& pseudoClassStates() const { return pseudoClasses_; }
        /// The name that type selectors match; a class without its own also matches its base's.
        [[nodiscard]] virtual std::string_view getTypeSelector() const { return "Node"; }
        /// As JavaFX writes a node: `Button[id=ok, styleClass=button primary]'OK'`; a node without an identifier has a
        /// number after its name that tells it from others: `Label@1f3a[styleClass=label]'x'`. Shapes and texts are
        /// written in this way too, without the numbers of their geometry that JavaFX adds.
        [[nodiscard]] virtual std::string toString() const;
        /// Brings the styles of this node and its descendants up to date right now.
        void applyCss();
        /// A picture of the node as it looks now, drawn into @p image if there is one. A node outside a
        /// scene has no styles, so controls should be in one.
        std::shared_ptr<image::WritableImage> snapshot(const SnapshotParameters& parameters, std::shared_ptr<image::WritableImage> image = nullptr);
        std::shared_ptr<image::WritableImage> snapshot(std::nullptr_t = nullptr, std::shared_ptr<image::WritableImage> image = nullptr);
        /// Calls @p callback with the picture after the events that are waiting now.
        template <std::invocable<const SnapshotResult<Node>&> F>
        void snapshot(F callback, const SnapshotParameters& parameters, std::shared_ptr<image::WritableImage> image = nullptr)
        {
            snapshotLater(std::move(callback), parameters, std::move(image));
        }
        /// Finds the first node matching a CSS selector in this subtree, or nullptr.
        [[nodiscard]] NodePtr lookup(const std::string& selector);
        template <typename T>
        [[nodiscard]] std::shared_ptr<T> lookup(const std::string& selector)
        {
            return std::dynamic_pointer_cast<T>(lookup(selector));
        }
        [[nodiscard]] std::vector<NodePtr> lookupAll(const std::string& selector);
        CNAUI_PROPERTY(std::any, UserData, userData)
        /// Free storage for the application and for layout constraints.
        [[nodiscard]] std::map<std::string, std::any>& getProperties() { return properties_; }
        [[nodiscard]] const std::map<std::string, std::any>& getProperties() const { return properties_; }
        [[nodiscard]] bool hasProperties() const { return !properties_.empty(); }
        /// @}

        /// @name Place in the scene graph
        /// @{
        CNAUI_READ_ONLY_PROPERTY(Parent*, Parent, parent)
        CNAUI_READ_ONLY_PROPERTY(Scene*, Scene, scene)
        void toFront();
        void toBack();
        /// @}

        /// @name Appearance
        /// @{
        CNAUI_BOOL_PROPERTY(Visible, visible)
        /// Whether the parent includes this node in its layout.
        CNAUI_BOOL_PROPERTY(Managed, managed)
        CNAUI_PROPERTY(double, Opacity, opacity)
        CNAUI_PROPERTY(Cursor, Cursor, cursor)
        CNAUI_PROPERTY(std::shared_ptr<effect::Effect>, Effect, effect)
        /// How this node is combined with what is behind it. With a mode, also SRC_OVER, the children of a group blend
        /// among themselves first; without one, those with a mode blend with what is behind the group as well. Modes
        /// other than SRC_OVER, ADD, MULTIPLY and SCREEN make the processor paint the whole scene.
        CNAUI_PROPERTY(std::optional<effect::BlendMode>, BlendMode, blendMode)
        void setBlendMode(std::nullptr_t) { setBlendMode(std::optional<effect::BlendMode>()); }
        /// Only the part inside the outline of this node is shown. Outlines that are not convex
        /// clip to their convex hull.
        CNAUI_PROPERTY(NodePtr, Clip, clip)
        /// Siblings with a higher view order are painted first, that is behind.
        CNAUI_PROPERTY(double, ViewOrder, viewOrder)
        /// Asks to keep a picture of the node. Changes nothing here: CNAUI always keeps the pictures of
        /// letters, shapes and layers, and draws the rest faster than a picture of it.
        CNAUI_BOOL_PROPERTY(Cache, cache)
        CNAUI_PROPERTY(CacheHint, CacheHint, cacheHint)
        /// @}

        /// @name Writing direction
        /// @{
        /// With RIGHT_TO_LEFT the x coordinates of the node begin at its right edge, so that everything in it is mirrored
        /// except texts, images and drawings. INHERIT takes the direction of the parent or the scene.
        CNAUI_PROPERTY(geometry::NodeOrientation, NodeOrientation, nodeOrientation)
        /// LEFT_TO_RIGHT or RIGHT_TO_LEFT.
        CNAUI_READ_ONLY_PROPERTY(geometry::NodeOrientation, EffectiveNodeOrientation, effectiveNodeOrientation)
        /// Whether RIGHT_TO_LEFT mirrors the node.
        [[nodiscard]] virtual bool usesMirroring() const { return true; }
        /// @}

        /// @name Position and transformation
        /// @{
        CNAUI_PROPERTY(double, LayoutX, layoutX)
        CNAUI_PROPERTY(double, LayoutY, layoutY)
        CNAUI_PROPERTY(double, TranslateX, translateX)
        CNAUI_PROPERTY(double, TranslateY, translateY)
        CNAUI_PROPERTY(double, ScaleX, scaleX)
        CNAUI_PROPERTY(double, ScaleY, scaleY)
        /// Degrees, clockwise, around the center of the layout bounds.
        CNAUI_PROPERTY(double, Rotate, rotate)
        /// In the third dimension, as JavaFX has them; not styleable, as in JavaFX 21 (tools/javafx-probes/Node3DLab).
        CNAUI_PROPERTY(double, TranslateZ, translateZ)
        CNAUI_PROPERTY(double, ScaleZ, scaleZ)
        /// The axis that rotate turns about, through the center of the layout bounds: Rotate::Z_AXIS at first. No
        /// rotation for an axis without length.
        CNAUI_PROPERTY(geometry::Point3D, RotationAxis, rotationAxis)
        /// Whether the node is drawn with the depth test, where there is a depth buffer.
        CNAUI_PROPERTY(DepthTest, DepthTest, depthTest)
        [[nodiscard]] collections::ObservableList<std::shared_ptr<transform::Transform>>& getTransforms() { return transforms_; }
        [[nodiscard]] const transform::Matrix& getLocalToParentTransform() const;
        [[nodiscard]] transform::Matrix getLocalToSceneTransform() const;
        [[nodiscard]] beans::property::ReadOnlyProperty<transform::Matrix>& localToParentTransformProperty() const;
        /// Also changes with every ancestor.
        [[nodiscard]] beans::property::ReadOnlyProperty<transform::Matrix>& localToSceneTransformProperty() const;

        /// A point of the plane z = 0. As in JavaFX 21 (Node3DLab), where a transform is not 2D, the conversions to and
        /// from the scene leave z behind at each parent.
        [[nodiscard]] Point2D localToParent(Point2D p) const { return getLocalToParentTransform().transform(p); }
        [[nodiscard]] Point2D parentToLocal(Point2D p) const;
        [[nodiscard]] Point2D localToScene(Point2D p) const;
        [[nodiscard]] Point2D sceneToLocal(Point2D p) const;
        [[nodiscard]] Point3D localToParent(Point3D p) const { return getLocalToParentTransform().transform(p); }
        [[nodiscard]] Point3D parentToLocal(Point3D p) const;
        [[nodiscard]] Point3D localToScene(Point3D p) const { return getLocalToSceneTransform().transform(p); }
        [[nodiscard]] Point3D sceneToLocal(Point3D p) const;
        /// With rootScene, through every SubScene up to the scene; without, the conversions above stop at the root of a
        /// SubScene, as in JavaFX.
        /// @{
        [[nodiscard]] Point2D localToScene(Point2D p, bool rootScene) const;
        /// Only for a real bool, so that localToScene(1, 2, 3) means x, y and z, as in Java.
        template <std::same_as<bool> B>
        [[nodiscard]] Point2D localToScene(double x, double y, B rootScene) const
        {
            return localToScene(Point2D(x, y), rootScene);
        }
        [[nodiscard]] Point3D localToScene(Point3D p, bool rootScene) const;
        template <std::same_as<bool> B>
        [[nodiscard]] Point3D localToScene(double x, double y, double z, B rootScene) const
        {
            return localToScene(Point3D(x, y, z), rootScene);
        }
        [[nodiscard]] Bounds localToScene(const Bounds& b, bool rootScene) const;
        [[nodiscard]] Point2D sceneToLocal(Point2D p, bool rootScene) const;
        template <std::same_as<bool> B>
        [[nodiscard]] Point2D sceneToLocal(double x, double y, B rootScene) const
        {
            return sceneToLocal(Point2D(x, y), rootScene);
        }
        [[nodiscard]] Bounds sceneToLocal(const Bounds& b, bool rootScene) const;
        /// @}
        [[nodiscard]] Point3D localToParent(double x, double y, double z) const { return localToParent(Point3D(x, y, z)); }
        [[nodiscard]] Point3D parentToLocal(double x, double y, double z) const { return parentToLocal(Point3D(x, y, z)); }
        [[nodiscard]] Point3D localToScene(double x, double y, double z) const { return localToScene(Point3D(x, y, z)); }
        [[nodiscard]] Point3D sceneToLocal(double x, double y, double z) const { return sceneToLocal(Point3D(x, y, z)); }
        [[nodiscard]] Bounds localToParent(const Bounds& b) const { return getLocalToParentTransform().transform(b); }
        [[nodiscard]] Bounds localToScene(const Bounds& b) const { return getLocalToSceneTransform().transform(b); }
        [[nodiscard]] Bounds sceneToLocal(const Bounds& b) const;
        [[nodiscard]] Bounds parentToLocal(const Bounds& b) const;
        /// The box around what the node shows, in the coordinates that @p matrix leads to from its own. It is as small
        /// as what is seen: a group asks its children, and a circle is still round when it is turned. The bounds in the
        /// parent are these for the transform of the node. Not part of JavaFX.
        [[nodiscard]] virtual Bounds transformedBounds(const transform::Matrix& matrix) const;
        [[nodiscard]] Point2D localToScreen(Point2D p) const;
        [[nodiscard]] Bounds localToScreen(const Bounds& b) const;
        [[nodiscard]] Point2D screenToLocal(Point2D p) const;
        /// The same for a point given by its coordinates. @{
        [[nodiscard]] Point2D localToParent(double x, double y) const { return localToParent(Point2D(x, y)); }
        [[nodiscard]] Point2D parentToLocal(double x, double y) const { return parentToLocal(Point2D(x, y)); }
        [[nodiscard]] Point2D localToScene(double x, double y) const { return localToScene(Point2D(x, y)); }
        [[nodiscard]] Point2D sceneToLocal(double x, double y) const { return sceneToLocal(Point2D(x, y)); }
        [[nodiscard]] Point2D localToScreen(double x, double y) const { return localToScreen(Point2D(x, y)); }
        [[nodiscard]] Point2D screenToLocal(double x, double y) const { return screenToLocal(Point2D(x, y)); }
        /// @}
        /// The part of the screen that the bounds cover, in square pixels; whatever is hidden counts too.
        [[nodiscard]] double computeAreaInScreen() const;
        /// Whether an area in local coordinates touches the node.
        [[nodiscard]] bool intersects(const Bounds& local) const { return getBoundsInLocal().intersects(local); }
        [[nodiscard]] bool intersects(double x, double y, double width, double height) const { return intersects(Bounds(x, y, width, height)); }
        /// @}

        /// @name Bounds
        /// @{
        CNAUI_READ_ONLY_PROPERTY(geometry::Bounds, LayoutBounds, layoutBounds)
        CNAUI_READ_ONLY_PROPERTY(geometry::Bounds, BoundsInLocal, boundsInLocal)
        CNAUI_READ_ONLY_PROPERTY(geometry::Bounds, BoundsInParent, boundsInParent)
        /// Whether a point in local coordinates is on this node.
        [[nodiscard]] virtual bool contains(double x, double y) const { return getBoundsInLocal().contains(x, y); }
        [[nodiscard]] bool contains(Point2D p) const { return contains(p.getX(), p.getY()); }
        /// @}

        /// @name Layout
        /// @{
        [[nodiscard]] virtual bool isResizable() const { return false; }
        /// Whether height depends on width (HORIZONTAL), width on height (VERTICAL) or neither.
        [[nodiscard]] virtual std::optional<geometry::Orientation> getContentBias() const { return std::nullopt; }
        [[nodiscard]] virtual double minWidth(double height) const;
        [[nodiscard]] virtual double minHeight(double width) const;
        [[nodiscard]] virtual double prefWidth(double height) const;
        [[nodiscard]] virtual double prefHeight(double width) const;
        [[nodiscard]] virtual double maxWidth(double height) const;
        [[nodiscard]] virtual double maxHeight(double width) const;
        [[nodiscard]] virtual double getBaselineOffset() const { return isResizable() ? BASELINE_OFFSET_SAME_AS_HEIGHT : getLayoutBounds().getHeight(); }
        virtual void resize(double width, double height)
        {
            (void)width;
            (void)height;
        }
        void relocate(double x, double y);
        void resizeRelocate(double x, double y, double width, double height);
        /// Gives a resizable node its preferred size.
        void autosize();
        static constexpr double BASELINE_OFFSET_SAME_AS_HEIGHT = -std::numeric_limits<double>::infinity(); // as in JavaFX
        /// @}

        /// @name Interaction
        /// @{
        CNAUI_BOOL_PROPERTY(Disable, disable)
        /// True when this node or one of its ancestors is disabled.
        CNAUI_READ_ONLY_BOOL_PROPERTY(Disabled, disabled)
        CNAUI_BOOL_PROPERTY(MouseTransparent, mouseTransparent)
        /// Whether the whole bounding box reacts to the mouse instead of only the shape.
        CNAUI_BOOL_PROPERTY(PickOnBounds, pickOnBounds)
        CNAUI_READ_ONLY_BOOL_PROPERTY(Hover, hover)
        CNAUI_READ_ONLY_BOOL_PROPERTY(Pressed, pressed)
        CNAUI_READ_ONLY_BOOL_PROPERTY(Focused, focused)
        /// Focused by the keyboard, so that the focus should be easy to see.
        CNAUI_READ_ONLY_BOOL_PROPERTY(FocusVisible, focusVisible)
        /// Whether this node or one below it is focused.
        CNAUI_READ_ONLY_BOOL_PROPERTY(FocusWithin, focusWithin)
        /// Whether Tab and arrow keys stop here.
        CNAUI_BOOL_PROPERTY(FocusTraversable, focusTraversable)
        virtual void requestFocus();

        /// What the node is, what it is called and how it is used, for somebody who cannot see it. No reader of
        /// screens gets these: CNA has no way to the accessibility of a platform. They are kept, and
        /// queryAccessibleAttribute() answers with them, so that a program can describe and examine its own nodes. @{
        [[nodiscard]] beans::property::Property<AccessibleRole>& accessibleRoleProperty();
        [[nodiscard]] AccessibleRole getAccessibleRole() const;
        void setAccessibleRole(AccessibleRole value);
        [[nodiscard]] beans::property::Property<std::string>& accessibleRoleDescriptionProperty();
        [[nodiscard]] const std::string& getAccessibleRoleDescription() const;
        void setAccessibleRoleDescription(std::string value);
        [[nodiscard]] beans::property::Property<std::string>& accessibleTextProperty();
        [[nodiscard]] const std::string& getAccessibleText() const;
        void setAccessibleText(std::string value);
        [[nodiscard]] beans::property::Property<std::string>& accessibleHelpProperty();
        [[nodiscard]] const std::string& getAccessibleHelp() const;
        void setAccessibleHelp(std::string value);
        /// @}
        /// The answer to a question about this node, or an empty `std::any` where JavaFX answers null. The values of
        /// JavaFX's variable arguments are given in braces: `queryAccessibleAttribute(AccessibleAttribute::ITEM_AT_INDEX, {1})`.
        ///
        /// Every node answers ROLE (AccessibleRole), BOUNDS (geometry::Bounds on the screen), DISABLED, FOCUSED and
        /// VISIBLE (bool), PARENT (Parent*) and SCENE (Scene*), and, if they were set, TEXT, HELP and ROLE_DESCRIPTION
        /// (std::string). A parent answers CHILDREN (std::vector<NodePtr>). Controls add what their comments name;
        /// numbers are `double`, counts and places in a text `int`.
        [[nodiscard]] virtual std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {});
        /// Does what is asked for if the node can; every node can REQUEST_FOCUS.
        virtual void executeAccessibleAction(AccessibleAction action, const std::vector<std::any>& parameters = {});
        /// For a node that answers an attribute by itself. Nobody listens: there is no reader of screens to tell.
        void notifyAccessibleAttributeChanged(AccessibleAttribute attribute) { (void)attribute; }
        /// Makes a node that takes text by itself work with input methods.
        CNAUI_PROPERTY(std::shared_ptr<input::InputMethodRequests>, InputMethodRequests, inputMethodRequests)
        using EventTarget::eventDispatcherProperty;
        using EventTarget::getEventDispatcher;
        using EventTarget::setEventDispatcher;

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
        CNAUI_ON_EVENT(KeyPressed, input::KeyEvent, KEY_PRESSED)
        CNAUI_ON_EVENT(KeyReleased, input::KeyEvent, KEY_RELEASED)
        CNAUI_ON_EVENT(KeyTyped, input::KeyEvent, KEY_TYPED)
        CNAUI_ON_EVENT(InputMethodTextChanged, input::InputMethodEvent, INPUT_METHOD_TEXT_CHANGED)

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
        /// @}

        void buildEventDispatchChain(event::EventDispatchChain& chain) override;

        /// The outline used when this node clips another one; the bounds by default.
        [[nodiscard]] virtual detail::Path2D clipOutline() const;
        /// Whether as a clip the node is opaque within a convex outline, and nothing outside.
        [[nodiscard]] virtual bool clipsSimply() const { return false; }
        /// @internal Paints this node and everything below it.
        void render(detail::Painter& painter) const;
        /// @internal The same in the coordinates of the node, without its own transforms.
        void renderInPlace(detail::Painter& painter) const;
        /// @internal The innermost node at a point in the coordinates of the parent: pickLocal() of the point in
        /// this node's coordinates, if the node is visible and not mouse transparent.
        [[nodiscard]] Node* pick(Point2D inParent);
        /// @internal The innermost node at a point in the coordinates of this node.
        [[nodiscard]] virtual Node* pickLocal(Point2D local);
        /// @internal Children in no particular order of ownership; empty for leaves.
        [[nodiscard]] virtual const std::vector<NodePtr>& childNodes() const;
        /// @internal Lays out a scene graph that the node holds without being its parent (the root of a SubScene).
        virtual void layoutHosted() {}
        /// @internal The root of such a graph asks for layout.
        virtual void hostedLayoutNeeded() {}
        /// @internal Whether the pointer above this node belongs to the user interface even though
        /// something else, such as a game, is behind it. Containers without a background say no.
        [[nodiscard]] virtual bool blocksMouse() const { return true; }
        /// @internal Text input wants an on-screen keyboard and composition here; the box of the
        /// caret in local coordinates.
        [[nodiscard]] virtual std::optional<Bounds> textInputArea() const;

    protected:
        Node();

        /// Paints the node's own content in local coordinates. Parents paint their children here.
        virtual void paint(detail::Painter& painter) const { (void)painter; }
        [[nodiscard]] virtual Bounds computeLayoutBounds() const = 0;
        /// Everything this node covers, without effect and clip.
        [[nodiscard]] virtual Bounds computeContentBounds() const { return getLayoutBounds(); }

        /// Corner radius of a shadow of this node.
        [[nodiscard]] virtual std::optional<double> shadowCorner() const { return std::nullopt; }
        /// Whether parts of the node may cover each other, so that opacity needs all of it at once.
        [[nodiscard]] virtual bool paintsOverlapping() const { return true; }

        /// The picture changed, but no size did.
        void requestRepaint() const;
        /// The shape or size changed. @p layoutBoundsToo: also the bounds that layouts look at.
        void geometryChanged(bool layoutBoundsToo = true);
        /// The position within the parent changed.
        void transformChanged();
        /// The styles must be computed again; they are at the next frame.
        /// @param deep false when descendants cannot be affected.
        void reapplyCss(bool deep = true);
        /// @internal Tells the ancestors, through the sub scene that holds a root, that something below wants its styles again.
        void markCssDirtyAbove();
        [[nodiscard]] bool isApplyingCss() const { return applyingCss_; }

        void dispatchCapturingEvent(event::Event& event) override;
        void dispatchBubblingEvent(event::Event& event) override;
        /// For nodes that set their state themselves; the scene sets it as well.
        /// @{
        void setDisabled(bool value) { setStateFlag(disabled_, value, "disabled"); }
        void setHover(bool value) { setStateFlag(hover_, value, "hover"); }
        void setPressed(bool value) { setStateFlag(pressed_, value, "pressed"); }
        void setFocused(bool value) { setStateFlag(focused_, value, "focused"); }
        /// @}
        /// Called after the node has moved to another scene (or to none).
        virtual void sceneChanged(Scene* oldScene) { (void)oldScene; }
        virtual void setSceneInternal(Scene* scene);
        virtual void updateDisabled();
        /// Whether INHERIT means the direction of the parent; otherwise it means LEFT_TO_RIGHT.
        [[nodiscard]] virtual bool inheritsNodeOrientation() const { return true; }
        /// Called after the effective orientation changed.
        virtual void nodeOrientationChanged() {}

    private:
        friend class Parent;
        friend class input::Mnemonic;
        friend class Scene;
        friend class SubScene;
        friend class SpaceRenderer;
        friend class detail::StyleEngine;

        /// Bounds that are computed when somebody asks and kept until something changes.
        class LazyBounds final : public beans::property::ReadOnlyProperty<geometry::Bounds>
        {
        public:
            using Compute = Bounds (Node::*)() const;
            LazyBounds(const Node& owner, std::string_view name, Compute compute) : owner_(owner), name_(name), compute_(compute) {}
            [[nodiscard]] const Bounds& getValue() const override;
            [[nodiscard]] const void* getBean() const override { return &owner_; }
            [[nodiscard]] std::string_view getName() const override { return name_; }
            bool clear()
            {
                const bool had = valid_;
                valid_ = false;
                return had;
            }
            void notify() { fireValueChangedEvent(); }

        private:
            const Node& owner_;
            std::string_view name_;
            Compute compute_;
            mutable Bounds value_;
            mutable bool valid_ = false;
        };
        /// A matrix that is computed when somebody asks. Made when somebody asks for the property.
        class MatrixProperty final : public beans::property::ReadOnlyProperty<transform::Matrix>
        {
        public:
            using Compute = transform::Matrix (*)(const Node&);
            MatrixProperty(const Node& owner, std::string_view name, Compute compute) : owner_(owner), name_(name), compute_(compute) {}
            [[nodiscard]] const transform::Matrix& getValue() const override { return value_ = compute_(owner_); }
            [[nodiscard]] const void* getBean() const override { return &owner_; }
            [[nodiscard]] std::string_view getName() const override { return name_; }
            void notify() { fireValueChangedEvent(); }

        private:
            const Node& owner_;
            std::string_view name_;
            Compute compute_;
            mutable transform::Matrix value_;
        };
        template <typename T>
        class Internal final : public css::OwnedProperty<T>
        {
        public:
            using css::OwnedProperty<T>::OwnedProperty;
            void store(T value) { this->storeValue(std::move(value)); }
        };
        void snapshotLater(std::function<void(const SnapshotResult<Node>&)> callback, const SnapshotParameters& parameters, std::shared_ptr<image::WritableImage> image);
        [[nodiscard]] Bounds computeBoundsInLocal() const;
        /// Whether something in here blends with what is behind this node in a way that only the processor can do.
        [[nodiscard]] bool needsBackdrop() const;
        [[nodiscard]] bool descendantBlends() const;
        /// Whether the clip is more than an outline.
        [[nodiscard]] bool clipIsMask() const;
        [[nodiscard]] Bounds computeBoundsInParent() const;
        input::Dragboard& beginDrag(std::set<input::TransferMode> modes);
        /// The keys of a Mnemonic for this node were pressed. Fires an ActionEvent.
        virtual void mnemonicFired();
        void updateOrientation();
        void setStateFlag(Internal<bool>& property, bool value, std::string_view pseudoClass);
        void boundsInParentChanged();
        void matrixChanged();
        void sceneMatrixChanged();

        /// Counts the nodes whose blending needs the pixels behind them.
        class BlendProperty final : public css::StyleableProperty<std::optional<effect::BlendMode>>
        {
        public:
            explicit BlendProperty(Node& owner);
            ~BlendProperty() override;

        private:
            void count();
            bool counted_ = false;
        };

        // Style state comes first: the properties below register with it.
        std::vector<int> pseudoClasses_;
        std::shared_ptr<const detail::StyleMap> styles_;
        std::shared_ptr<const css::Stylesheet> inlineSheet_;
        std::optional<std::pair<text::Font, css::StyleOrigin>> cssFont_;
        bool cssDirty_ = true;
        bool cssDeep_ = true;        ///< everything below as well
        bool cssDirtyBelow_ = false; ///< some descendant
        bool applyingCss_ = false;

        css::OwnedProperty<std::string> id_, style_;
        collections::ObservableList<std::string> styleClass_;
        beans::property::Property<std::any> userData_;
        std::map<std::string, std::any> properties_;
        struct Accessibility;
        Accessibility& accessibility();
        std::shared_ptr<Accessibility> accessibility_; ///< made when a property is asked for or a text is set
        AccessibleRole accessibleRole_ = AccessibleRole::NODE;
        Internal<Parent*> parent_;
        Internal<Scene*> scene_;
        css::StyleableProperty<bool> visible_;
        css::StyleableProperty<bool> managed_;
        css::StyleableProperty<double> opacity_;
        css::StyleableProperty<Cursor> cursor_;
        css::StyleableProperty<std::shared_ptr<effect::Effect>> effect_;
        BlendProperty blendMode_{*this};
        util::ScopedSubscription effectWatch_;
        class ClipProperty final : public beans::property::Property<NodePtr>
        {
        public:
            explicit ClipProperty(Node& owner) : Property(&owner, "clip"), owner_(owner) {}
            ~ClipProperty() override { release(); }

        protected:
            void invalidated() override;

        private:
            void release();
            Node& owner_;
            NodePtr current_;
        };
        ClipProperty clip_;
        css::StyleableProperty<double> viewOrder_;
        css::OwnedProperty<double> layoutX_, layoutY_;
        css::StyleableProperty<double> translateX_, translateY_, scaleX_, scaleY_, rotate_;
        css::OwnedProperty<double> translateZ_, scaleZ_;
        css::OwnedProperty<geometry::Point3D> rotationAxis_;
        css::OwnedProperty<DepthTest> depthTest_{this, "depthTest", DepthTest::INHERIT};
        collections::ObservableList<std::shared_ptr<transform::Transform>> transforms_;
        std::vector<util::ScopedSubscription> transformListeners_;
        LazyBounds layoutBounds_, boundsInLocal_, boundsInParent_;
        css::OwnedProperty<bool> disable_;
        Internal<bool> disabled_;
        css::OwnedProperty<geometry::NodeOrientation> nodeOrientation_;
        Internal<geometry::NodeOrientation> effectiveNodeOrientation_;
        bool flipped_ = false;  ///< the x coordinates grow to the left on the screen
        bool mirrored_ = false; ///< in the other direction than those of the parent
        css::OwnedProperty<bool> mouseTransparent_, pickOnBounds_;
        Internal<bool> hover_, pressed_, focused_, focusVisible_, focusWithin_;
        css::StyleableProperty<bool> focusTraversable_;
        mutable std::optional<transform::Matrix> localToParent_;
        css::OwnedProperty<bool> cache_{this, "cache", false};
        css::OwnedProperty<CacheHint> cacheHint_{this, "cacheHint", CacheHint::DEFAULT};
        css::OwnedProperty<std::shared_ptr<input::InputMethodRequests>> inputMethodRequests_{this, "inputMethodRequests", nullptr};
        mutable std::unique_ptr<MatrixProperty> localToParentTransform_, localToSceneTransform_;
        std::vector<Node*> clipping_; ///< the nodes that use this one as clip
    };
}
