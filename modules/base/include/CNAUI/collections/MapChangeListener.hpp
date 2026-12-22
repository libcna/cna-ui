// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/collections/ObservableMap.hpp"

namespace cnaui::collections
{
    /// Names the types that describe changes of an ObservableMap.
    template <typename K, typename V>
    struct MapChangeListener
    {
        using Change = typename ObservableMap<K, V>::Change;
        using Function = typename ObservableMap<K, V>::ChangeFunction;
    };
}
