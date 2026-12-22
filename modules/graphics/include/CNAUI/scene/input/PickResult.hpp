// SPDX-License-Identifier: MIT
#pragma once

#include <optional>

#include "CNAUI/geometry/Point2D.hpp"
#include "CNAUI/geometry/Point3D.hpp"

namespace cnaui::scene
{
    class Node;
}

namespace cnaui::scene::input
{
    /// What is below the pointer. Scenes are flat: the distance is 0, and there are no faces.
    class PickResult
    {
    public:
        static constexpr int FACE_UNDEFINED = -1;
        PickResult(Node* node, geometry::Point2D point, double distance = 0) : node_(node), point_(point), distance_(distance) {}
        /// The innermost node, or nullptr for the background of the scene.
        [[nodiscard]] Node* getIntersectedNode() const { return node_; }
        /// The point in the coordinates of that node, or of the scene.
        [[nodiscard]] geometry::Point3D getIntersectedPoint() const { return {point_.getX(), point_.getY(), 0}; }
        [[nodiscard]] double getIntersectedDistance() const { return distance_; }
        [[nodiscard]] int getIntersectedFace() const { return FACE_UNDEFINED; }
        [[nodiscard]] std::optional<geometry::Point2D> getIntersectedTexCoord() const { return std::nullopt; }
        [[nodiscard]] std::optional<geometry::Point3D> getIntersectedNormal() const { return std::nullopt; }

    private:
        Node* node_;
        geometry::Point2D point_;
        double distance_;
    };
}
