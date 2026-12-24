// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/Camera.hpp"

namespace cnaui::scene
{
    /// Looks with perspective. With fixedEyeAtCameraZero false, the default, the eye is placed so that the plane z = 0
    /// shows a unit as a pixel with the origin at the top left corner, as a ParallelCamera does, wherever the camera
    /// is moved; with true, the eye is at the origin of the camera and looks along its z axis.
    class PerspectiveCamera : public Camera
    {
    public:
        PerspectiveCamera() : PerspectiveCamera(false) {}
        explicit PerspectiveCamera(bool fixedEyeAtCameraZero)
            : fixedEyeAtCameraZero_(fixedEyeAtCameraZero), fieldOfView_(this, "fieldOfView", 30.0, [this] { requestRepaint(); }),
              verticalFieldOfView_(this, "verticalFieldOfView", true, [this] { requestRepaint(); })
        {
        }
        [[nodiscard]] bool isFixedEyeAtCameraZero() const { return fixedEyeAtCameraZero_; }
        /// The angle of view in degrees, from one edge to the other: of the height if verticalFieldOfView, else of the
        /// width.
        CNAUI_PROPERTY(double, FieldOfView, fieldOfView)
        CNAUI_BOOL_PROPERTY(VerticalFieldOfView, verticalFieldOfView)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "PerspectiveCamera"; }

    private:
        bool fixedEyeAtCameraZero_;
        css::OwnedProperty<double> fieldOfView_;
        css::OwnedProperty<bool> verticalFieldOfView_;
    };
}
