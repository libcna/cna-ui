// SPDX-License-Identifier: MIT
#pragma once

namespace cnaui::scene::shape
{
    /// Which faces of a Shape3D are left out: none, those turned away from the camera, or those turned to it. A face is
    /// turned to the camera when its corners run counter-clockwise on the screen (tools/javafx-probes/WindingLab).
    enum class CullFace
    {
        NONE,
        BACK,
        FRONT,
    };
}
