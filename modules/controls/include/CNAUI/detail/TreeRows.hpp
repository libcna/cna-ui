// SPDX-License-Identifier: MIT
#pragma once

#include <unordered_map>

#include "CNAUI/detail/ListModels.hpp"
#include "CNAUI/scene/control/TreeItem.hpp"

namespace cnaui::detail
{
    /// Expands what stands above an item, so that it has a row, if it belongs to the tree of @p root at all.
    template <typename Ptr>
    void revealTreeItem(const Ptr& item, const Ptr& root)
    {
        if (!item || !root)
            return;
        std::vector<Ptr> above;
        for (auto parent = item->getParent(); parent; parent = parent->getParent())
            above.push_back(parent);
        if (item != root && (above.empty() || above.back() != root))
            return; // a stranger
        for (auto it = above.rbegin(); it != above.rend(); ++it)
            if (!(*it)->isExpanded())
                (*it)->setExpanded(true);
    }

    /// The visible items of a tree as a list of rows.
    template <typename T>
    class TreeRows
    {
    public:
        using Item = scene::control::TreeItem<T>;
        using Ptr = std::shared_ptr<Item>;
        [[nodiscard]] int size() const { return static_cast<int>(rows_.size()); }
        [[nodiscard]] Ptr get(int row) const { return row >= 0 && row < size() ? rows_[static_cast<std::size_t>(row)].item : nullptr; }
        [[nodiscard]] int level(int row) const { return row >= 0 && row < size() ? rows_[static_cast<std::size_t>(row)].level : 0; }
        [[nodiscard]] int indexOf(const Item* item) const
        {
            const auto it = index_.find(item);
            return it == index_.end() ? -1 : it->second;
        }
        /// Reads the tree again and tells where the old rows have gone.
        IndexShift update(const Ptr& root, bool showRoot)
        {
            const auto old = std::move(rows_);
            rows_.clear();
            index_.clear();
            if (root)
            {
                if (showRoot)
                    add(root, 0);
                else
                    for (const auto& child : std::vector<Ptr>(root->getChildren().asVector()))
                        add(child, 1);
            }
            std::vector<int> now, places;
            int before = 0; // after the last old row that is still there
            for (const auto& row : old)
            {
                const int at = indexOf(row.item.get());
                now.push_back(at);
                int place = before;
                if (at < 0)
                {
                    // A row under a collapsed item is taken over by that item; a row that was removed by itself, by
                    // the row before; one that left with its parent, by the row that takes the place of the branch, and
                    // by nobody if none does, as in JavaFX 21 (tools/javafx-probes/TreeRemoveLab, SelectionLab3).
                    if (row.item->getParent())
                        place = before < size() ? before + 1 : -1;
                    for (auto above = row.item->getParent(); above; above = above->getParent())
                        if (const int found = indexOf(above.get()); found >= 0)
                        {
                            place = found + 1;
                            break;
                        }
                }
                places.push_back(at >= 0 ? at : place);
                if (at >= 0)
                    before = at + 1;
            }
            return IndexShift::ofRows(std::move(now), std::move(places));
        }

    private:
        struct Row
        {
            Ptr item;
            int level;
        };
        void add(const Ptr& item, int level)
        {
            if (!item)
                return;
            index_[item.get()] = size();
            rows_.push_back({item, level});
            if (item->isExpanded() && !item->isLeaf())
                for (const auto& child : std::vector<Ptr>(item->getChildren().asVector()))
                    add(child, level + 1);
        }
        std::vector<Row> rows_;
        std::unordered_map<const Item*, int> index_;
    };
}
