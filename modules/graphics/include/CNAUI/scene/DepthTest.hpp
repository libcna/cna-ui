// SPDX-License-Identifier: MIT
#pragma once

namespace cnaui::scene
{
    /// Whether a node is tested against the depth buffer when it is drawn: as its parent is (INHERIT), always or never.
    enum class DepthTest { DISABLE, ENABLE, INHERIT };
}
