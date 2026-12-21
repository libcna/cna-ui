// SPDX-License-Identifier: MIT
#pragma once

#include <functional>

namespace cnaui::util
{
    /// `javafx.util.Callback<P, R>`: a function from P to R.
    template <typename P, typename R>
    using Callback = std::function<R(P)>;
}
