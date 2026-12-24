// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <memory>
#include <string>
#include <type_traits>

#include "CNAUI/beans/Observable.hpp"

namespace cnaui::beans::value
{
    template <typename T>
    class ObservableValue;

    template <typename T>
    concept NumericValue = std::is_arithmetic_v<T> && !std::is_same_v<T, bool>;
    template <typename T>
    concept TextValue = std::is_same_v<T, std::string>;
    template <typename T>
    concept TruthValue = std::is_same_v<T, bool>;

    /// Called with the observable, its old value and its new value after the value changed.
    template <typename T>
    using ChangeListener = std::function<void(const ObservableValue<T>&, const T&, const T&)>;

    /// An Observable that wraps a value which can be read and observed for changes.
    template <typename T>
    class ObservableValue : public Observable
    {
    public:
        using ValueType = T;

        [[nodiscard]] virtual const T& getValue() const = 0;

        using Observable::subscribe;

        /// Registers an invalidation listener. As in JavaFX, a value that was not computed yet is computed now, so
        /// that the listener hears of the next change: a value that is already invalid cannot become invalid.
        util::Subscription addListener(InvalidationListener listener)
        {
            auto subscription = Observable::addListener(std::move(listener));
            (void)getValue();
            return subscription;
        }

        /// Registers a change listener. Unlike invalidation, this makes the evaluation eager: the
        /// value is recomputed on every invalidation to find out whether it really changed.
        util::Subscription addListener(ChangeListener<T> listener)
        {
            if (!lastValue_)
                lastValue_ = std::make_unique<T>(getValue());
            return changeListeners_.add(std::move(listener));
        }

        /// Calls @p callback with the current value now, and with the new value on every change.
        template <typename F>
            requires(std::is_invocable_v<F&, const T&> && !std::is_invocable_v<F&>)
        util::Subscription subscribe(F callback)
        {
            callback(getValue());
            return addListener(ChangeListener<T>(
                [call = std::move(callback)](const ObservableValue&, const T&, const T& now) mutable { call(now); }));
        }

        /// Calls @p callback with the old and the new value on every change.
        template <typename F>
            requires(std::is_invocable_v<F&, const T&, const T&> && !std::is_invocable_v<F&>)
        util::Subscription subscribe(F callback)
        {
            return addListener(ChangeListener<T>(
                [call = std::move(callback)](const ObservableValue&, const T& old, const T& now) mutable { call(old, now); }));
        }

        /// Fluent expressions. JavaFX spreads these over NumberExpression, BooleanExpression and
        /// StringExpression; here they are constrained by the value type. Each returns a new binding
        /// (shared_ptr<binding::Binding<...>>) that follows this value. An operand is a plain value
        /// or another observable. They are defined in Bindings.hpp, which every property header includes.
        /// @{
        template <typename F>
        [[nodiscard]] auto map(F function) const;

        /// Follows the observable that @p function returns for the value: a shared_ptr or a pointer to
        /// it. The function must return the same observable for the same value.
        template <typename F>
        [[nodiscard]] auto flatMap(F function) const;
        /// The value, or @p other while the value is an empty optional or pointer.
        template <typename U>
        [[nodiscard]] auto orElse(U other) const;
        /// Follows this value while @p condition is true and keeps the last value otherwise.
        [[nodiscard]] auto when(const ObservableValue<bool>& condition) const;

        template <typename U>
        [[nodiscard]] auto add(const U& other) const requires NumericValue<T>;
        template <typename U>
        [[nodiscard]] auto subtract(const U& other) const requires NumericValue<T>;
        template <typename U>
        [[nodiscard]] auto multiply(const U& other) const requires NumericValue<T>;
        template <typename U>
        [[nodiscard]] auto divide(const U& other) const requires NumericValue<T>;
        [[nodiscard]] auto negate() const requires NumericValue<T>;
        template <typename U>
        [[nodiscard]] auto greaterThan(const U& other) const requires(NumericValue<T> || TextValue<T>);
        template <typename U>
        [[nodiscard]] auto greaterThanOrEqualTo(const U& other) const requires(NumericValue<T> || TextValue<T>);
        template <typename U>
        [[nodiscard]] auto lessThan(const U& other) const requires(NumericValue<T> || TextValue<T>);
        template <typename U>
        [[nodiscard]] auto lessThanOrEqualTo(const U& other) const requires(NumericValue<T> || TextValue<T>);
        template <typename U>
        [[nodiscard]] auto isEqualTo(const U& other) const;
        template <typename U>
        [[nodiscard]] auto isNotEqualTo(const U& other) const;
        [[nodiscard]] auto asString() const;
        /// The value in a text, as by Bindings::format(): `size->asString("%d items")`.
        [[nodiscard]] auto asString(const std::string& format) const;

        template <typename U>
        [[nodiscard]] auto concat(const U& other) const requires TextValue<T>;
        [[nodiscard]] auto isEmpty() const requires TextValue<T>;
        [[nodiscard]] auto isNotEmpty() const requires TextValue<T>;
        [[nodiscard]] auto length() const requires TextValue<T>;

        /// `and`, `or` and `not` are C++ keywords, hence the underscores.
        [[nodiscard]] auto and_(const ObservableValue<bool>& other) const requires TruthValue<T>;
        [[nodiscard]] auto or_(const ObservableValue<bool>& other) const requires TruthValue<T>;
        [[nodiscard]] auto not_() const requires TruthValue<T>;
        /// With the result of another expression, which is a pointer. @{
        template <typename U>
        [[nodiscard]] auto and_(const std::shared_ptr<U>& other) const requires TruthValue<T>;
        template <typename U>
        [[nodiscard]] auto or_(const std::shared_ptr<U>& other) const requires TruthValue<T>;
        /// @}
        /// Whether there is no value: a null pointer, an empty optional or an empty text, which stand for the
        /// `null` of JavaFX. @{
        [[nodiscard]] auto isNull() const requires(!NumericValue<T> && !TruthValue<T>);
        [[nodiscard]] auto isNotNull() const requires(!NumericValue<T> && !TruthValue<T>);
        /// @}
        /// @}

    protected:
        /// Tells the listeners that the value may have changed. With @p evenIfEqual the change listeners hear of it also
        /// when the value is the same, as those of a collection property do when its content changes.
        void fireValueChangedEvent(bool evenIfEqual = false)
        {
            fireInvalidation();
            if (changeListeners_.empty())
            {
                lastValue_.reset();
                return;
            }
            const T now = getValue();
            const T old = lastValue_ ? std::move(*lastValue_) : now;
            if (lastValue_)
                *lastValue_ = now;
            else
                lastValue_ = std::make_unique<T>(now);
            if (evenIfEqual || !detail::valuesEqual(old, now))
                changeListeners_.fire(*this, old, now);
        }

        [[nodiscard]] bool hasChangeListeners() const { return !changeListeners_.empty(); }

    private:
        detail::ListenerList<const ObservableValue&, const T&, const T&> changeListeners_;
        std::unique_ptr<T> lastValue_;
    };
}
