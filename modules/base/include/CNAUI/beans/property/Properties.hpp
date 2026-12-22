// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <string>
#include <utility>

#include "CNAUI/beans/binding/Bindings.hpp"
#include "CNAUI/beans/property/Property.hpp"
#include "CNAUI/collections/ObservableList.hpp"
#include "CNAUI/collections/ObservableMap.hpp"
#include "CNAUI/collections/ObservableSet.hpp"

namespace cnaui::beans::property
{
    template <typename T>
    using ObjectProperty = Property<T>;
    using StringProperty = Property<std::string>;
    using BooleanProperty = Property<bool>;
    using IntegerProperty = Property<int>;
    using LongProperty = Property<long long>;
    using FloatProperty = Property<float>;
    using DoubleProperty = Property<double>;

    template <typename T>
    using SimpleObjectProperty = ObjectProperty<T>;
    using SimpleStringProperty = StringProperty;
    using SimpleBooleanProperty = BooleanProperty;
    using SimpleIntegerProperty = IntegerProperty;
    using SimpleLongProperty = LongProperty;
    using SimpleFloatProperty = FloatProperty;
    using SimpleDoubleProperty = DoubleProperty;

    template <typename T>
    using ReadOnlyObjectProperty = ReadOnlyProperty<T>;
    using ReadOnlyStringProperty = ReadOnlyProperty<std::string>;
    using ReadOnlyBooleanProperty = ReadOnlyProperty<bool>;
    using ReadOnlyIntegerProperty = ReadOnlyProperty<int>;
    using ReadOnlyLongProperty = ReadOnlyProperty<long long>;
    using ReadOnlyFloatProperty = ReadOnlyProperty<float>;
    using ReadOnlyDoubleProperty = ReadOnlyProperty<double>;

    /// A property that its owner can write and publishes as read-only.
    ///
    /// JavaFX creates a second, synchronized object for getReadOnlyProperty(). Here the caller gets
    /// the same object through its ReadOnlyProperty interface.
    template <typename T>
    class ReadOnlyWrapper : public Property<T>
    {
    public:
        using Property<T>::Property;
        [[nodiscard]] ReadOnlyProperty<T>& getReadOnlyProperty() { return *this; }
        [[nodiscard]] const ReadOnlyProperty<T>& getReadOnlyProperty() const { return *this; }
    };
    template <typename T>
    using ReadOnlyObjectWrapper = ReadOnlyWrapper<T>;
    using ReadOnlyStringWrapper = ReadOnlyWrapper<std::string>;
    using ReadOnlyBooleanWrapper = ReadOnlyWrapper<bool>;
    using ReadOnlyIntegerWrapper = ReadOnlyWrapper<int>;
    using ReadOnlyLongWrapper = ReadOnlyWrapper<long long>;
    using ReadOnlyFloatWrapper = ReadOnlyWrapper<float>;
    using ReadOnlyDoubleWrapper = ReadOnlyWrapper<double>;

    /// A property holding a shared observable collection. It notifies its listeners both when it is
    /// given another collection and when the content of the current one changes.
    template <typename Collection>
    class CollectionProperty : public Property<std::shared_ptr<Collection>>
    {
        using Base = Property<std::shared_ptr<Collection>>;

    public:
        CollectionProperty() : CollectionProperty(nullptr, {}) {}
        explicit CollectionProperty(std::shared_ptr<Collection> initial) : CollectionProperty(nullptr, {}, std::move(initial)) {}
        CollectionProperty(const void* bean, std::string_view name, std::shared_ptr<Collection> initial = nullptr)
            : Base(bean, name, std::move(initial))
        {
            observe();
        }

