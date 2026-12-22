// SPDX-License-Identifier: MIT
#pragma once

namespace cnaui::application
{
    /// Parts that not every platform has; see Platform::isSupported().
    enum class ConditionalFeature
    {
        GRAPHICS, CONTROLS, MEDIA, WEB, SWT, SWING, FXML, SCENE3D, EFFECT, SHAPE_CLIP, INPUT_METHOD, TRANSPARENT_WINDOW, UNIFIED_WINDOW, TWO_LEVEL_FOCUS, VIRTUAL_KEYBOARD, INPUT_TOUCH,
        INPUT_MULTITOUCH, INPUT_POINTER
    };
}
