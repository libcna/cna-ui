// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/DatePicker.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a DatePicker. Derive from it to change the layout or to add nodes.
    class DatePickerSkin : public cnaui::detail::PublicSkin<DatePicker>
    {
    public:
        explicit DatePickerSkin(DatePicker& control);
    };
}
