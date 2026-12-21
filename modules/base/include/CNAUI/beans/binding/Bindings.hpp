// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <concepts>
#include <format>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "CNAUI/beans/binding/Binding.hpp"

namespace cnaui::beans::binding
{
    template <typename T>
    concept Numeric = std::is_arithmetic_v<T> && !std::is_same_v<T, bool>;

    /// Factory functions for bindings; the counterpart of `javafx.beans.binding.Bindings`.
    ///
    /// The dependencies given to the create functions are the observables whose invalidation must
    /// recompute the value. The function should read only those: anything else it captures by
    /// reference has to outlive the binding.
    class Bindings
    {
    public:
        Bindings() = delete;

        template <typename F, typename... Dependency>
        [[nodiscard]] static auto createObjectBinding(F compute, const Dependency&... dependencies)
        {
            using T = std::decay_t<std::invoke_result_t<F&>>;
            return Binding<T>::create(std::move(compute), {static_cast<const Observable*>(&dependencies)...});
        }
        template <typename F, typename... D>
        [[nodiscard]] static BindingPtr<double> createDoubleBinding(F f, const D&... d) { return make<double>(std::move(f), d...); }
        template <typename F, typename... D>
        [[nodiscard]] static BindingPtr<float> createFloatBinding(F f, const D&... d) { return make<float>(std::move(f), d...); }
        template <typename F, typename... D>
        [[nodiscard]] static BindingPtr<int> createIntegerBinding(F f, const D&... d) { return make<int>(std::move(f), d...); }
        template <typename F, typename... D>
        [[nodiscard]] static BindingPtr<long long> createLongBinding(F f, const D&... d) { return make<long long>(std::move(f), d...); }
        template <typename F, typename... D>
        [[nodiscard]] static BindingPtr<bool> createBooleanBinding(F f, const D&... d) { return make<bool>(std::move(f), d...); }
        template <typename F, typename... D>
        [[nodiscard]] static BindingPtr<std::string> createStringBinding(F f, const D&... d) { return make<std::string>(std::move(f), d...); }

        /// Combines two values with a function.
        template <typename A, typename B, typename F>
        [[nodiscard]] static auto combine(const value::ObservableValue<A>& a, const value::ObservableValue<B>& b, F f)
        {
            return createObjectBinding([&a, &b, f = std::move(f)] { return f(a.getValue(), b.getValue()); }, a, b);
        }
        /// Transforms one value with a function (`ObservableValue.map`).
        template <typename A, typename F>
        [[nodiscard]] static auto map(const value::ObservableValue<A>& a, F f)
        {
            return createObjectBinding([&a, f = std::move(f)] { return f(a.getValue()); }, a);
        }

        template <Numeric A, Numeric B>
        [[nodiscard]] static auto add(const value::ObservableValue<A>& a, const value::ObservableValue<B>& b)
        {
            return combine(a, b, [](A x, B y) { return static_cast<std::common_type_t<A, B>>(x + y); });
        }
        template <Numeric A, Numeric B>
        [[nodiscard]] static auto subtract(const value::ObservableValue<A>& a, const value::ObservableValue<B>& b)
        {
            return combine(a, b, [](A x, B y) { return static_cast<std::common_type_t<A, B>>(x - y); });
        }
        template <Numeric A, Numeric B>
        [[nodiscard]] static auto multiply(const value::ObservableValue<A>& a, const value::ObservableValue<B>& b)
        {
            return combine(a, b, [](A x, B y) { return static_cast<std::common_type_t<A, B>>(x * y); });
        }
        /// Integer division by zero throws std::domain_error when the value is computed.
        template <Numeric A, Numeric B>
        [[nodiscard]] static auto divide(const value::ObservableValue<A>& a, const value::ObservableValue<B>& b)
        {
            return combine(a, b, [](A x, B y) { return divideValues(x, y); });
        }
        template <Numeric A, Numeric B>
        [[nodiscard]] static auto max(const value::ObservableValue<A>& a, const value::ObservableValue<B>& b)
        {
            using C = std::common_type_t<A, B>;
            return combine(a, b, [](A x, B y) { return std::max<C>(static_cast<C>(x), static_cast<C>(y)); });
        }
        template <Numeric A, Numeric B>
        [[nodiscard]] static auto min(const value::ObservableValue<A>& a, const value::ObservableValue<B>& b)
        {
            using C = std::common_type_t<A, B>;
            return combine(a, b, [](A x, B y) { return std::min<C>(static_cast<C>(x), static_cast<C>(y)); });
        }

