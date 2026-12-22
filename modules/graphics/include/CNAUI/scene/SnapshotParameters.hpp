// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <optional>

#include "CNAUI/geometry/Rectangle2D.hpp"
#include "CNAUI/scene/paint/Paint.hpp"
#include "CNAUI/scene/transform/Transform.hpp"

namespace cnaui::scene
{
    /// How Node::snapshot() draws.
    class SnapshotParameters
    {
    public:
        /// The background, white unless set.
        [[nodiscard]] const paint::Paint& getFill() const { return fill_; }
        void setFill(paint::Paint fill) { fill_ = std::move(fill); }
        /// Applied to the node in addition to its own transforms.
        [[nodiscard]] const std::shared_ptr<transform::Transform>& getTransform() const { return transform_; }
        void setTransform(std::shared_ptr<transform::Transform> transform) { transform_ = std::move(transform); }
        /// The area to draw, in the coordinates of the parent after the transform; unset: the node.
        [[nodiscard]] const std::optional<geometry::Rectangle2D>& getViewport() const { return viewport_; }
        void setViewport(std::optional<geometry::Rectangle2D> viewport) { viewport_ = viewport; }

    private:
        paint::Paint fill_ = paint::Color::WHITE;
        std::shared_ptr<transform::Transform> transform_;
        std::optional<geometry::Rectangle2D> viewport_;
    };
}
