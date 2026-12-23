// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/ColorPicker.hpp"
#include "CNAUI/scene/control/TextField.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a ColorPicker. Derive from it to change the layout or to add nodes.
    class ColorPickerSkin : public cnaui::detail::PublicSkin<ColorPicker>
    {
    public:
        explicit ColorPickerSkin(ColorPicker& control);
        /// What the popup shows.
        [[nodiscard]] std::shared_ptr<layout::Region> getPopupContent() const;
        /// What the control shows while it is not editable.
        [[nodiscard]] NodePtr getDisplayNode() const;
        /// The editor of an editable control, else nothing.
        [[nodiscard]] std::shared_ptr<TextField> getEditor() const;
        void show() { getSkinnable().show(); }
        void hide() { getSkinnable().hide(); }
    };
}
