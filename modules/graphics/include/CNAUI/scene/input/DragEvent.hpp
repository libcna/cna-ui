// SPDX-License-Identifier: MIT
#pragma once

#include <optional>
#include <span>

#include "CNAUI/scene/input/Dragboard.hpp"
#include "CNAUI/scene/input/InputEvents.hpp"

namespace cnaui::scene::input
{
    /// Events of a drag-and-drop gesture, see Node::startDragAndDrop(). While it lasts there are no
    /// mouse events. The source gets DRAG_DONE, the nodes below the pointer get the others.
    class DragEvent : public PointerEvent
    {
    public:
        static const EventType<DragEvent> ANY;
        static const EventType<DragEvent> DRAG_ENTERED_TARGET;
        static const EventType<DragEvent> DRAG_ENTERED;
        static const EventType<DragEvent> DRAG_EXITED_TARGET;
        static const EventType<DragEvent> DRAG_EXITED;
        /// The place where a node calls acceptTransferModes() if it can use the data.
        static const EventType<DragEvent> DRAG_OVER;
        /// The button was released over a node that accepted. Its handler calls setDropCompleted().
        static const EventType<DragEvent> DRAG_DROPPED;
        static const EventType<DragEvent> DRAG_DONE;

        DragEvent(const EventType<DragEvent>& type, Dragboard& dragboard, geometry::Point2D scene, geometry::Point2D screen, const Modifiers& modifiers,
                  std::optional<TransferMode> transferMode, event::EventTarget* gestureSource, event::EventTarget* gestureTarget)
            : PointerEvent(type, modifiers, scene, screen), dragboard_(&dragboard), mode_(transferMode), gestureSource_(gestureSource), gestureTarget_(gestureTarget)
        {
        }
        [[nodiscard]] Dragboard& getDragboard() const { return *dragboard_; }
        /// The node or scene that began the gesture; nullptr if it was another application.
        [[nodiscard]] event::EventTarget* getGestureSource() const { return gestureSource_; }
        /// The node that accepted the data; nullptr if none did.
        [[nodiscard]] event::EventTarget* getGestureTarget() const { return gestureTarget_; }
        /// What the user asks for with the keyboard, and after the drop what is done. Empty in
        /// DRAG_DONE if no data was transferred.
        [[nodiscard]] std::optional<TransferMode> getTransferMode() const { return mode_; }

        template <typename... Mode>
            requires(std::convertible_to<Mode, TransferMode> && ...)
        void acceptTransferModes(Mode... modes)
        {
            accept(std::array<TransferMode, sizeof...(Mode)>{TransferMode(modes)...});
        }
        template <std::size_t N>
        void acceptTransferModes(const std::array<TransferMode, N>& modes)
        {
            accept(modes);
        }
        [[nodiscard]] bool isAccepted() const { return accepted_.has_value(); }
        [[nodiscard]] std::optional<TransferMode> getAcceptedTransferMode() const { return accepted_; }
        [[nodiscard]] event::EventTarget* getAcceptingObject() const { return acceptingObject_; }

        void setDropCompleted(bool completed) { completed_ = completed; }
        [[nodiscard]] bool isDropCompleted() const { return completed_; }

        /// @internal The same event with another type.
        [[nodiscard]] DragEvent withType(const EventType<DragEvent>& type) const
        {
            DragEvent copy = *this;
            copy.setEventType(type);
            return copy;
        }

    private:
        void accept(std::span<const TransferMode> modes);
        Dragboard* dragboard_;
        std::optional<TransferMode> mode_, accepted_;
        event::EventTarget *gestureSource_, *gestureTarget_, *acceptingObject_ = nullptr;
        bool completed_ = false;
    };

    /// Events for the nodes below the pointer after Node::startFullDrag(). The source goes on to
    /// get the usual mouse events.
    class MouseDragEvent : public MouseEvent
    {
    public:
        static const EventType<MouseDragEvent> ANY;
        static const EventType<MouseDragEvent> MOUSE_DRAG_OVER;
        static const EventType<MouseDragEvent> MOUSE_DRAG_RELEASED;
        static const EventType<MouseDragEvent> MOUSE_DRAG_ENTERED_TARGET;
        static const EventType<MouseDragEvent> MOUSE_DRAG_ENTERED;
        static const EventType<MouseDragEvent> MOUSE_DRAG_EXITED_TARGET;
        static const EventType<MouseDragEvent> MOUSE_DRAG_EXITED;

        MouseDragEvent(const EventType<MouseDragEvent>& type, const MouseEvent& event, event::EventTarget* gestureSource) : MouseEvent(event), gestureSource_(gestureSource)
        {
            setEventType(type);
        }
        [[nodiscard]] event::EventTarget* getGestureSource() const { return gestureSource_; }
        /// @internal The same event with another type.
        [[nodiscard]] MouseDragEvent withType(const EventType<MouseDragEvent>& type) const { return {type, *this, gestureSource_}; }

    private:
        event::EventTarget* gestureSource_;
    };

    inline constexpr EventType<DragEvent> DragEvent::ANY{InputEvent::ANY, "DRAG"};
    inline constexpr EventType<DragEvent> DragEvent::DRAG_ENTERED_TARGET{DragEvent::ANY, "DRAG_ENTERED_TARGET"};
    inline constexpr EventType<DragEvent> DragEvent::DRAG_ENTERED{DragEvent::DRAG_ENTERED_TARGET, "DRAG_ENTERED"};
    inline constexpr EventType<DragEvent> DragEvent::DRAG_EXITED_TARGET{DragEvent::ANY, "DRAG_EXITED_TARGET"};
    inline constexpr EventType<DragEvent> DragEvent::DRAG_EXITED{DragEvent::DRAG_EXITED_TARGET, "DRAG_EXITED"};
    inline constexpr EventType<DragEvent> DragEvent::DRAG_OVER{DragEvent::ANY, "DRAG_OVER"};
    inline constexpr EventType<DragEvent> DragEvent::DRAG_DROPPED{DragEvent::ANY, "DRAG_DROPPED"};
    inline constexpr EventType<DragEvent> DragEvent::DRAG_DONE{DragEvent::ANY, "DRAG_DONE"};
    inline constexpr EventType<MouseDragEvent> MouseDragEvent::ANY{MouseEvent::ANY, "MOUSE-DRAG"};
    inline constexpr EventType<MouseDragEvent> MouseDragEvent::MOUSE_DRAG_OVER{MouseDragEvent::ANY, "MOUSE-DRAG_OVER"};
    inline constexpr EventType<MouseDragEvent> MouseDragEvent::MOUSE_DRAG_RELEASED{MouseDragEvent::ANY, "MOUSE-DRAG_RELEASED"};
    inline constexpr EventType<MouseDragEvent> MouseDragEvent::MOUSE_DRAG_ENTERED_TARGET{MouseDragEvent::ANY, "MOUSE-DRAG_ENTERED_TARGET"};
    inline constexpr EventType<MouseDragEvent> MouseDragEvent::MOUSE_DRAG_ENTERED{MouseDragEvent::MOUSE_DRAG_ENTERED_TARGET, "MOUSE-DRAG_ENTERED"};
    inline constexpr EventType<MouseDragEvent> MouseDragEvent::MOUSE_DRAG_EXITED_TARGET{MouseDragEvent::ANY, "MOUSE-DRAG_EXITED_TARGET"};
    inline constexpr EventType<MouseDragEvent> MouseDragEvent::MOUSE_DRAG_EXITED{MouseDragEvent::MOUSE_DRAG_EXITED_TARGET, "MOUSE-DRAG_EXITED"};
}
