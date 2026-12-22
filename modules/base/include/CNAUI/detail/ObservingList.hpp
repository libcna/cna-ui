// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <memory>
#include <vector>

#include "CNAUI/collections/ObservableList.hpp"

namespace cnaui::detail
{
    /// A list that also reports when something inside of an element changes.
    template <typename T>
    class ObservingList final : public collections::ObservableList<T>
    {
    public:
        /// What to observe of an element. The observables must live as long as the element is in the list.
        using Extractor = std::function<std::vector<beans::Observable*>(const T&)>;
        ObservingList(Extractor extractor, std::vector<T> items) : extractor_(std::move(extractor))
        {
            if (!items.empty())
                this->setAll(std::move(items));
        }

    protected:
        void onChanged(typename collections::ObservableList<T>::Change& change) override
        {
            while (change.next())
            {
                if (change.wasUpdated())
                    continue;
                const auto from = watches_.begin() + change.getFrom();
                if (change.wasPermutated())
                {
                    std::vector<std::shared_ptr<Watch>> old(from, watches_.begin() + change.getTo());
                    for (int i = change.getFrom(); i < change.getTo(); ++i)
                        watches_[static_cast<std::size_t>(change.getPermutation(i))] = std::move(old[static_cast<std::size_t>(i - change.getFrom())]);
                    continue;
                }
                watches_.erase(from, from + change.getRemovedSize());
                std::vector<std::shared_ptr<Watch>> added;
                for (int i = change.getFrom(); i < change.getTo(); ++i)
                    added.push_back(watch(this->get(i)));
                watches_.insert(watches_.begin() + change.getFrom(), added.begin(), added.end());
            }
        }

    private:
        using Watch = std::vector<util::ScopedSubscription>;
        [[nodiscard]] std::shared_ptr<Watch> watch(const T& item)
        {
            auto result = std::make_shared<Watch>();
            for (auto* observable : extractor_(item))
                if (observable != nullptr)
                    result->emplace_back(observable->subscribe([this, raw = result.get()] {
                        const auto at = std::ranges::find(watches_, raw, &std::shared_ptr<Watch>::get);
                        if (at != watches_.end())
                            this->fireUpdated(static_cast<int>(at - watches_.begin()));
                    }));
            return result;
        }
        Extractor extractor_;
        std::vector<std::shared_ptr<Watch>> watches_; ///< for every element
    };
}
