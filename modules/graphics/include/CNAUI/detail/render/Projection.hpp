// SPDX-License-Identifier: MIT
#pragma once

#include <optional>

#include "CNAUI/detail/render/DrawList.hpp"
#include "CNAUI/geometry/Point3D.hpp"
#include "CNAUI/scene/transform/Transform.hpp"

namespace cnaui::scene
{
    class Camera;
}

namespace cnaui::detail
{
    /// The affine matrix as a 4×4 one.
    [[nodiscard]] Matrix4 toMatrix4(const scene::transform::Matrix& affine);

    /// How a scene or sub-scene of width × height is seen through a camera: points of the scene go to clip coordinates,
    /// whose x / w and y / w are pixels of the viewport (0 at its left and top edges) and z / w the depth from 0 at the
    /// near plane to 1 at the far one. As measured in JavaFX 21 (tools/javafx-probes/ProjectionLab, ParallelClipLab):
    /// - ParallelCamera (and no camera): x and y as they are, and z from -max(width, height) / 2 to +max(width, height) / 2;
    ///   nearClip and farClip are not used.
    /// - PerspectiveCamera: the eye at d = (height / 2) / tan(fieldOfView / 2) (the width with a horizontal field of
    ///   view); without a fixed eye it is before the middle of the viewport, d in front of the plane z = 0, which shows a
    ///   unit as a pixel, and nearClip and farClip are multiples of d; with a fixed eye it is at the origin of the camera,
    ///   looking along z, and they are distances.
    /// In both, the transform of the camera (to the scene, if it is in it) moves the view.
    struct Projection
    {
        Matrix4 matrix;
        /// Where a point of the scene is drawn: the pixel position and the depth; nothing if it is clipped away.
        [[nodiscard]] std::optional<geometry::Point3D> project(geometry::Point3D p) const;
    };

    [[nodiscard]] Projection projectionFor(const scene::Camera* camera, double width, double height);

    /// Where a camera looks from, in its scene: the eye of a PerspectiveCamera; for a ParallelCamera, or none, where
    /// the eye of a PerspectiveCamera with the default field of view would be, which is where JavaFX puts the light
    /// when there is none (tools/javafx-probes/ParallelLightLab).
    struct Eye
    {
        geometry::Point3D position;
        geometry::Point3D look{0, 0, 1}; ///< the direction the camera looks in, of length 1
        bool perspective = false;
    };
    [[nodiscard]] Eye eyeOf(const scene::Camera* camera, double width, double height);
}
