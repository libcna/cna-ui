// SPDX-License-Identifier: MIT
#pragma once

#include <string>
#include <string_view>

#include "CNAUI/beans/value/ObservableValue.hpp"
#include "CNAUI/detail/ValueText.hpp"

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
        /// "ReadOnlyIntegerProperty [bean: ..., name: count, value: 10]", as JavaFX writes the read-only view of a
        /// property; a Property writes itself as "IntegerProperty [...]".
        [[nodiscard]] std::string toString() const
        {
            return detail::propertyText(std::string("ReadOnly").append(detail::valueKind<T>()).append("Property"), getBean(), getName(), "value: " + detail::valueText(this->getValue()));
        }
    };
}
