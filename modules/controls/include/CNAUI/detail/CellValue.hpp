// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <optional>

#include "CNAUI/beans/property/Properties.hpp"

namespace cnaui::detail
{
    /// What a cell value factory returns: a property of the item, an observable that was made for
    /// the cell, or just a value.
    template <typename T>
    class CellValue
    {
        using Observable = beans::value::ObservableValue<T>;

    public:
        CellValue() = default;
        CellValue(std::nullptr_t) {} // NOLINT(google-explicit-constructor)
        /// Follows an observable that lives as long as the item, usually one of its properties.
        CellValue(const Observable& observable) : observable_(&observable) {} // NOLINT(google-explicit-constructor)
        template <typename U>
            requires std::is_convertible_v<U*, const Observable*>
        CellValue(std::shared_ptr<U> observable) : owner_(observable), observable_(observable.get()) // NOLINT(google-explicit-constructor)
        {
        }
        template <typename U>
            requires(std::is_convertible_v<U &&, T> && !std::is_convertible_v<std::remove_cvref_t<U>*, const Observable*> && !std::is_same_v<std::remove_cvref_t<U>, CellValue> &&
                     !std::is_same_v<std::remove_cvref_t<U>, std::nullptr_t>)
        CellValue(U&& value) : value_(std::forward<U>(value)) // NOLINT(google-explicit-constructor)
        {
        }
        [[nodiscard]] T getValue() const { return observable_ != nullptr ? observable_->getValue() : value_; }
        /// Null for a plain value.
        [[nodiscard]] const Observable* observable() const { return observable_; }
        /// Changes the property behind the cell; returns false if there is none that can be changed.
        bool setValue(const T& value) const
        {
            auto* property = dynamic_cast<beans::property::Property<T>*>(const_cast<Observable*>(observable_));
            if (property == nullptr || property->isBound())
                return false;
            property->setValue(value);
            return true;
        }

    private:
        std::shared_ptr<const void> owner_;
        const Observable* observable_ = nullptr;
        T value_{};
    };
}
