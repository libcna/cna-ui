// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/Labeled.hpp"

namespace cnaui::scene::control
{
    /// A text that the user cannot change.
    class Label : public Labeled
    {
    public:
        explicit Label(const std::string& text = {}, NodePtr graphic = nullptr);
        /// The control that this label describes.
        CNAUI_PROPERTY(NodePtr, LabelFor, labelFor)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Label"; }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;

    private:
        css::OwnedProperty<NodePtr> labelFor_;
    };
}