        template <typename T>
        [[nodiscard]] static BindingPtr<bool> equal(const value::ObservableValue<T>& a, const value::ObservableValue<T>& b)
        {
            return combine(a, b, [](const T& x, const T& y) { return x == y; });
        }
        template <typename T>
        [[nodiscard]] static BindingPtr<bool> notEqual(const value::ObservableValue<T>& a, const value::ObservableValue<T>& b)
        {
            return combine(a, b, [](const T& x, const T& y) { return !(x == y); });
        }

        [[nodiscard]] static BindingPtr<bool> and_(const value::ObservableValue<bool>& a, const value::ObservableValue<bool>& b)
        {
            return combine(a, b, [](bool x, bool y) { return x && y; });
        }
        [[nodiscard]] static BindingPtr<bool> or_(const value::ObservableValue<bool>& a, const value::ObservableValue<bool>& b)
        {
            return combine(a, b, [](bool x, bool y) { return x || y; });
        }
        [[nodiscard]] static BindingPtr<bool> not_(const value::ObservableValue<bool>& a)
        {
            return map(a, [](bool x) { return !x; });
        }

        /// Text made of values and observables, updated when any observable changes.
        template <typename... Part>
        [[nodiscard]] static BindingPtr<std::string> concat(const Part&... parts)
        {
            std::vector<const Observable*> dependencies;
            (addDependency(dependencies, parts), ...);
            return Binding<std::string>::create(
                [... readers = reader(parts)] { return (std::string() + ... + readers()); }, dependencies);
        }

        /// Keeps two properties equal in both directions.
        template <typename PropertyType>
        static void bindBidirectional(PropertyType& a, PropertyType& b) { a.bindBidirectional(b); }
        template <typename PropertyType>
        static void unbindBidirectional(PropertyType& a, PropertyType& b) { a.unbindBidirectional(b); }

        /// `when(condition).then(a).otherwise(b)`.
        [[nodiscard]] static auto when(const value::ObservableValue<bool>& condition);

        template <typename T>
        [[nodiscard]] static std::string textOf(const T& value)
        {
            if constexpr (std::is_convertible_v<const T&, std::string>)
                return value;
            else if constexpr (std::is_same_v<T, bool>)
                return value ? "true" : "false";
            else if constexpr (std::is_arithmetic_v<T>)
                return std::format("{}", value);
            else
                return value.toString();
        }

        template <typename A, typename B>
        [[nodiscard]] static auto divideValues(A x, B y)
        {
            using C = std::common_type_t<A, B>;
            if constexpr (std::is_integral_v<C>)
                if (y == 0)
                    throw std::domain_error("Division by zero in a binding");
            return static_cast<C>(x / y);
        }

    private:
        template <typename T, typename F, typename... D>
        [[nodiscard]] static BindingPtr<T> make(F f, const D&... d)
        {
            return Binding<T>::create([f = std::move(f)]() mutable { return static_cast<T>(f()); },
                                      {static_cast<const Observable*>(&d)...});
        }

        template <typename P>
        static void addDependency(std::vector<const Observable*>& out, const P& part)
        {
            if constexpr (std::is_base_of_v<Observable, P>)
                out.push_back(&part);
            else if constexpr (requires { typename P::element_type; })
                out.push_back(part.get());
        }
        template <typename P>
        [[nodiscard]] static std::function<std::string()> reader(const P& part)
        {
            if constexpr (std::is_base_of_v<Observable, P>)
                return [&part] { return textOf(part.getValue()); };
            else if constexpr (requires { typename P::element_type; })
                return [raw = part.get()] { return textOf(raw->getValue()); }; // owned by the dependencies
            else if constexpr (std::is_convertible_v<const P&, std::string>)
                return [text = std::string(part)] { return text; };
            else
                return [text = textOf(part)] { return text; };
        }
    };

    /// The condition part of `Bindings::when`.
    class When
    {
    public:
        explicit When(const value::ObservableValue<bool>& condition) : condition_(&condition), owner_(condition.selfReference()) {}

        template <typename T>
        class Then
        {
        public:
            Then(const value::ObservableValue<bool>* condition, std::shared_ptr<const Observable> owner, T value)
                : condition_(condition), owner_(std::move(owner)), value_(std::move(value))
            {
            }
            [[nodiscard]] BindingPtr<T> otherwise(T other) const
            {
                return Binding<T>::create([when = condition_, yes = value_, no = std::move(other)] { return when->getValue() ? yes : no; },
                                          {condition_});
            }

        private:
            const value::ObservableValue<bool>* condition_;
            std::shared_ptr<const Observable> owner_;
            T value_;
        };

        template <typename T>
        [[nodiscard]] auto then(T value) const
        {
            if constexpr (std::is_convertible_v<T, std::string>)
                return Then<std::string>(condition_, owner_, std::string(value));
            else
                return Then<T>(condition_, owner_, std::move(value));
        }

