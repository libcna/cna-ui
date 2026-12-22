// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <stdexcept>

#include "CNAUI/collections/ObservableList.hpp"

namespace cnaui::collections::transformation
{
    /// A read-only list whose content is computed from another list and follows its changes.
    /// Changing it directly throws std::logic_error.
    template <typename T>
    class TransformationList : public ObservableList<T>
    {
    public:
        [[nodiscard]] const std::shared_ptr<ObservableList<T>>& getSource() const { return source_; }
        /// Index in the source of the element at @p index here.
        [[nodiscard]] int getSourceIndex(int index) const { return origin_.at(static_cast<std::size_t>(index)); }
        /// Index here of the source's element at @p index, or a negative number.
        [[nodiscard]] int getViewIndex(int index) const
        {
            const auto found = std::ranges::find(origin_, index);
            return found == origin_.end() ? -1 : static_cast<int>(found - origin_.begin());
        }

        /// Index in @p list, which is the source or the source of a source, of the element at @p index here.
        [[nodiscard]] int getSourceIndexFor(const ObservableList<T>& list, int index) const
        {
            const int above = getSourceIndex(index);
            if (source_.get() == &list)
                return above;
            const auto* next = dynamic_cast<const TransformationList*>(source_.get());
            if (!next)
                throw std::invalid_argument("TransformationList::getSourceIndexFor: the list is not a source");
            return next->getSourceIndexFor(list, above);
        }
        [[nodiscard]] bool isInTransformationChain(const ObservableList<T>& list) const
        {
            const auto* next = dynamic_cast<const TransformationList*>(source_.get());
            return source_.get() == &list || (next && next->isInTransformationChain(list));
        }

    protected:
        explicit TransformationList(std::shared_ptr<ObservableList<T>> source) : source_(std::move(source))
        {
            if (!source_)
                throw std::invalid_argument("TransformationList: no source");
            sourceSize_ = source_->size();
            subscription_ = source_->addListener([this](typename ObservableList<T>::Change& change) {
                std::vector<int> updated, moved; // moved[old index] = new index, for a source that was only reordered
                int parts = 0;
                bool whole = false;
                while (change.next())
                {
                    ++parts;
                    if (change.wasUpdated())
                        for (int i = change.getFrom(); i < change.getTo(); ++i)
                            updated.push_back(i);
                    else if (change.wasPermutated())
                    {
                        moved.resize(static_cast<std::size_t>(source_->size()));
                        for (int i = 0; i < source_->size(); ++i)
                            moved[static_cast<std::size_t>(i)] = i >= change.getFrom() && i < change.getTo() ? change.getPermutation(i) : i;
                    }
                    else
                        whole = change.getFrom() == 0 && sourceSize_ > 0 && change.getRemovedSize() == sourceSize_;
                }
                sourceSize_ = source_->size();
                // As JavaFX reports it: a source in another order is another order here, and a source whose content
                // was replaced altogether is a replacement of everything here.
                if (parts == 1 && !moved.empty())
                    follow(moved);
                else if (parts == 1 && whole)
                    replaceAll();
                else
                    refresh();
                for (const int index : updated)
                    if (const int view = getViewIndex(index); view >= 0)
                        this->fireUpdated(view);
            });
        }
        /// The indexes of the source's elements that belong here, in the order they have here.
        [[nodiscard]] virtual std::vector<int> compute() const = 0;
        /// Computes the content again and reports the differences.
        void refresh()
        {
            auto next = compute();
            std::vector<T> items;
            items.reserve(next.size());
            for (const int index : next)
                items.push_back(source_->get(index));
            origin_ = std::move(next);
            const auto& old = this->asVector();
            std::size_t head = 0, tail = 0;
            while (head < old.size() && head < items.size() && detail::valuesEqual(old[head], items[head]))
                ++head;
            while (tail < old.size() - head && tail < items.size() - head && detail::valuesEqual(old[old.size() - 1 - tail], items[items.size() - 1 - tail]))
                ++tail;
            if (head + tail == old.size() && old.size() == items.size())
                return;
            const std::vector<T> middle(items.begin() + static_cast<std::ptrdiff_t>(head), items.end() - static_cast<std::ptrdiff_t>(tail));
            const int from = static_cast<int>(head), to = static_cast<int>(old.size() - tail);
            writable_ = true;
            try
            {
                this->replaceRange(from, to, middle);
            }
            catch (...)
            {
                writable_ = false;
                throw;
            }
            writable_ = false;
        }
        /// Computes the content again and reports that everything was replaced, as JavaFX does for a new predicate.
        void replaceAll()
        {
            auto next = compute();
            std::vector<T> items;
            items.reserve(next.size());
            for (const int index : next)
                items.push_back(source_->get(index));
            origin_ = std::move(next);
            if (items.empty() && this->isEmpty())
                return;
            writable_ = true;
            try
            {
                this->replaceRange(0, this->size(), std::move(items));
            }
            catch (...)
            {
                writable_ = false;
                throw;
            }
            writable_ = false;
        }
        /// For a source whose elements have new places, @p moved[old] = new: the elements here stay the same, so this
        /// is a permutation, or nothing if their order here did not change.
        void follow(const std::vector<int>& moved)
        {
            auto next = compute();
            if (next.size() != origin_.size())
                return refresh();
            std::vector<int> place(moved.size(), -1), order; // place[new source index] = old index here
            for (std::size_t i = 0; i < origin_.size(); ++i)
                if (origin_[i] >= 0 && origin_[i] < static_cast<int>(moved.size()))
                    place[static_cast<std::size_t>(moved[static_cast<std::size_t>(origin_[i])])] = static_cast<int>(i);
            for (const int index : next)
                order.push_back(index >= 0 && index < static_cast<int>(place.size()) ? place[static_cast<std::size_t>(index)] : -1);
            if (std::ranges::find(order, -1) != order.end())
                return refresh();
            origin_ = std::move(next);
            if (std::ranges::is_sorted(order))
                return;
            writable_ = true;
            try
            {
                this->permute(order);
            }
            catch (...)
            {
                writable_ = false;
                throw;
            }
            writable_ = false;
        }
        /// Like refresh(), but reports a permutation, for the case that only the order has changed.
        void reorder()
        {
            auto next = compute();
            if (next.size() != origin_.size())
                return refresh();
            std::vector<int> place(static_cast<std::size_t>(source_->size()), -1), order;
            for (std::size_t i = 0; i < origin_.size(); ++i)
                place[static_cast<std::size_t>(origin_[i])] = static_cast<int>(i);
            for (const int index : next)
                order.push_back(place[static_cast<std::size_t>(index)]);
            if (std::ranges::is_sorted(order))
                return;
            if (std::ranges::find(order, -1) != order.end())
                return refresh();
            origin_ = std::move(next);
            writable_ = true;
            try
            {
                this->permute(order);
            }
            catch (...)
            {
                writable_ = false;
                throw;
            }
            writable_ = false;
        }
        void onProposedChange(const std::vector<T>&, int, int) override
        {
            if (!writable_)
                throw std::logic_error("This list follows another one and cannot be changed itself.");
        }
        void onProposedPermutation() override { onProposedChange({}, 0, 0); }
        void onChanged(typename ObservableList<T>::Change&) override { writable_ = false; }

    private:
        std::shared_ptr<ObservableList<T>> source_;
        std::vector<int> origin_;
        int sourceSize_ = 0;
        bool writable_ = false;
        util::ScopedSubscription subscription_;
    };
}
