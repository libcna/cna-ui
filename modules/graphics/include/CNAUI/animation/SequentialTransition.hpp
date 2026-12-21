// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/animation/ParentAnimation.hpp"

namespace cnaui::animation
{
    /// Plays animations one after the other.
    class SequentialTransition final : public ParentAnimation
    {
    public:
        explicit SequentialTransition(scene::NodePtr node = nullptr) : ParentAnimation(true, std::move(node), {}) {}
        template <std::derived_from<Animation>... A>
        explicit SequentialTransition(std::shared_ptr<A>... children) : ParentAnimation(true, nullptr, {std::move(children)...})
        {
        }
        template <std::derived_from<Animation>... A>
        explicit SequentialTransition(scene::NodePtr node, std::shared_ptr<A>... children) : ParentAnimation(true, std::move(node), {std::move(children)...})
        {
        }
    };
}
