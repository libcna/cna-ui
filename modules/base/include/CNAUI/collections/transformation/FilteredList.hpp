// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/beans/property/ObjectProperty.hpp"
#include "CNAUI/collections/transformation/TransformationList.hpp"

namespace cnaui::collections::transformation
{
    /// The elements of a list that fulfil a predicate; without a predicate all of them.
    template <typename T>
    class FilteredList final : public TransformationList<T>
    {
    public:
        /// Copies share the function and compare equal.
        class Predicate
        {
        public:
            Predicate() = default;
            Predicate(std::nullptr_t) {} // NOLINT(google-explicit-constructor)
            template <typename F>
                requires(!std::is_same_v<std::remove_cvref_t<F>, Predicate> && std::is_invocable_r_v<bool, std::remove_cvref_t<F>&, const T&>)
            Predicate(F&& f) : test_(std::make_shared<std::function<bool(const T&)>>(std::forward<F>(f))) // NOLINT(google-explicit-constructor)
            {
            }
            [[nodiscard]] bool test(const T& item) const { return !test_ || (*test_)(item); }
            friend bool operator==(const Predicate&, const Predicate&) = default;

        private:
            std::shared_ptr<std::function<bool(const T&)>> test_;
        };

        explicit FilteredList(std::shared_ptr<ObservableList<T>> source, Predicate predicate = nullptr)
            : TransformationList<T>(std::move(source)), predicate_(this, "predicate", std::move(predicate))
        {
            this->refresh();
            changes_ = predicate_.subscribe([this] {
                (void)predicate_.get();
                this->replaceAll();
            });
        }
        [[nodiscard]] beans::property::Property<Predicate>& predicateProperty() { return predicate_; }
        [[nodiscard]] const Predicate& getPredicate() const { return predicate_.get(); }
        void setPredicate(Predicate predicate) { predicate_.set(std::move(predicate)); }

    protected:
        [[nodiscard]] std::vector<int> compute() const override
        {
            std::vector<int> result;
            const auto& source = *this->getSource();
            for (int i = 0; i < source.size(); ++i)
                if (predicate_.get().test(source.get(i)))
                    result.push_back(i);
            return result;
        }

    private:
        beans::property::Property<Predicate> predicate_;
        util::ScopedSubscription changes_;
    };
}
