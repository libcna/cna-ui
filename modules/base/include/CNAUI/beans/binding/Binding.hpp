// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "CNAUI/beans/binding/Dependencies.hpp"
#include "CNAUI/beans/value/ObservableValue.hpp"
#include "CNAUI/detail/ValueText.hpp"

namespace cnaui::beans::binding
{
    /// A value computed lazily from other observables.
    ///
    /// Bindings are created through Bindings or the fluent methods of properties and are always
    /// owned by a shared_ptr. A chain such as `a.add(b)->multiply(2)` keeps its intermediate
    /// bindings alive; properties at its start are referenced without ownership. When such a
    /// property is destroyed the binding keeps its last value.
    template <typename T>
    class Binding final : public value::ObservableValue<T>, public std::enable_shared_from_this<Binding<T>>
    {
        struct Token
        {
        };

    public:
        Binding(Token, std::function<T()> compute) : compute_(std::move(compute)) {}
        ~Binding() override { this->fireDisposed(); }

        [[nodiscard]] static std::shared_ptr<Binding> create(std::function<T()> compute,
                                                             const std::vector<const Observable*>& dependencies)
        {
            auto binding = std::make_shared<Binding>(Token(), std::move(compute));
            auto* self = binding.get();
            binding->dependencies_.set(
                dependencies, [self] { self->invalidate(); }, [self] { self->freeze(); });
            return binding;
        }

        [[nodiscard]] const T& getValue() const override
        {
            if (!valid_)
            {
                if (compute_)
                    value_ = compute_();
                valid_ = true;
            }
            return *value_;
        }
        [[nodiscard]] const T& get() const { return getValue(); }

        [[nodiscard]] bool isValid() const { return valid_; }
        /// "IntegerBinding [value: 3]", or "IntegerBinding [invalid]" before it has computed its value, which it does
        /// not compute for this, as in JavaFX.
        [[nodiscard]] std::string toString() const
        {
            return std::string(detail::valueKind<T>()).append("Binding [").append(valid_ && value_ ? "value: " + detail::valueText(*value_) : std::string("invalid")) + "]";
        }

        void invalidate()
        {
            if (!valid_ || !compute_)
                return;
            valid_ = false;
            this->fireValueChangedEvent();
        }

        /// Detaches from the dependencies; the current value stays.
        void dispose() { freeze(); }

        [[nodiscard]] std::shared_ptr<const Observable> selfReference() const override { return this->shared_from_this(); }

    private:
        void freeze()
        {
            (void)getValue();
            compute_ = nullptr;
        }

        std::function<T()> compute_;
        Dependencies dependencies_;
        mutable std::optional<T> value_;
        mutable bool valid_ = false;
    };

    using BooleanBinding = Binding<bool>;
    using IntegerBinding = Binding<int>;
    using LongBinding = Binding<long long>;
    using FloatBinding = Binding<float>;
    using DoubleBinding = Binding<double>;
    using StringBinding = Binding<std::string>;
    template <typename T>
    using ObjectBinding = Binding<T>;
    template <typename T>
    using BindingPtr = std::shared_ptr<Binding<T>>;
}
