// SPDX-License-Identifier: MIT
// Selection and focus over a list of rows, shared by the controls with cells.
#pragma once

#include <functional>
#include <optional>

#include "CNAUI/scene/control/FocusModel.hpp"
#include "CNAUI/scene/control/MultipleSelectionModel.hpp"

namespace cnaui::detail
{
    /// The preferred width of a list, tree or table: its preferred height of 400 times the golden ratio, as
    /// measured in JavaFX.
    inline constexpr double LIST_WIDTH = 400 * 0.618033987;

    /// Where the indexes of a list have gone in a change.
    class IndexShift
    {
    public:
        template <typename Change>
        static IndexShift of(Change& change, int oldSize)
        {
            IndexShift result;
            while (change.next())
            {
                if (change.wasUpdated())
                    continue;
                Part part{change.getFrom(), change.getTo(), change.getRemovedSize(), {}};
                if (change.wasPermutated())
                {
                    for (int i = part.from; i < part.to; ++i)
                        part.moved.push_back(change.getPermutation(i));
                    part.removed = part.to - part.from;
                }
                else if (part.removed == oldSize && oldSize > 1)
                    result.everything_ = true;
                result.parts_.push_back(std::move(part));
            }
            change.reset();
            return result;
        }
        /// For lists that are not an ObservableList: the new index of every old one (or -1), and for
        /// those that are gone the index after the item that takes the selection over.
        static IndexShift ofRows(std::vector<int> now, std::vector<int> places)
        {
            IndexShift result;
            result.now_ = std::move(now);
            result.places_ = std::move(places);
            return result;
        }
        /// All items were replaced by others.
        [[nodiscard]] bool everything() const { return everything_; }
        /// The new index, or nothing if the item was removed. An item that was replaced by another one keeps its place.
        [[nodiscard]] std::optional<int> operator()(int index) const
        {
            if (!now_.empty())
                return index >= 0 && index < static_cast<int>(now_.size()) && now_[static_cast<std::size_t>(index)] >= 0 ? std::optional(now_[static_cast<std::size_t>(index)]) : std::nullopt;
            return go(index) ? std::optional(index) : std::nullopt;
        }
        /// Whether another item has taken the place of this one.
        [[nodiscard]] bool replaced(int index) const
        {
            bool other = false;
            (void)go(index, &other);
            return other;
        }
        /// Where a removed item would be now.
        [[nodiscard]] int place(int index) const
        {
            if (!places_.empty())
                return index >= 0 && index < static_cast<int>(places_.size()) ? places_[static_cast<std::size_t>(index)] : 0;
            (void)go(index);
            return index;
        }

    private:
        struct Part
        {
            int from, to, removed;
            std::vector<int> moved;
        };
        bool go(int& index, bool* replaced = nullptr) const
        {
            bool alive = true;
            for (const Part& p : parts_)
            {
                if (index < p.from)
                    break;
                const int added = p.to - p.from;
                if (index >= p.from + p.removed)
                    index += added - p.removed;
                else if (!p.moved.empty())
                    index = p.moved[static_cast<std::size_t>(index - p.from)];
                else if (added != p.removed)
                {
                    index = p.from;
                    alive = false;
                }
                else if (replaced != nullptr)
                    *replaced = true;
                if (!alive)
                    break;
            }
            return alive;
        }
        std::vector<Part> parts_;
        std::vector<int> now_, places_;
        bool everything_ = false;
    };

    /// The usual implementation of a multiple selection. The owner reports changes of its items.
    template <typename T>
    class RowSelectionModel : public scene::control::MultipleSelectionModel<T>
    {
        using Base = scene::control::MultipleSelectionModel<T>;
        using Mode = scene::control::SelectionMode;

    public:
        using Base::select;
        using Base::selectIndices;
        [[nodiscard]] const collections::ObservableList<int>& getSelectedIndices() const override { return indices_; }
        [[nodiscard]] collections::ObservableList<int>& getSelectedIndices() override { return indices_; }
        [[nodiscard]] const collections::ObservableList<T>& getSelectedItems() const override { return items_; }
        [[nodiscard]] collections::ObservableList<T>& getSelectedItems() override { return items_; }