    private:
        const value::ObservableValue<bool>* condition_;
        std::shared_ptr<const Observable> owner_;
    };

    inline auto Bindings::when(const value::ObservableValue<bool>& condition) { return When(condition); }
}

namespace cnaui::beans::binding::detail
{
    template <typename U>
    inline constexpr bool isObservable = std::is_base_of_v<Observable, U>;
    template <typename U>
    inline constexpr bool isObservablePtr = requires(const U& u) { u->getValue(); u->selfReference(); };

    /// Applies @p f to an observable and an operand that is a value, an observable or a pointer to one.
    template <typename T, typename U, typename F>
    [[nodiscard]] auto apply(const value::ObservableValue<T>& self, const U& operand, F f)
    {
        if constexpr (isObservable<U>)
            return Bindings::combine(self, operand, std::move(f));
        else if constexpr (isObservablePtr<U>)
            return Bindings::combine(self, *operand, std::move(f));
        else if constexpr (std::is_convertible_v<const U&, std::string>)
            return Bindings::map(self, [f = std::move(f), value = std::string(operand)](const T& x) { return f(x, value); });
        else
            return Bindings::map(self, [f = std::move(f), value = operand](const T& x) { return f(x, value); });
    }
}

namespace cnaui::beans::value
{
    template <typename T>
    template <typename F>
    auto ObservableValue<T>::map(F function) const { return binding::Bindings::map(*this, std::move(function)); }

#define CNAUI_DETAIL_EXPRESSION(name, constraint, body)                                                                    \
    template <typename T>                                                                                                  \
    template <typename U>                                                                                                  \
    auto ObservableValue<T>::name(const U& other) const constraint                                                         \
    {                                                                                                                      \
        return binding::detail::apply(*this, other, [](const auto& x, const auto& y) { return body; });                    \
    }
#define CNAUI_DETAIL_COMMA ,
    CNAUI_DETAIL_EXPRESSION(add, requires NumericValue<T>, x + y)
    CNAUI_DETAIL_EXPRESSION(subtract, requires NumericValue<T>, x - y)
    CNAUI_DETAIL_EXPRESSION(multiply, requires NumericValue<T>, x * y)
    CNAUI_DETAIL_EXPRESSION(divide, requires NumericValue<T>, binding::Bindings::divideValues(x CNAUI_DETAIL_COMMA y))
    CNAUI_DETAIL_EXPRESSION(greaterThan, requires(NumericValue<T> || TextValue<T>), x > y)
    CNAUI_DETAIL_EXPRESSION(greaterThanOrEqualTo, requires(NumericValue<T> || TextValue<T>), x >= y)
    CNAUI_DETAIL_EXPRESSION(lessThan, requires(NumericValue<T> || TextValue<T>), x < y)
    CNAUI_DETAIL_EXPRESSION(lessThanOrEqualTo, requires(NumericValue<T> || TextValue<T>), x <= y)
    CNAUI_DETAIL_EXPRESSION(isEqualTo, , x == y)
    CNAUI_DETAIL_EXPRESSION(isNotEqualTo, , !(x == y))
    CNAUI_DETAIL_EXPRESSION(concat, requires TextValue<T>, x + binding::Bindings::textOf(y))
#undef CNAUI_DETAIL_COMMA
#undef CNAUI_DETAIL_EXPRESSION

    template <typename T>
    auto ObservableValue<T>::negate() const requires NumericValue<T> { return map([](T x) { return static_cast<T>(-x); }); }
    template <typename T>
    auto ObservableValue<T>::asString() const { return map([](const T& x) { return binding::Bindings::textOf(x); }); }
    template <typename T>
    auto ObservableValue<T>::isEmpty() const requires TextValue<T> { return map([](const T& x) { return x.empty(); }); }
    template <typename T>
    auto ObservableValue<T>::isNotEmpty() const requires TextValue<T> { return map([](const T& x) { return !x.empty(); }); }
    /// Length in bytes of the UTF-8 text.
    template <typename T>
    auto ObservableValue<T>::length() const requires TextValue<T> { return map([](const T& x) { return static_cast<int>(x.size()); }); }
    template <typename T>
    auto ObservableValue<T>::and_(const ObservableValue<bool>& other) const requires TruthValue<T> { return binding::Bindings::and_(*this, other); }
    template <typename T>
    auto ObservableValue<T>::or_(const ObservableValue<bool>& other) const requires TruthValue<T> { return binding::Bindings::or_(*this, other); }
    template <typename T>
    auto ObservableValue<T>::not_() const requires TruthValue<T> { return binding::Bindings::not_(*this); }
}
