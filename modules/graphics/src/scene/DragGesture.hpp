// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <vector>

#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/input/DragEvent.hpp"

namespace cnaui::detail
{
    /// A gesture begun by startFullDrag() or startDragAndDrop(). The host moves it through the scenes
    /// of its windows.
    class DragGesture
    {
    public:
        using Point2D = geometry::Point2D;
        using Modifiers = scene::input::Modifiers;
        using ScenePtr = std::shared_ptr<scene::Scene>;
        using TransferMode = scene::input::TransferMode;

        /// @param source owns the source of the gesture; empty for data from other applications.
        /// @param board nullptr for a full drag.
        DragGesture(std::weak_ptr<event::EventTarget> source, ScenePtr sourceScene, std::unique_ptr<scene::input::Dragboard> board)
            : source_(std::move(source)), sourceScene_(sourceScene), board_(std::move(board))
        {
        }
        [[nodiscard]] scene::input::Dragboard* board() const { return board_.get(); }
        [[nodiscard]] bool isFullDrag() const { return board_ == nullptr; }
        [[nodiscard]] bool isAccepted() const { return accepted_.has_value(); }

        /// The pointer is at @p p of @p scene, or nowhere if that is null.
        void moved(const ScenePtr& scene, Point2D p, const Modifiers& modifiers);
        /// The end of a drag-and-drop gesture. False if no target took the data.
        bool dropped(const Modifiers& modifiers);
        /// The end of a full drag, in two parts: the source gets its MOUSE_RELEASED between them.
        void released(const Modifiers& modifiers);
        void leave(const Modifiers& modifiers);
        /// The user gave up.
        void cancelled();

    private:
        using WeakNode = std::weak_ptr<scene::Node>;
        [[nodiscard]] scene::input::DragEvent event(const event::EventType<scene::input::DragEvent>& type, const Modifiers& modifiers) const;
        [[nodiscard]] scene::input::MouseDragEvent mouseEvent(const event::EventType<scene::input::MouseDragEvent>& type, const Modifiers& modifiers) const;
        void updateEntered(const std::vector<scene::Node*>& now, const Modifiers& modifiers);
        void done(const Modifiers& modifiers, bool completed);

        std::weak_ptr<event::EventTarget> source_, target_;
        std::weak_ptr<scene::Scene> sourceScene_, scene_;
        std::unique_ptr<scene::input::Dragboard> board_;
        std::vector<WeakNode> entered_;
        std::optional<TransferMode> mode_, accepted_;
        Point2D point_;
    };
}
