// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/animation/ParentAnimation.hpp"

namespace cnaui::animation
{
    /// Plays animations at the same time.
    class ParallelTransition final : public ParentAnimation
    {
    public:
        explicit ParallelTransition(scene::NodePtr node = nullptr) : ParentAnimation(false, std::move(node), {}) {}
        template <std::derived_from<Animation>... A>
        explicit ParallelTransition(std::shared_ptr<A>... children) : ParentAnimation(false, nullptr, {std::move(children)...})
        {
        }
        template <std::derived_from<Animation>... A>
        explicit ParallelTransition(scene::NodePtr node, std::shared_ptr<A>... children) : ParentAnimation(false, std::move(node), {std::move(children)...})
        {
        }
    };
}
