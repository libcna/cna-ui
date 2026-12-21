// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/beans/property/ObjectProperty.hpp"
#include "CNAUI/collections/transformation/TransformationList.hpp"
#include "CNAUI/util/Comparator.hpp"

namespace cnaui::collections::transformation
{
    /// The elements of a list in the order of a comparator; without one in the order of the source.
    template <typename T>
    class SortedList final : public TransformationList<T>
    {
    public:
        explicit SortedList(std::shared_ptr<ObservableList<T>> source, util::Comparator<T> comparator = nullptr)
            : TransformationList<T>(std::move(source)), comparator_(this, "comparator", std::move(comparator))
        {
            this->refresh();
            changes_ = comparator_.subscribe([this] {
                (void)comparator_.get();
                this->reorder();
            });
        }
        [[nodiscard]] beans::property::Property<util::Comparator<T>>& comparatorProperty() { return comparator_; }
        [[nodiscard]] const util::Comparator<T>& getComparator() const { return comparator_.get(); }
        void setComparator(util::Comparator<T> comparator) { comparator_.set(std::move(comparator)); }

    protected:
        [[nodiscard]] std::vector<int> compute() const override
        {
            const auto& source = *this->getSource();
            std::vector<int> result(static_cast<std::size_t>(source.size()));
            std::iota(result.begin(), result.end(), 0);
            if (const auto& comparator = comparator_.get())
                std::ranges::stable_sort(result, [&](int a, int b) { return comparator.compare(source.get(a), source.get(b)) < 0; });
            return result;
        }

    private:
        beans::property::Property<util::Comparator<T>> comparator_;
        util::ScopedSubscription changes_;
    };
}
