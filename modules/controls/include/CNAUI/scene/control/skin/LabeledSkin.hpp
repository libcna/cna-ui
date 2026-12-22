// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/input/Mnemonic.hpp"
#include "CNAUI/scene/shape/Line.hpp"
#include "CNAUI/scene/control/Labeled.hpp"
#include "CNAUI/scene/control/Skin.hpp"
#include "CNAUI/scene/text/Text.hpp"

namespace cnaui::scene::control::skin
{
    /// Shows the text and the graphic of a Labeled. Base class of the skins of labels and buttons.
    class LabeledSkin : public SkinBase<Labeled>
    {
    public:
        explicit LabeledSkin(Labeled& control);
        void dispose() override;
        [[nodiscard]] double computeMinWidth(double height, double top, double right, double bottom, double left) const override;
        [[nodiscard]] double computeMinHeight(double width, double top, double right, double bottom, double left) const override;
        [[nodiscard]] double computePrefWidth(double height, double top, double right, double bottom, double left) const override;
        [[nodiscard]] double computePrefHeight(double width, double top, double right, double bottom, double left) const override;
        [[nodiscard]] double computeMaxWidth(double height, double top, double right, double bottom, double left) const override;
        [[nodiscard]] double computeMaxHeight(double width, double top, double right, double bottom, double left) const override;
        [[nodiscard]] double computeBaselineOffset(double top, double right, double bottom, double left) const override;
        void layoutChildren(double x, double y, double w, double h) override { layoutLabelInArea(x, y, w, h); }

    protected:
        /// Lays out text and graphic. Skins with more parts call it with the rest of the area.
        void layoutLabelInArea(double x, double y, double w, double h);
        /// The part of the text that is shown, without mnemonic markers.
        [[nodiscard]] std::string displayedText() const;
        /// Called when text or graphic changed; replaces the children.
        virtual void updateChildren();
        /// Nodes of a subclass that stay in front of the label.
        std::vector<NodePtr> extraChildren_;

    private:
        [[nodiscard]] NodePtr shownGraphic() const;
        [[nodiscard]] bool isHorizontal() const;
        [[nodiscard]] detail::TextLayout::Options textOptions(double width) const;
        /// Tells the scene which keys activate the control.
        void updateMnemonic();
        std::shared_ptr<text::Text> text_;
        std::shared_ptr<shape::Line> underline_; ///< below the mnemonic
        std::shared_ptr<input::Mnemonic> mnemonic_;
        Scene* mnemonicScene_ = nullptr;
        NodePtr graphic_;
    };
}
