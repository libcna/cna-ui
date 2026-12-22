// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/collections/ObservableSet.hpp"

namespace cnaui::collections
{
    /// Names the types that describe changes of an ObservableSet.
    template <typename T>
    struct SetChangeListener
    {
        using Change = typename ObservableSet<T>::Change;
        using Function = typename ObservableSet<T>::ChangeFunction;
    };
}
