// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <span>
#include <stdexcept>
#include <vector>

namespace cnaui::collections
{
    template <typename T>
    class ObservableList;

    /// Names the types that describe changes of an ObservableList.
    template <typename T>
    struct ListChangeListener
    {
        /// A report of one or more consecutive changes, walked with next():
        /// `while (change.next()) { if (change.wasAdded()) ... }`.
        /// Indexes refer to the list as it is after the whole report, in ascending order.
        class Change
        {
        public:
            struct Part
            {
                int from = 0;
                int to = 0;
                std::vector<T> removed;
                std::vector<int> permutation; ///< new index of the element that was at from + i
                bool updated = false;
            };

            Change(const ObservableList<T>& list, std::span<const Part> parts) : list_(&list), parts_(parts) {}

            [[nodiscard]] const ObservableList<T>& getList() const { return *list_; }

            bool next()
            {
                if (index_ + 1 >= static_cast<int>(parts_.size()))
                    return false;
                ++index_;
                return true;
            }
            void reset() { index_ = -1; }

            [[nodiscard]] int getFrom() const { return part().from; }
            /// End of the changed range, exclusive; equal to getFrom() for a pure removal.
            [[nodiscard]] int getTo() const { return part().to; }
            [[nodiscard]] const std::vector<T>& getRemoved() const { return part().removed; }
            [[nodiscard]] int getRemovedSize() const { return static_cast<int>(part().removed.size()); }
            [[nodiscard]] bool wasPermutated() const { return !part().permutation.empty(); }
            [[nodiscard]] bool wasUpdated() const { return part().updated; }
            [[nodiscard]] bool wasAdded() const { return !wasPermutated() && !wasUpdated() && getFrom() < getTo(); }
            [[nodiscard]] bool wasRemoved() const { return !part().removed.empty(); }
            [[nodiscard]] bool wasReplaced() const { return wasAdded() && wasRemoved(); }
            [[nodiscard]] int getAddedSize() const { return wasAdded() ? getTo() - getFrom() : 0; }
            [[nodiscard]] std::vector<T> getAddedSubList() const;
            /// The new index of the element that was at @p index before a permutation.
            [[nodiscard]] int getPermutation(int index) const
            {
                if (!wasPermutated())
                    throw std::logic_error("Not a permutation change");
                return part().permutation.at(static_cast<std::size_t>(index - getFrom()));
            }

        private:
            [[nodiscard]] const Part& part() const
            {
                if (index_ < 0)
                    throw std::logic_error("Invalid Change state: next() must be called before inspecting the Change.");
                return parts_[static_cast<std::size_t>(index_)];
            }
            const ObservableList<T>* list_;
            std::span<const Part> parts_;
            int index_ = -1;
        };

        using Function = std::function<void(Change&)>;
    };
}
