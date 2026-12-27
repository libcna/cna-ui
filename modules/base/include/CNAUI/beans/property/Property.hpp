// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "CNAUI/beans/binding/Dependencies.hpp"
#include "CNAUI/beans/property/ReadOnlyProperty.hpp"
#include "CNAUI/util/StringConverter.hpp"

namespace cnaui::beans::property
{
    /// @internal Two properties of different types that follow each other. Both own it; the end of one
    /// ends it.
    struct ConversionLink
    {
        const void* first;
        const void* second;
        util::ScopedSubscription subscriptions[2] = {};
        bool updating = false;
    };

    /// A writable, bindable value; the storage and binding logic behind every concrete property.
    ///
    /// JavaFX separates abstract `StringProperty`, `StringPropertyBase` and `SimpleStringProperty`.
    /// C++ needs no such split: the property classes are concrete and `SimpleXxxProperty` names the
    /// same type. A class that owns a property and wants to react to it derives from it and
    /// overrides invalidated().
    template <typename T>
    class Property : public ReadOnlyProperty<T>
    {
    public:
        Property() = default;
        explicit Property(T initialValue) : value_(std::move(initialValue)) {}
        /// @param name must outlive the property; property names are string literals.
        Property(const void* bean, std::string_view name, T initialValue = T())
            : value_(std::move(initialValue)), bean_(bean), name_(name)
        {
        }
        ~Property() override
        {
            this->fireDisposed();
            unbindAllBidirectional();
        }

        [[nodiscard]] const T& getValue() const override
        {
            if (!valid_)
            {
                // The value is valid only once the binding has given it: if reading it throws, the next read tries again, as
                // in JavaFX, rather than giving the old value.
                if (binding_ && binding_->read)
                    value_ = binding_->read();
                valid_ = true;
            }
            return value_;
        }

        /// Sets the value. Throws std::runtime_error when the property is bound.
        virtual void setValue(T newValue)
        {
            if (isBound())
                throw std::runtime_error(describe() + "A bound value cannot be set.");
            if (detail::settingChangesNothing(value_, newValue))
                return;
            value_ = std::move(newValue);
            markInvalid();
        }
        void set(T newValue) { setValue(std::move(newValue)); }

        /// Makes this property follow @p source. The source is not owned, except for bindings, which
        /// are; when it is destroyed first, the property becomes unbound and keeps the last value.
        void bind(const value::ObservableValue<T>& source)
        {
            bindTo([&source] { return source.getValue(); }, source);
        }
        /// Follows a value of another type that converts to T, for example an int from a double.
        template <typename U>
            requires(!std::is_same_v<T, U> && std::is_convertible_v<const U&, T>)
        void bind(const value::ObservableValue<U>& source)
        {
            bindTo([&source] { return static_cast<T>(source.getValue()); }, source);
        }
        template <typename Source>
        void bind(const std::shared_ptr<Source>& source)
        {
            if (!source)
                throw std::invalid_argument("Cannot bind to null");
            bind(*source);
        }

        /// Ends the binding; the property keeps the value it had.
        void unbind()
        {
            if (!binding_)
                return;
            (void)getValue();
            binding_.reset();
        }
        [[nodiscard]] bool isBound() const { return binding_ != nullptr; }
        /// "IntegerProperty [bean: ..., name: count, value: 10]"; a bound property that has not computed its value
        /// since its source changed writes "bound, invalid" and does not compute it, as in JavaFX.
        [[nodiscard]] std::string toString() const
        {
            const std::string state = !isBound() ? "value: " + detail::valueText(getValue()) : valid_ ? "bound, value: " + detail::valueText(value_) : std::string("bound, invalid");
            return detail::propertyText(std::string(detail::valueKind<T>()).append("Property"), bean_, name_, state);
        }

        /// Keeps both properties equal in both directions; this property first takes the value of
        /// @p other. The link ends when either one is destroyed.
        void bindBidirectional(Property& other)
        {
            if (this == &other)
                throw std::invalid_argument("Cannot bind property to itself");
            unbindBidirectional(other);
            setValue(other.getValue());
            auto link = std::make_shared<Link>(this, &other, getValue());
            // A listener may end the link while a value passes through it, so each pass holds it. The link listens
            // for invalidation, which comes before the change listeners: as in JavaFX, the other property and its
            // listeners hear of a new value first.
            const std::weak_ptr<Link> weak = link;
            link->subscriptions[0] = this->Observable::addListener(InvalidationListener([weak](const Observable&) {
                if (const auto held = weak.lock())
                    held->propagate(held->first, held->second);
            }));
            link->subscriptions[1] = other.Observable::addListener(InvalidationListener([weak](const Observable&) {
                if (const auto held = weak.lock())
                    held->propagate(held->second, held->first);
            }));
            links_.push_back(link);
            other.links_.push_back(link);
        }
        void bindBidirectional(const std::shared_ptr<Property>& other) { bindBidirectional(*other); }

