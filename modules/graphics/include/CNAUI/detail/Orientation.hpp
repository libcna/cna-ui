// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/Node.hpp"
#include "CNAUI/scene/input/KeyCode.hpp"
#include "CNAUI/scene/text/Font.hpp"

namespace cnaui::detail
{
    [[nodiscard]] inline bool isRightToLeft(const scene::Node& node) { return node.getEffectiveNodeOrientation() == geometry::NodeOrientation::RIGHT_TO_LEFT; }
    /// 1, or -1 in a node whose x coordinates grow to the left.
    [[nodiscard]] inline double directionOf(const scene::Node& node) { return isRightToLeft(node) ? -1 : 1; }
    /// Arrow keys are about what is seen; controls think from the first item to the last.
    [[nodiscard]] inline scene::input::KeyCode logicalKey(const scene::Node& node, scene::input::KeyCode code)
    {
        using scene::input::KeyCode;
        if (isRightToLeft(node))
        {
            if (code == KeyCode::LEFT)
                return KeyCode::RIGHT;
            if (code == KeyCode::RIGHT)
                return KeyCode::LEFT;
        }
        return code;
    }
    /// LEFT is where a line begins.
    [[nodiscard]] inline scene::text::TextAlignment visualAlignment(const scene::Node& node, scene::text::TextAlignment alignment)
    {
        using scene::text::TextAlignment;
        if (isRightToLeft(node) && (alignment == TextAlignment::LEFT || alignment == TextAlignment::RIGHT))
            return alignment == TextAlignment::LEFT ? TextAlignment::RIGHT : TextAlignment::LEFT;
        return alignment;
    }
}
