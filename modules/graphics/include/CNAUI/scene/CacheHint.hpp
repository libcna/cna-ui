// SPDX-License-Identifier: MIT
#pragma once

namespace cnaui::scene
{
    /// How a cached picture of a node may be reused; see Node::setCache().
    enum class CacheHint { DEFAULT, SPEED, QUALITY, SCALE, ROTATE, SCALE_AND_ROTATE };
}
