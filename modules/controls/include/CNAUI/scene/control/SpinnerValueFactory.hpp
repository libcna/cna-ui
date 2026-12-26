// SPDX-License-Identifier: MIT
#pragma once

#include <cmath>

#include "CNAUI/util/Subscription.hpp"
#include "CNAUI/detail/ListenerList.hpp"
#include "CNAUI/collections/ObservableList.hpp"
#include "CNAUI/detail/DefaultConverter.hpp"
#include "CNAUI/detail/PropertyMacros.hpp"

namespace cnaui::scene::control
{
    class IntegerSpinnerValueFactory;
    class DoubleSpinnerValueFactory;
    template <typename T>
    class ListSpinnerValueFactory;

    /// The values of a Spinner and what the arrows do.
    template <typename T>
    class SpinnerValueFactory
    {
    public:
        /// The names that these classes have in JavaFX: `SpinnerValueFactory<int>::IntegerSpinnerValueFactory`.
        using IntegerSpinnerValueFactory = control::IntegerSpinnerValueFactory;
        using DoubleSpinnerValueFactory = control::DoubleSpinnerValueFactory;
        using ListSpinnerValueFactory = control::ListSpinnerValueFactory<T>;

        SpinnerValueFactory() : value_(this, "value", T(), [this] { valueChanged(); }), converter_(this, "converter", detail::defaultConverter<T>()), wrapAround_(this, "wrapAround", false) {}
        virtual ~SpinnerValueFactory() = default;
        SpinnerValueFactory(const SpinnerValueFactory&) = delete;
        SpinnerValueFactory& operator=(const SpinnerValueFactory&) = delete;
        CNAUI_PROPERTY(T, Value, value)
        CNAUI_PROPERTY(std::shared_ptr<util::StringConverter<T>>, Converter, converter)
        /// Whether the first value follows the last one.
        CNAUI_BOOL_PROPERTY(WrapAround, wrapAround)
        virtual void increment(int steps) = 0;
        virtual void decrement(int steps) = 0;

    protected:
        virtual void valueChanged() {}

    private:
        css::OwnedProperty<T> value_;
        css::OwnedProperty<std::shared_ptr<util::StringConverter<T>>> converter_;
        css::OwnedProperty<bool> wrapAround_;
    };

    /// Numbers from min to max. In JavaFX it is a class inside SpinnerValueFactory.
    class IntegerSpinnerValueFactory : public SpinnerValueFactory<int>
    {
    public:
        IntegerSpinnerValueFactory(int min, int max) : IntegerSpinnerValueFactory(min, max, min) {}
        IntegerSpinnerValueFactory(int min, int max, int initialValue, int amountToStepBy = 1)
            : min_(this, "min", min, [this] { limitsChanged(true); }), max_(this, "max", max, [this] { limitsChanged(false); }), amountToStepBy_(this, "amountToStepBy", amountToStepBy)
        {
            setValue(initialValue >= min && initialValue <= max ? initialValue : min);
            ready_ = true;
        }
        CNAUI_PROPERTY(int, Min, min)
        CNAUI_PROPERTY(int, Max, max)
        CNAUI_PROPERTY(int, AmountToStepBy, amountToStepBy)
        void increment(int steps) override { step(steps); }
        void decrement(int steps) override { step(-static_cast<long long>(steps)); }

    protected:
        void valueChanged() override
        {
            if (ready_ && getMin() <= getMax() && getValue() != std::clamp(getValue(), getMin(), getMax()))
                setValue(std::clamp(getValue(), getMin(), getMax()));
        }

    private:
        /// A limit does not pass the other one, as in JavaFX: a minimum above the maximum becomes the maximum.
        void limitsChanged(bool min)
        {
            if (getMin() > getMax())
                return min ? setMin(getMax()) : setMax(getMin());
            valueChanged();
        }
        void step(long long steps)
        {
            long long value = getValue() + steps * getAmountToStepBy();
            const long long low = getMin(), count = getMax() - low + 1;
            if (isWrapAround() && count > 0)
                value = low + ((value - low) % count + count) % count;
            setValue(static_cast<int>(std::clamp<long long>(value, low, std::max<long long>(low, getMax()))));
        }
        css::OwnedProperty<int> min_, max_, amountToStepBy_;
        bool ready_ = false;
    };

    /// Numbers from min to max, shown with at most two decimal places.
    class DoubleSpinnerValueFactory : public SpinnerValueFactory<double>
    {
        struct TwoPlaces final : util::StringConverter<double>
        {
            [[nodiscard]] std::string toString(const double& value) const override
            {
                auto text = std::format("{:.2f}", value);
                text.erase(text.find_last_not_of('0') + 1);
                if (text.back() == '.')
                    text.pop_back();
                return text == "-0" ? "0" : text;
            }
            [[nodiscard]] double fromString(const std::string& text) const override { return detail::BasicConverter<double>().fromString(text); }
        };

