// SPDX-License-Identifier: MIT
#pragma once

#include <string>

#include "CNAUI/scene/control/Control.hpp"
#include "CNAUI/scene/text/Font.hpp"

namespace cnaui::scene::control
{
    namespace skin
    {
        class LabeledSkin;
    }

    /// Place of the graphic relative to the text.
    enum class ContentDisplay { TOP, RIGHT, BOTTOM, LEFT, CENTER, GRAPHIC_ONLY, TEXT_ONLY };
    /// How text that is too wide is shortened.
    enum class OverrunStyle { CLIP, ELLIPSIS, WORD_ELLIPSIS, CENTER_ELLIPSIS, CENTER_WORD_ELLIPSIS, LEADING_ELLIPSIS, LEADING_WORD_ELLIPSIS };

    /// Base class of controls that show a text and a graphic.
    class Labeled : public Control
    {
    public:
        CNAUI_PROPERTY(std::string, Text, text)
        CNAUI_PROPERTY(NodePtr, Graphic, graphic)
        CNAUI_PROPERTY(text::Font, Font, font)
        CNAUI_PROPERTY(paint::Paint, TextFill, textFill)
        CNAUI_PROPERTY(geometry::Pos, Alignment, alignment)
        CNAUI_PROPERTY(text::TextAlignment, TextAlignment, textAlignment)
        CNAUI_PROPERTY(OverrunStyle, TextOverrun, textOverrun)
        CNAUI_PROPERTY(std::string, EllipsisString, ellipsisString)
        CNAUI_BOOL_PROPERTY(WrapText, wrapText)
        CNAUI_BOOL_PROPERTY(Underline, underline)
        CNAUI_PROPERTY(double, LineSpacing, lineSpacing)
        CNAUI_PROPERTY(ContentDisplay, ContentDisplay, contentDisplay)
        CNAUI_PROPERTY(double, GraphicTextGap, graphicTextGap)
        /// Around text and graphic, inside of the padding. Only style sheets set it, with -fx-label-padding.
        CNAUI_READ_ONLY_PROPERTY(geometry::Insets, LabelPadding, labelPadding)
        /// Whether an underscore marks the following character as the mnemonic of the control.
        CNAUI_BOOL_PROPERTY(MnemonicParsing, mnemonicParsing)
        /// Whether the text is shortened at the moment.
        CNAUI_READ_ONLY_BOOL_PROPERTY(TextTruncated, textTruncated)
        [[nodiscard]] std::optional<geometry::Orientation> getContentBias() const override { return isWrapText() ? std::optional(geometry::Orientation::HORIZONTAL) : std::nullopt; }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Labeled"; }
        /// With the text behind it: `Button[id=ok, styleClass=button primary]'OK'`
        [[nodiscard]] std::string toString() const override { return Node::toString() + "'" + getText() + "'"; }

        /// TEXT is the accessible text, else the text without the mark of a mnemonic; MNEMONIC is the marked character.
        [[nodiscard]] std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override;

    protected:
        explicit Labeled(const std::string& text = {}, NodePtr graphic = nullptr);

    private:
        friend class skin::LabeledSkin;
        class ReadOnlyFlag final : public css::OwnedProperty<bool>
        {
        public:
            using OwnedProperty::OwnedProperty;
            void store(bool value) { storeValue(value); }
        };
        css::OwnedProperty<std::string> text_;
        css::OwnedProperty<NodePtr> graphic_;
        css::StyleableProperty<text::Font> font_;
        css::StyleableProperty<paint::Paint> textFill_;
        css::StyleableProperty<geometry::Pos> alignment_;
        css::StyleableProperty<text::TextAlignment> textAlignment_;
        css::StyleableProperty<OverrunStyle> textOverrun_;
        css::StyleableProperty<std::string> ellipsisString_;
        css::StyleableProperty<bool> wrapText_, underline_;
        css::StyleableProperty<double> lineSpacing_;
        css::StyleableProperty<ContentDisplay> contentDisplay_;
        css::StyleableProperty<double> graphicTextGap_;
        css::StyleableProperty<geometry::Insets> labelPadding_;
        css::OwnedProperty<bool> mnemonicParsing_;
        ReadOnlyFlag textTruncated_;
    };
}
