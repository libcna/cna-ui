// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/collections/ObservableList.hpp"
#include "CNAUI/scene/control/SelectionMode.hpp"
#include "CNAUI/scene/control/SelectionModel.hpp"

namespace cnaui::scene::control
{
    /// A selection of any number of items. getSelectedIndex() is the one selected last.
    template <typename T>
    class MultipleSelectionModel : public SelectionModel<T>
    {
    public:
        MultipleSelectionModel() : selectionMode_(this, "selectionMode", SelectionMode::SINGLE, [this] { selectionModeChanged(); }) {}
        CNAUI_PROPERTY(SelectionMode, SelectionMode, selectionMode)
        /// In ascending order.
        [[nodiscard]] virtual const collections::ObservableList<int>& getSelectedIndices() const = 0;
        [[nodiscard]] virtual collections::ObservableList<int>& getSelectedIndices() = 0;
        [[nodiscard]] virtual const collections::ObservableList<T>& getSelectedItems() const = 0;
        [[nodiscard]] virtual collections::ObservableList<T>& getSelectedItems() = 0;
        /// Selects these indices in addition to the present ones.
        virtual void selectIndices(const std::vector<int>& indices) = 0;
        template <typename... Indices>
            requires(sizeof...(Indices) > 0 && (std::is_same_v<Indices, int> && ...))
        void selectIndices(int index, Indices... indices)
        {
            selectIndices(std::vector<int>{index, indices...});
        }
        /// From start to before end, or from start down to after end.
        virtual void selectRange(int start, int end)
        {
            std::vector<int> indices;
            for (int i = start; i != end; i += start < end ? 1 : -1)
                indices.push_back(i);
            selectIndices(indices);
        }
        virtual void selectAll() = 0;

    protected:
        virtual void selectionModeChanged() {}

    private:
        css::OwnedProperty<SelectionMode> selectionMode_;
    };
}