        [[nodiscard]] int getSize() const { return this->getValue() ? this->getValue()->size() : 0; }
        [[nodiscard]] bool isEmpty() const { return getSize() == 0; }
        /// Follow the content of the current collection.
        [[nodiscard]] ReadOnlyIntegerProperty& sizeProperty() { return counts().size; }
        [[nodiscard]] ReadOnlyBooleanProperty& emptyProperty() { return counts().empty; }
        /// Keep the content of the current collection equal to that of @p other until the subscription ends.
        util::Subscription bindContent(Collection& other) { return binding::Bindings::bindContent(*this->getValue(), other); }
        util::Subscription bindContentBidirectional(Collection& other) { return binding::Bindings::bindContentBidirectional(*this->getValue(), other); }
        Collection* operator->() const { return this->getValue().get(); }
        Collection& operator*() const { return *this->getValue(); }

    protected:
        void invalidated() override { observe(); }

    private:
        void observe()
        {
            const auto& current = this->getValue();
            if (current == observed_.lock() && (current == nullptr) == !observing_)
                return;
            observed_ = current;
            observing_ = current != nullptr;
            subscription_ = current ? util::ScopedSubscription(current->addListener(
                                          InvalidationListener([this](const Observable&) { this->fireContentChanged(); })))
                                    : util::ScopedSubscription();
        }

        struct Counts
        {
            explicit Counts(const void* bean) : size(bean, "size"), empty(bean, "empty") {}
            ReadOnlyIntegerWrapper size;
            ReadOnlyBooleanWrapper empty;
            util::ScopedSubscription subscription;
        };
        Counts& counts()
        {
            if (!counts_)
            {
                counts_ = std::make_unique<Counts>(this);
                const auto count = [this] {
                    counts_->size.set(getSize());
                    counts_->empty.set(isEmpty());
                };
                count();
                counts_->subscription = util::Subscription(this->addListener(InvalidationListener([count](const Observable&) { count(); })));
            }
            return *counts_;
        }

        std::unique_ptr<Counts> counts_;
        std::weak_ptr<Collection> observed_;
        bool observing_ = false;
        util::ScopedSubscription subscription_;
    };

    template <typename T>
    using ListProperty = CollectionProperty<collections::ObservableList<T>>;
    template <typename T>
    using SetProperty = CollectionProperty<collections::ObservableSet<T>>;
    template <typename K, typename V>
    using MapProperty = CollectionProperty<collections::ObservableMap<K, V>>;
    /// Collection properties that only their owner can set. The content is shared all the same.
    template <typename T>
    using ReadOnlyListProperty = ReadOnlyProperty<std::shared_ptr<collections::ObservableList<T>>>;
    template <typename T>
    using ReadOnlySetProperty = ReadOnlyProperty<std::shared_ptr<collections::ObservableSet<T>>>;
    template <typename K, typename V>
    using ReadOnlyMapProperty = ReadOnlyProperty<std::shared_ptr<collections::ObservableMap<K, V>>>;
    template <typename Collection>
    class ReadOnlyCollectionWrapper : public CollectionProperty<Collection>
    {
    public:
        using CollectionProperty<Collection>::CollectionProperty;
        [[nodiscard]] ReadOnlyProperty<std::shared_ptr<Collection>>& getReadOnlyProperty() { return *this; }
        [[nodiscard]] const ReadOnlyProperty<std::shared_ptr<Collection>>& getReadOnlyProperty() const { return *this; }
    };
    template <typename T>
    using ReadOnlyListWrapper = ReadOnlyCollectionWrapper<collections::ObservableList<T>>;
    template <typename T>
    using ReadOnlySetWrapper = ReadOnlyCollectionWrapper<collections::ObservableSet<T>>;
    template <typename K, typename V>
    using ReadOnlyMapWrapper = ReadOnlyCollectionWrapper<collections::ObservableMap<K, V>>;
    template <typename T>
    using SimpleListProperty = ListProperty<T>;
    template <typename T>
    using SimpleSetProperty = SetProperty<T>;
    template <typename K, typename V>
    using SimpleMapProperty = MapProperty<K, V>;
}