        void clearAndSelect(int index) override
        {
            if (index < 0 || index >= getItemCount())
                return clearSelection();
            store({index}, index);
            focus(index);
        }
        void select(int index) override
        {
            if (index == -1)
                return clearSelection();
            if (index < 0 || index >= getItemCount())
                return;
            if (this->getSelectionMode() == Mode::SINGLE)
                store({index}, index);
            else
                store(with({index}), index);
            focus(index);
        }
        void selectItem(const T& item) override
        {
            for (int i = 0; i < getItemCount(); ++i)
                if (valuesEqual(getModelItem(i), item))
                    return isSelected(i) ? void() : select(i); // an item that is selected already stays as it is, as in JavaFX
            this->setSelection(-1, item);
        }
        void selectIndices(const std::vector<int>& indices) override
        {
            std::vector<int> valid;
            for (const int index : indices)
                if (index >= 0 && index < getItemCount())
                    valid.push_back(index);
            if (valid.empty())
                return;
            if (this->getSelectionMode() == Mode::SINGLE)
                return select(valid.back());
            store(with(valid), valid.back());
            focus(valid.back());
        }
        void selectAll() override
        {
            const int count = getItemCount();
            if (this->getSelectionMode() == Mode::SINGLE || count == 0)
                return;
            std::vector<int> all(static_cast<std::size_t>(count));
            for (int i = 0; i < count; ++i)
                all[static_cast<std::size_t>(i)] = i;
            const int focused = getFocusedIndex();
            store(std::move(all), focused >= 0 && focused < count ? focused : count - 1);
            if (focused < 0)
                focus(count - 1);
        }
        void clearSelection(int index) override
        {
            if (!isSelected(index))
                return;
            auto rest = indices_.asVector();
            std::erase(rest, index);
            const bool none = rest.empty();
            store(std::move(rest), none ? -1 : this->getSelectedIndex());
            if (none)
                focus(-1); // as in JavaFX: with the last selected row the focus goes
        }
        void clearSelection() override
        {
            const bool any = !indices_.isEmpty() || this->getSelectedIndex() != -1;
            store({}, -1);
            if (any)
                focus(-1);
        }
        [[nodiscard]] bool isSelected(int index) const override { return std::ranges::binary_search(indices_.asVector(), index); }
        [[nodiscard]] bool isEmpty() const override { return indices_.isEmpty(); }
        void selectPrevious() override { step(getFocusedIndex() < 0 ? getItemCount() - 1 : getFocusedIndex() - 1); }
        void selectNext() override { step(getFocusedIndex() + 1); }
        void selectFirst() override { step(0); }
        void selectLast() override { step(getItemCount() - 1); }

        /// Moves the selection along with its items. When all selected items are gone, the one
        /// before them is selected.
        void itemsChanged(const IndexShift& shift)
        {
            if (indices_.isEmpty())
            {
                if (this->getSelectedIndex() == -1 && !valuesEqual(this->getSelectedItem(), T())) // an item from outside may have come
                    for (int i = 0; i < getItemCount(); ++i)
                        if (valuesEqual(getModelItem(i), this->getSelectedItem()))
                            return select(i);
                return;
            }
            if (shift.everything() || getItemCount() == 0)
                return followsItems() ? selectAgain(this->getSelectedItem()) : store({}, -1); // the focus is the focus model's affair here
            std::vector<int> kept;
            bool replaced = false;
            for (const int index : indices_)
                if (followsItems() && shift.replaced(index))
                    replaced = true;
                else if (const auto now = shift(index))
                    kept.push_back(*now);
            if (kept.empty() && replaced)
                return selectAgain(this->getSelectedItem());
            if (kept.empty())
            {
                const int place = shift.place(indices_.getFirst());
                if (place < 0) // nothing takes the selection over
                    return store({}, -1);
                return clearAndSelect(std::clamp(place - 1, 0, getItemCount() - 1));
            }
            std::ranges::sort(kept);
            const auto lead = shift(this->getSelectedIndex());
            store(kept, lead && std::ranges::find(kept, *lead) != kept.end() ? *lead : kept.back());
        }

