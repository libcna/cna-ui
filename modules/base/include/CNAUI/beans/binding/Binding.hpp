// SPDX-License-Identifier: MIT
#pragma once

#include <exception>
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
    ///
    /// A binding of one's own derives from it as from JavaFX's StringBinding and its kin: its constructor
    /// calls bind() with what it depends on, and it overrides computeValue(). It is made with
    /// std::make_shared, as every binding is owned by a shared_ptr:
    ///
    ///     class Greeting : public StringBinding
    ///     {
    ///     public:
    ///         explicit Greeting(const StringProperty& name) : name_(name) { bind(name); }
    ///     protected:
    ///         std::string computeValue() const override { return "Hello, " + name_.get(); }
    ///     private:
    ///         const StringProperty& name_;
    ///     };
    ///     label->textProperty().bind(std::make_shared<Greeting>(field->textProperty()));
    template <typename T>
    class Binding : public value::ObservableValue<T>, public std::enable_shared_from_this<Binding<T>>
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
                if (frozen_ && error_) // what computing threw when the binding was frozen
                    std::rethrow_exception(error_);
                if (!frozen_ || !value_)
                    value_ = computeValue();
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

        /// Marks the value as out of date and tells the listeners, unless it is out of date already.
        void invalidate()
        {
            if (!valid_ || frozen_)
                return;
            valid_ = false;
            onInvalidating();
            this->fireValueChangedEvent();
        }

        /// A binding made by Bindings detaches from its dependencies and keeps its value. For a binding of one's own it
        /// does nothing unless overridden, as in JavaFX (tools/javafx-probes/BindingSubclassLab).
        virtual void dispose()
        {
            if (compute_)
                freeze();
        }

        [[nodiscard]] std::shared_ptr<const Observable> selfReference() const override { return this->shared_from_this(); }

    protected:
        /// For a binding of one's own, which calls bind() and overrides computeValue().
        Binding() = default;

        /// Computes the value when it is asked for and out of date. A binding made by Bindings calls the function it was
        /// made with; a binding of one's own overrides this.
        [[nodiscard]] virtual T computeValue() const { return compute_ ? compute_() : T(); }
        /// Called when the value becomes out of date, before the listeners hear of it.
        virtual void onInvalidating() {}
        /// Makes the value out of date whenever one of @p dependencies changes.
        template <typename... Observables>
        void bind(const Observables&... dependencies)
        {
            dependencies_.add({static_cast<const Observable*>(&dependencies)...}, [this] { invalidate(); }, [this] { freeze(); });
        }
        /// Stops hearing these dependencies, each once; the others are still heard, as in JavaFX 21
        /// (tools/javafx-probes/UnbindLab).
        template <typename... Observables>
        void unbind(const Observables&... dependencies)
        {
            dependencies_.remove({static_cast<const Observable*>(&dependencies)...});
        }

    private:
        void freeze()
        {
            // This is called while a dependency is destroyed, so nothing may be thrown out of it: what computing the last value
            // throws is kept and thrown when the value is asked for.
            try
            {
                (void)getValue();
            }
            catch (...)
            {
                error_ = std::current_exception();
            }
            frozen_ = true; // the dependencies stay: this may be called while one of them tells that it goes away
            compute_ = nullptr;
        }

        std::function<T()> compute_;
        bool frozen_ = false;
        Dependencies dependencies_;
        mutable std::optional<T> value_;
        mutable bool valid_ = false;
        std::exception_ptr error_; ///< what computing threw when the binding was frozen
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
