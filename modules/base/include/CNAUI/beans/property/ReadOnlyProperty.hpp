// SPDX-License-Identifier: MIT
#pragma once

#include <string_view>

#include "CNAUI/beans/value/ObservableValue.hpp"

namespace cnaui::beans::property
{
    /// An ObservableValue that knows which object it belongs to and what it is called.
    template <typename T>
    class ReadOnlyProperty : public value::ObservableValue<T>
    {
    public:
        /// The object that contains this property, or nullptr. `void*` replaces Java's `Object`.
        [[nodiscard]] virtual const void* getBean() const = 0;
        [[nodiscard]] virtual std::string_view getName() const = 0;
        [[nodiscard]] const T& get() const { return this->getValue(); }
    };
}