    public:
        DoubleSpinnerValueFactory(double min, double max) : DoubleSpinnerValueFactory(min, max, min) {}
        DoubleSpinnerValueFactory(double min, double max, double initialValue, double amountToStepBy = 1)
            : min_(this, "min", min, [this] { limitsChanged(true); }), max_(this, "max", max, [this] { limitsChanged(false); }), amountToStepBy_(this, "amountToStepBy", amountToStepBy)
        {
            setConverter(std::make_shared<TwoPlaces>());
            setValue(initialValue >= min && initialValue <= max ? initialValue : min);
            ready_ = true;
        }
        CNAUI_PROPERTY(double, Min, min)
        CNAUI_PROPERTY(double, Max, max)
        CNAUI_PROPERTY(double, AmountToStepBy, amountToStepBy)
        void increment(int steps) override { step(steps); }
        void decrement(int steps) override { step(-static_cast<double>(steps)); }

    protected:
        void valueChanged() override
        {
            if (ready_ && getMin() <= getMax() && getValue() != std::clamp(getValue(), getMin(), getMax()))
                setValue(std::clamp(getValue(), getMin(), getMax()));
        }

    private:
        /// A limit does not pass the other one, as in JavaFX.
        void limitsChanged(bool min)
        {
            if (getMin() > getMax())
                return min ? setMin(getMax()) : setMax(getMin());
            valueChanged();
        }

        void step(double steps)
        {
            // Rounded, so that 0.1 + 0.1 + 0.1 is 0.3.
            const double value = std::round((getValue() + steps * getAmountToStepBy()) * 1e10) / 1e10;
            if (isWrapAround() && (value > getMax() || value < getMin()))
                return setValue(value > getMax() ? getMin() : getMax());
            setValue(std::clamp(value, getMin(), std::max(getMin(), getMax())));
        }
        css::OwnedProperty<double> min_, max_, amountToStepBy_;
        bool ready_ = false;
    };

    /// The items of a list, one after the other.
    template <typename T>
    class ListSpinnerValueFactory : public SpinnerValueFactory<T>
    {
    public:
        using ItemsPtr = std::shared_ptr<collections::ObservableList<T>>;
        explicit ListSpinnerValueFactory(ItemsPtr items) : items_(this, "items", std::move(items), [this] { watchItems(); })
        {
            if (getItems() && !getItems()->isEmpty())
                this->setValue(getItems()->get(0));
            watchItems();
        }
        CNAUI_PROPERTY(ItemsPtr, Items, items)
        void increment(int steps) override { step(steps); }
        void decrement(int steps) override { step(-steps); }

    protected:
        /// The value is one of the items, as in JavaFX: another one is not taken.
        void valueChanged() override
        {
            const int index = getItems() ? getItems()->indexOf(this->getValue()) : -1;
            if (index >= 0 || !getItems() || getItems()->isEmpty())
            {
                index_ = std::max(0, index);
                last_ = this->getValue();
            }
            else if (!detail::valuesEqual(this->getValue(), last_))
                this->setValue(T(last_));
        }

    private:
        /// When the items change, the item at the place of the value takes over, whether the value is still among them or
        /// not, and the first one when that place is gone; without items there is no value. JavaFX 21 keeps the index, not
        /// the value (tools/javafx-probes/SpinnerListLab: with "c" shown, removing "a" shows "d", inserting before shows "b").
        void watchItems()
        {
            changes_ = {};
            if (getItems())
                changes_ = getItems()->subscribe([this] { itemsChanged(); });
            itemsChanged();
        }
        void itemsChanged()
        {
            const int count = getItems() ? getItems()->size() : 0;
            if (count == 0)
            {
                last_ = T();
                return this->setValue(T());
            }
            if (index_ >= count)
                index_ = 0;
            last_ = getItems()->get(index_);
            this->setValue(T(last_));
        }
        util::ScopedSubscription changes_;
        int index_ = 0;
        T last_ = T();
        void step(int steps)
        {
            const int count = getItems() ? getItems()->size() : 0;
            if (count == 0)
                return;
            int index = getItems()->indexOf(this->getValue()) + steps;
            index = this->isWrapAround() ? (index % count + count) % count : std::clamp(index, 0, count - 1);
            this->setValue(getItems()->get(index));
        }
        css::OwnedProperty<ItemsPtr> items_;
    };
}
