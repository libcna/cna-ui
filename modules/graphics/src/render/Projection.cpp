// SPDX-License-Identifier: MIT
#include "CNAUI/detail/render/Projection.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "CNAUI/scene/ParallelCamera.hpp"
#include "CNAUI/scene/PerspectiveCamera.hpp"

namespace cnaui::detail
{
    Matrix4 toMatrix4(const scene::transform::Matrix& a)
    {
        return {{a.getMxx(), a.getMxy(), a.getMxz(), a.getTx(), a.getMyx(), a.getMyy(), a.getMyz(), a.getTy(), a.getMzx(), a.getMzy(), a.getMzz(), a.getTz(), 0, 0, 0, 1}};
    }

    std::optional<geometry::Point3D> Projection::project(geometry::Point3D p) const
    {
        const auto c = matrix.transform(p.getX(), p.getY(), p.getZ());
        if (c[3] <= 0)
            return std::nullopt;
        const double depth = c[2] / c[3];
        if (depth < 0 || depth > 1)
            return std::nullopt;
        return geometry::Point3D(c[0] / c[3], c[1] / c[3], depth);
    }

    namespace
    {
        /// From the scene into the space of the camera: the inverse of where the camera is.
        Matrix4 view(const scene::Camera* camera)
        {
            if (camera == nullptr)
                return {};
            const auto where = camera->getLocalToSceneTransform(); // up to the root of its scene or sub-scene, or its own
            return where.determinant() == 0 ? Matrix4() : toMatrix4(where.createInverse());
        }
    }

    Projection projectionFor(const scene::Camera* camera, double width, double height)
    {
        const auto* perspective = dynamic_cast<const scene::PerspectiveCamera*>(camera);
        if (perspective == nullptr)
        {
            // An orthographic view whose depth runs from -max / 2 to +max / 2, mapped to 0 .. 1.
            const double half = std::max(width, height) / 2;
            Matrix4 p;
            p.m[10] = half > 0 ? 1 / (2 * half) : 0;
            p.m[11] = 0.5;
            return {p * view(camera)};
        }
        // A point at distance e in front of the eye, e = z (fixed eye) or z + d (the eye d before the plane z = 0), is
        // drawn at width / 2 + d (x - eyeX) / e; with the eye of the moving camera at x = width / 2 that is (d x + width / 2 z) / e
        // in both cases, so only w differs.
        const double half = (perspective->isVerticalFieldOfView() ? height : width) / 2;
        const double d = half / std::tan(perspective->getFieldOfView() * std::numbers::pi / 360);
        const bool fixedEye = perspective->isFixedEyeAtCameraZero();
        const double eyeBehind = fixedEye ? 0 : d; // the distance is z + eyeBehind
        const double unit = fixedEye ? 1 : d;      // clips in distances, or in multiples of d
        const double near = perspective->getNearClip() * unit, far = perspective->getFarClip() * unit;
        Matrix4 p;
        p.m = {d, 0, width / 2, 0, 0, d, height / 2, 0, 0, 0, far / (far - near), far * (eyeBehind - near) / (far - near), 0, 0, 1, eyeBehind};
        return {p * view(camera)};
    }

    Eye eyeOf(const scene::Camera* camera, double width, double height)
    {
        const auto* perspective = dynamic_cast<const scene::PerspectiveCamera*>(camera);
        const double fieldOfView = perspective != nullptr ? perspective->getFieldOfView() : 30;
        const double half = (perspective == nullptr || perspective->isVerticalFieldOfView() ? height : width) / 2;
        const double d = half / std::tan(fieldOfView * std::numbers::pi / 360);
        const geometry::Point3D local = perspective != nullptr && perspective->isFixedEyeAtCameraZero() ? geometry::Point3D(0, 0, 0) : geometry::Point3D(width / 2, height / 2, -d);
        Eye eye{local, {0, 0, 1}, perspective != nullptr};
        if (camera != nullptr)
        {
            const auto where = camera->getLocalToSceneTransform();
            eye.position = where.transform(local);
            eye.look = where.deltaTransform(geometry::Point3D(0, 0, 1)).normalize();
        }
        return eye;
    }
}