    protected:
        [[nodiscard]] virtual int getItemCount() const = 0;
        [[nodiscard]] virtual T getModelItem(int index) const = 0;
        [[nodiscard]] virtual int getFocusedIndex() const = 0;
        virtual void focus(int index) = 0;
        /// Whether a selected row whose item was replaced by another one is not selected any more. A table
        /// follows its items in this way; a list keeps the place. Both as observed in JavaFX.
        [[nodiscard]] virtual bool followsItems() const { return false; }
        void selectionModeChanged() override
        {
            if (this->getSelectionMode() == Mode::SINGLE && indices_.size() > 1)
                store({this->getSelectedIndex()}, this->getSelectedIndex());
        }

        /// Makes this the selection; @p lead is the one selected last.
        void store(std::vector<int> indices, int lead)
        {
            std::vector<T> items;
            for (const int index : indices)
                items.push_back(getModelItem(index));
            const T item = lead >= 0 ? getModelItem(lead) : T();
            // The lists report what leaves and what comes, not a new list each time: a listener that looks at
            // getAddedSubList() and getRemoved() sees the rows that changed. Rows that stay are not touched.
            const auto old = indices_.asVector();
            if (indices != old)
            {
                for (std::size_t i = old.size(); i-- > 0;) // from the end, so that the places before stay
                    if (!std::ranges::binary_search(indices, old[i]))
                    {
                        std::size_t first = i;
                        while (first > 0 && !std::ranges::binary_search(indices, old[first - 1]))
                            --first;
                        items_.remove(static_cast<int>(first), static_cast<int>(i + 1));
                        indices_.remove(static_cast<int>(first), static_cast<int>(i + 1));
                        i = first;
                    }
                for (std::size_t i = 0; i < indices.size(); ++i)
                    if (!std::ranges::binary_search(old, indices[i]))
                    {
                        std::size_t last = i + 1;
                        while (last < indices.size() && !std::ranges::binary_search(old, indices[last]))
                            ++last;
                        items_.addAll(static_cast<int>(i), std::vector<T>(items.begin() + static_cast<std::ptrdiff_t>(i), items.begin() + static_cast<std::ptrdiff_t>(last)));
                        indices_.addAll(static_cast<int>(i), std::vector<int>(indices.begin() + static_cast<std::ptrdiff_t>(i), indices.begin() + static_cast<std::ptrdiff_t>(last)));
                        i = last - 1;
                    }
            }
            // The same rows with other items in them, after a change of the items.
            for (std::size_t i = 0; i < items.size() && i < static_cast<std::size_t>(items_.size()); ++i)
                if (!valuesEqual(items_.get(static_cast<int>(i)), items[i]))
                    items_.set(static_cast<int>(i), items[i]);
            this->setSelection(lead, item);
        }

    private:
        /// Selects the row that has this item now, or nothing.
        void selectAgain(const T& item)
        {
            const T wanted = item; // the selection is about to change
            for (int i = 0; i < getItemCount(); ++i)
                if (valuesEqual(getModelItem(i), wanted))
                    return clearAndSelect(i);
            store({}, -1);
        }
        void step(int index)
        {
            if (index < 0 || index >= getItemCount())
                return;
            if (this->getSelectionMode() == Mode::SINGLE)
                clearAndSelect(index);
            else
                select(index);
        }
        [[nodiscard]] std::vector<int> with(const std::vector<int>& more) const
        {
            auto all = indices_.asVector();
            all.insert(all.end(), more.begin(), more.end());
            std::ranges::sort(all);
            const auto rest = std::ranges::unique(all);
            all.erase(rest.begin(), rest.end());
            return all;
        }
        collections::ObservableList<int> indices_;
        collections::ObservableList<T> items_;
    };

    /// Focus that moves along with its item.
    template <typename T>
    class RowFocusModel : public scene::control::FocusModel<T>
    {
    public:
        void itemsChanged(const IndexShift& shift)
        {
            const int count = this->getItemCount(), old = this->getFocusedIndex();
            if (count == 0)
                return this->focus(-1);
            if (old < 0 || shift.everything())
                return this->focus(0);
            const auto now = shift(old);
            this->focus(now ? *now : std::clamp(shift.place(old) - 1, 0, count - 1));
        }
    };
}
