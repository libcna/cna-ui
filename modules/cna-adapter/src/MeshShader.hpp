// SPDX-License-Identifier: MIT
#pragma once

#include <string>

namespace cnaui::cna
{
    /// GLSL of the shader that lights a mesh per pixel by JavaFX's formulas (decision 19), the same as the processor's
    /// per vertex (Shape3D.cpp): Lambert's diffuse light, Phong's (R·V)^power highlight, attenuation, range and cone of
    /// point and spot lights, the specular map raising the power by the brightness of its texel and colouring the
    /// highlight, the self-illumination map added; what is transparent is not drawn, so it hides nothing.
    /// @param es GLSL ES (OpenGL ES 3, WebGL 2) rather than desktop GLSL.
    [[nodiscard]] std::string meshVertexShader(bool es);
    [[nodiscard]] std::string meshFragmentShader(bool es);
}
