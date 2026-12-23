// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/CellEditors.hpp"
#include "CNAUI/scene/control/ListView.hpp"

namespace cnaui::scene::control::cell
{
    /// A cell of a ListView with a check box. A callback gives the property for an item.
    template <typename T>
    class CheckBoxListCell : public detail::CheckBoxCellBase<ListCell<T>, T>
    {
        using Core = detail::CheckBoxCellBase<ListCell<T>, T>;

    public:

        [[nodiscard]] std::string_view getTypeSelector() const override { return "CheckBoxListCell"; }
        using ConverterPtr = typename Core::ConverterPtr;
        using SelectedStateCallback = util::Callback<const T&, detail::CellValue<bool>>;
        explicit CheckBoxListCell(SelectedStateCallback callback = nullptr, ConverterPtr converter = detail::defaultConverter<T>())
            : Core(std::move(converter)), selectedStateCallback_(this, "selectedStateCallback", std::move(callback), [this] { this->refresh(); })
        {
            this->getStyleClass().add("check-box-list-cell");
        }
        [[nodiscard]] static typename ListView<T>::CellFactory forListView(SelectedStateCallback callback = nullptr, ConverterPtr converter = detail::defaultConverter<T>())
        {
            return [callback, converter](ListView<T>&) { return std::make_shared<CheckBoxListCell<T>>(callback, converter); };
        }
        CNAUI_PROPERTY(SelectedStateCallback, SelectedStateCallback, selectedStateCallback)

    protected:
        [[nodiscard]] detail::CellValue<bool> state() override { return getSelectedStateCallback() ? getSelectedStateCallback()(this->getItem()) : detail::CellValue<bool>(); }

    private:
        css::OwnedProperty<SelectedStateCallback> selectedStateCallback_;
    };
}