        /// Keeps this text and a value of another type equal. This property takes the text of the value first. If a
        /// text cannot be converted, the other property gets its default value, as in JavaFX. A converter for
        /// one type of number, such as NumberStringConverter, serves for all of them.
        template <typename U, typename Converter>
            requires(std::is_same_v<T, std::string> && requires(const Converter& c, const U& u) { c.toString(u); static_cast<U>(c.fromString(std::string())); })
        void bindBidirectional(Property<U>& other, std::shared_ptr<Converter> converter)
        {
            if (!converter)
                throw std::invalid_argument("bindBidirectional: the converter is null");
            unbindBidirectional(other);
            setValue(converter->toString(other.getValue()));
            auto link = std::make_shared<ConversionLink>(this, &other);
            const std::weak_ptr<ConversionLink> weak = link;
            const auto once = [weak](const auto& action) {
                const auto held = weak.lock();
                if (!held || std::exchange(held->updating, true))
                    return;
                struct Reset
                {
                    bool& flag;
                    ~Reset() { flag = false; }
                } reset{held->updating};
                action();
            };
            // Invalidation comes before the change listeners: as in JavaFX 21 (tools/javafx-probes/BidiConverterLab), the
            // other property and its listeners hear of a new value first.
            link->subscriptions[0] = this->Observable::addListener(InvalidationListener([once, converter, &other, this](const Observable&) {
                once([&] {
                    U value{};
                    try
                    {
                        value = static_cast<U>(converter->fromString(getValue()));
                    }
                    catch (const std::exception&) // the user may be in the middle of typing
                    {
                    }
                    other.setValue(std::move(value));
                });
            }));
            link->subscriptions[1] = other.Observable::addListener(InvalidationListener([once, converter, &other, this](const Observable&) { once([&] { setValue(converter->toString(other.getValue())); }); }));
            conversions_.push_back(link);
            other.conversions_.push_back(link);
        }
        template <typename U>
        void unbindBidirectional(Property<U>& other)
        {
            const auto connects = [&](const auto& link) { return (link->first == this && link->second == &other) || (link->first == &other && link->second == this); };
            for (const auto& link : conversions_)
                if (connects(link))
                    for (auto& subscription : link->subscriptions)
                        subscription = {};
            std::erase_if(conversions_, connects);
            std::erase_if(other.conversions_, connects);
        }

        void unbindBidirectional(Property& other)
        {
            this->template unbindBidirectional<T>(other);
            for (std::size_t i = links_.size(); i-- > 0;)
                if (links_[i]->connects(this, &other))
                    removeLink(links_[i]);
        }

        [[nodiscard]] const void* getBean() const override { return bean_; }
        [[nodiscard]] std::string_view getName() const override { return name_; }

    protected:
        /// Called whenever the value may have changed, before any listener.
        virtual void invalidated() {}
        /// Called after the listeners have heard that the value may have changed (not for a change of the content).
        virtual void notified() {}

        /// Notifies about a change inside the value (for example of an observable collection): the change listeners
        /// hear of it with the same value as old and new one, as in JavaFX.
        void fireContentChanged()
        {
            valid_ = false;
            invalidated();
            this->fireValueChangedEvent(true);
        }

        /// Replaces the value even when the property is bound. For owners only.
        void storeValue(T newValue)
        {
            if (detail::settingChangesNothing(value_, newValue))
                return;
            value_ = std::move(newValue);
            markInvalid();
        }

    private:
        struct BindingRecord
        {
            std::function<T()> read;
            binding::Dependencies dependencies;
        };

        struct Link
        {
            Link(Property* a, Property* b, T value) : first(a), second(b), agreed(std::move(value)) {}
            Property* first;
            Property* second;
            T agreed; ///< the value that both had last
            bool updating = false;
            util::ScopedSubscription subscriptions[2] = {};

            [[nodiscard]] bool connects(const Property* a, const Property* b) const
            {
                return (first == a && second == b) || (first == b && second == a);
            }
            void propagate(Property* from, Property* to)
            {
                if (updating)
                    return;
                updating = true;
                const T now = from->getValue();
                try
                {
                    to->setValue(now);
                }
                catch (...)
                {
                    // Restore agreement between the two before reporting, as JavaFX does.
                    try
                    {
                        from->setValue(agreed);
                    }
                    catch (...)
                    {
                        to->unbindBidirectional(*from);
                    }
                    updating = false;
                    throw;
                }
                agreed = now;
                updating = false;
            }
        };

        void bindTo(std::function<T()> read, const Observable& source)
        {
            if (static_cast<const Observable*>(this) == &source)
                throw std::invalid_argument("Cannot bind property to itself");
            auto record = std::make_unique<BindingRecord>();
            record->read = std::move(read);
            record->dependencies.set(
                {&source}, [this] { markInvalid(); }, [this] { unbind(); });
            binding_ = std::move(record);
            markInvalid();
        }

        void markInvalid()
        {
            if (!valid_)
                return;
            valid_ = false;
            invalidated();
            this->fireValueChangedEvent();
            notified();
        }

        void removeLink(std::shared_ptr<Link> link)
        {
            std::erase(link->first->links_, link);
            std::erase(link->second->links_, link);
        }
        void unbindAllBidirectional()
        {
            while (!links_.empty())
                removeLink(links_.back());
            for (const auto& link : conversions_) // the other property only keeps the empty link
                for (auto& subscription : link->subscriptions)
                    subscription = {};
            conversions_.clear();
        }

        [[nodiscard]] std::string describe() const { return name_.empty() ? std::string() : std::string(name_) + " : "; }

        mutable T value_{};
        mutable bool valid_ = true;
        const void* bean_ = nullptr;
        std::string_view name_;
        std::unique_ptr<BindingRecord> binding_;
        std::vector<std::shared_ptr<Link>> links_;
        template <typename U>
        friend class Property;
        std::vector<std::shared_ptr<ConversionLink>> conversions_;
    };
}
