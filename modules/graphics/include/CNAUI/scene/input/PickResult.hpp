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
    /// What is below the pointer. In a flat scene the distance is 0 and there are no faces; in a scene picked along rays
    /// (one drawn through a camera or with anything out of its plane), as in JavaFX 21 (tools/javafx-probes/PickLab): the
    /// nearest node along the ray, the point in its coordinates, the distance from the eye, the face of a MeshView and
    /// the texture coordinates of a 3D shape; the normal is not given.
    class PickResult
    {
    public:
        static constexpr int FACE_UNDEFINED = -1;
        PickResult(Node* node, geometry::Point2D point, double distance = 0) : node_(node), point_(point.getX(), point.getY(), 0), distance_(distance) {}
        PickResult(Node* node, geometry::Point3D point, double distance, int face, std::optional<geometry::Point2D> texCoord)
            : node_(node), point_(point), distance_(distance), face_(face), texCoord_(texCoord)
        {
        }
        PickResult(Node* node, geometry::Point3D point, double distance, int face, std::optional<geometry::Point3D> normal, std::optional<geometry::Point2D> texCoord)
            : node_(node), point_(point), distance_(distance), face_(face), texCoord_(texCoord), normal_(normal)
        {
        }
        /// The innermost node, or nullptr for the background of the scene.
        [[nodiscard]] Node* getIntersectedNode() const { return node_; }
        /// The point in the coordinates of that node, or of the scene.
        [[nodiscard]] geometry::Point3D getIntersectedPoint() const { return point_; }
        [[nodiscard]] double getIntersectedDistance() const { return distance_; }
        [[nodiscard]] int getIntersectedFace() const { return face_; }
        [[nodiscard]] std::optional<geometry::Point2D> getIntersectedTexCoord() const { return texCoord_; }
        [[nodiscard]] std::optional<geometry::Point3D> getIntersectedNormal() const { return normal_; }

    private:
        Node* node_;
        geometry::Point3D point_;
        double distance_;
        int face_ = FACE_UNDEFINED;
        std::optional<geometry::Point2D> texCoord_;
        std::optional<geometry::Point3D> normal_;
    };
}
