// SPDX-License-Identifier: MIT
#pragma once

#include <chrono>

#include "CNAUI/scene/control/Cell.hpp"

namespace cnaui::scene::control
{
    /// Shows a day in the calendar of a DatePicker. Disable it to make the day unavailable.
    class DateCell : public Cell<std::chrono::year_month_day>
    {
    public:
        DateCell() { getStyleClass().add("date-cell"); setAccessibleRole(AccessibleRole::TEXT); }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "DateCell"; }

    protected:
        void updateItem(const std::chrono::year_month_day& item, bool empty) override
        {
            Cell::updateItem(item, empty);
            setText(empty ? std::string() : std::to_string(static_cast<unsigned>(item.day())));
        }
    };
}
