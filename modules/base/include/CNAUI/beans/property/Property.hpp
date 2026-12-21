// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "CNAUI/beans/binding/Dependencies.hpp"
#include "CNAUI/beans/property/ReadOnlyProperty.hpp"

namespace cnaui::beans::property
{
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
                valid_ = true;
                if (binding_ && binding_->read)
                    value_ = binding_->read();
            }
            return value_;
        }

        /// Sets the value. Throws std::runtime_error when the property is bound.
        virtual void setValue(T newValue)
        {
            if (isBound())
                throw std::runtime_error(describe() + "A bound value cannot be set.");
            if (detail::valuesEqual(value_, newValue))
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

        /// Keeps both properties equal in both directions; this property first takes the value of
        /// @p other. The link ends when either one is destroyed.
        void bindBidirectional(Property& other)
        {
            if (this == &other)
                throw std::invalid_argument("Cannot bind property to itself");
            unbindBidirectional(other);
            setValue(other.getValue());
            auto link = std::make_shared<Link>(Link{this, &other, false});
            // A listener may end the link while a value passes through it, so each pass holds it.
            const std::weak_ptr<Link> weak = link;
            link->subscriptions[0] = this->addListener(value::ChangeListener<T>(
                [weak](const auto&, const T& old, const T& now) {
                    if (const auto held = weak.lock())
                        held->propagate(held->first, held->second, old, now);
                }));
            link->subscriptions[1] = other.addListener(value::ChangeListener<T>(
                [weak](const auto&, const T& old, const T& now) {
                    if (const auto held = weak.lock())
                        held->propagate(held->second, held->first, old, now);
                }));
            links_.push_back(link);
            other.links_.push_back(link);
        }
        void bindBidirectional(const std::shared_ptr<Property>& other) { bindBidirectional(*other); }

        void unbindBidirectional(Property& other)
        {
            for (std::size_t i = links_.size(); i-- > 0;)
                if (links_[i]->connects(this, &other))
                    removeLink(links_[i]);
        }

        [[nodiscard]] const void* getBean() const override { return bean_; }
        [[nodiscard]] std::string_view getName() const override { return name_; }

    protected:
        /// Called whenever the value may have changed, before any listener.
        virtual void invalidated() {}

        /// Notifies about a change inside the value (for example of an observable collection).
        void fireContentChanged()
        {
            valid_ = false;
            invalidated();
            this->fireValueChangedEvent();
        }

        /// Replaces the value even when the property is bound. For owners only.
        void storeValue(T newValue)
        {
            if (detail::valuesEqual(value_, newValue))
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
            Property* first;
            Property* second;
            bool updating = false;
            util::ScopedSubscription subscriptions[2] = {};

            [[nodiscard]] bool connects(const Property* a, const Property* b) const
            {
                return (first == a && second == b) || (first == b && second == a);
            }
            void propagate(Property* from, Property* to, const T& old, const T& now)
            {
                if (updating)
                    return;
                updating = true;
                try
                {
                    to->setValue(now);
                }
                catch (...)
                {
                    // Restore agreement between the two before reporting, as JavaFX does.
                    try
                    {
                        from->setValue(old);
                    }
                    catch (...)
                    {
                        to->unbindBidirectional(*from);
                    }
                    updating = false;
                    throw;
                }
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
        }

        [[nodiscard]] std::string describe() const { return name_.empty() ? std::string() : std::string(name_) + " : "; }

        mutable T value_{};
        mutable bool valid_ = true;
        const void* bean_ = nullptr;
        std::string_view name_;
        std::unique_ptr<BindingRecord> binding_;
        std::vector<std::shared_ptr<Link>> links_;
    };
}
