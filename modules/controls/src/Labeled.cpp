// SPDX-License-Identifier: MIT
#include "CNAUI/scene/control/Labeled.hpp"

#include <algorithm>
#include <cmath>

#include "CNAUI/detail/MnemonicText.hpp"
#include "CNAUI/detail/AccessibleValues.hpp"
#include "CNAUI/detail/text/Unicode.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/control/skin/LabeledSkin.hpp"
#include "CNAUI/scene/control/skin/LabelSkin.hpp"

namespace cnaui::css
{
    CNAUI_STYLE_ENUM(scene::control::ContentDisplay, {"top", E::TOP}, {"right", E::RIGHT}, {"bottom", E::BOTTOM}, {"left", E::LEFT}, {"center", E::CENTER}, {"graphic-only", E::GRAPHIC_ONLY},
                     {"text-only", E::TEXT_ONLY})
    CNAUI_STYLE_ENUM(scene::control::OverrunStyle, {"clip", E::CLIP}, {"ellipsis", E::ELLIPSIS}, {"word-ellipsis", E::WORD_ELLIPSIS}, {"center-ellipsis", E::CENTER_ELLIPSIS},
                     {"center-word-ellipsis", E::CENTER_WORD_ELLIPSIS}, {"leading-ellipsis", E::LEADING_ELLIPSIS}, {"leading-word-ellipsis", E::LEADING_WORD_ELLIPSIS})
}

namespace cnaui::scene::control
{
    using detail::TextLayout;
    using geometry::HPos;
    using geometry::Pos;
    using geometry::VPos;

    Labeled::Labeled(const std::string& text, NodePtr graphic)
        : text_(this, "text", text, [this] { requestLayout(); }), graphic_(this, "graphic", std::move(graphic), [this] { requestLayout(); }),
          font_(this, this, "font", "-fx-font", text::Font(), css::StyleableProperty<text::Font>::Reader(css::readFont), [this] { requestLayout(); }),
          textFill_(this, this, "textFill", "-fx-text-fill", paint::Color::BLACK), alignment_(this, this, "alignment", "-fx-alignment", Pos::CENTER_LEFT, [this] { requestLayout(); }),
          textAlignment_(this, this, "textAlignment", "-fx-text-alignment", text::TextAlignment::LEFT, [this] { requestLayout(); }),
          textOverrun_(this, this, "textOverrun", "-fx-text-overrun", OverrunStyle::ELLIPSIS, [this] { requestLayout(); }),
          ellipsisString_(this, this, "ellipsisString", "-fx-ellipsis-string", "...", [this] { requestLayout(); }), wrapText_(this, this, "wrapText", "-fx-wrap-text", false, [this] { requestLayout(); }),
          underline_(this, this, "underline", "-fx-underline", false), lineSpacing_(this, this, "lineSpacing", "-fx-line-spacing", 0.0, [this] { requestLayout(); }),
          contentDisplay_(this, this, "contentDisplay", "-fx-content-display", ContentDisplay::LEFT, [this] { requestLayout(); }),
          graphicTextGap_(this, this, "graphicTextGap", "-fx-graphic-text-gap", 4.0, [this] { requestLayout(); }),
          labelPadding_(this, this, "labelPadding", "-fx-label-padding", geometry::Insets(), [this] { requestLayout(); }), mnemonicParsing_(this, "mnemonicParsing", false, [this] { requestLayout(); }),
          textTruncated_(this, "textTruncated", false)
    {
    }

    // ---- Label --------------------------------------------------------------------------------

    Label::Label(const std::string& text, NodePtr graphic) : Labeled(text, std::move(graphic)), labelFor_(this, "labelFor", nullptr)
    {
        getStyleClass().add("label");
        setAccessibleRole(AccessibleRole::TEXT);
    }

    std::any Labeled::queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters)
    {
        if (attribute == AccessibleAttribute::TEXT || attribute == AccessibleAttribute::MNEMONIC)
        {
            const cnaui::detail::MnemonicText parsed(getText(), isMnemonicParsing());
            if (attribute == AccessibleAttribute::MNEMONIC)
                return parsed.index >= 0 ? std::any(parsed.text.substr(static_cast<std::size_t>(parsed.index), 1)) : std::any();
            return cnaui::detail::accessibleText(getAccessibleText().empty() ? parsed.text : getAccessibleText());
        }
        return Control::queryAccessibleAttribute(attribute, parameters);
    }
    namespace
    {
        class PlainLabelSkin final : public skin::LabeledSkin
        {
        public:
            explicit PlainLabelSkin(Labeled& label) : skin::LabeledSkin(label) { consumeMouseEvents(false); }
        };
    }
    skin::LabelSkin::LabelSkin(Label& control) : PublicSkin(control, [&control] { return std::make_shared<PlainLabelSkin>(control); }) {}
    SkinPtr Label::createDefaultSkin() { return std::make_shared<skin::LabelSkin>(*this); }
}

// ---- Skin -------------------------------------------------------------------------------------

namespace cnaui::scene::control::skin
{
    using detail::TextLayout;
    using geometry::HPos;
    using geometry::Pos;
    using geometry::VPos;

    namespace
    {
        /// Whether the text node is among the children: not for an empty text beside a graphic, as in JavaFX 21
        /// (tools/javafx-probes/EmptyTextNodeLab).
        bool showsText(const Labeled& labeled, bool withGraphic)
        {
            return labeled.getContentDisplay() != ContentDisplay::GRAPHIC_ONLY && !(withGraphic && labeled.getText().empty());
        }
    }

    LabeledSkin::LabeledSkin(Labeled& control) : SkinBase(control), text_(std::make_shared<text::Text>()), underline_(std::make_shared<shape::Line>())
    {
        text_->getStyleClass().add("text");
        // placed by its baseline, as in JavaFX 21 (tools/javafx-probes/TextOriginLab): its layoutY is the baseline
        text_->setTextOrigin(VPos::BASELINE);
        text_->setManaged(false);
        text_->setMouseTransparent(true);
        text_->fontProperty().bind(control.fontProperty());
        text_->fillProperty().bind(control.textFillProperty());
        text_->underlineProperty().bind(control.underlineProperty());
        text_->textAlignmentProperty().bind(control.textAlignmentProperty());
        // The spacing of the lines is set when the label is laid out: with whole pixels a line is a whole number high.
        registerChangeListener(control.graphicProperty(), [this] { updateChildren(); });
        registerChangeListener(control.contentDisplayProperty(), [this] { updateChildren(); });
        underline_->getStyleClass().add("mnemonic-underline");
        underline_->setManaged(false);
        underline_->setMouseTransparent(true);
        underline_->strokeProperty().bind(control.textFillProperty());
        registerChangeListener(control.textProperty(), [this] { updateMnemonic(); });
        registerChangeListener(control.mnemonicParsingProperty(), [this] { updateMnemonic(); });
        registerChangeListener(control.sceneProperty(), [this] { updateMnemonic(); });
        if (auto* label = dynamic_cast<Label*>(&control))
            registerChangeListener(label->labelForProperty(), [this] { updateMnemonic(); });
        consumeMouseEvents(true);
        LabeledSkin::updateChildren();
        updateMnemonic();
    }

    void LabeledSkin::updateMnemonic()
    {
        auto& l = getSkinnable();
        // A scene takes itself from its nodes before it is destroyed, so the pointer is valid.
        if (mnemonic_ && mnemonicScene_ != nullptr)
            mnemonicScene_->removeMnemonic(mnemonic_);
        mnemonic_.reset();
        mnemonicScene_ = l.getScene();
        const detail::MnemonicText parsed(l.getText(), l.isMnemonicParsing());
        if ((parsed.index >= 0) != (underline_->getParent() != nullptr) || (text_->getParent() != nullptr) != showsText(l, graphic_ != nullptr))
            updateChildren();
        const auto* label = dynamic_cast<const Label*>(&l);
        const NodePtr target = label != nullptr ? label->getLabelFor() : l.weak_from_this().lock();
        if (mnemonicScene_ == nullptr || parsed.key.isNull() || !target)
            return;
        mnemonic_ = std::make_shared<input::Mnemonic>(target, parsed.key);
        mnemonicScene_->addMnemonic(mnemonic_);
    }

    void LabeledSkin::dispose()
    {
        if (mnemonic_ && mnemonicScene_ != nullptr)
            mnemonicScene_->removeMnemonic(mnemonic_);
        mnemonic_.reset();
        underline_->strokeProperty().unbind();
        text_->fontProperty().unbind();
        text_->fillProperty().unbind();
        text_->underlineProperty().unbind();
        text_->textAlignmentProperty().unbind();
        SkinBase::dispose();
    }

    NodePtr LabeledSkin::shownGraphic() const
    {
        const auto& l = getSkinnable();
        return l.getContentDisplay() == ContentDisplay::TEXT_ONLY ? nullptr : l.getGraphic();
    }

    bool LabeledSkin::isHorizontal() const
    {
        const auto display = getSkinnable().getContentDisplay();
        return display == ContentDisplay::LEFT || display == ContentDisplay::RIGHT;
    }

    void LabeledSkin::updateChildren()
    {
        const NodePtr graphic = shownGraphic();
        std::vector<NodePtr> children = extraChildren_;
        if (graphic)
            children.push_back(graphic);
        if (showsText(getSkinnable(), graphic != nullptr))
        {
            children.push_back(text_);
            if (getSkinnable().isMnemonicParsing() && detail::MnemonicText(getSkinnable().getText()).index >= 0)
                children.push_back(underline_);
        }
        graphic_ = graphic;
        getChildren().setAll(std::move(children));
    }

    std::string LabeledSkin::displayedText() const
    {
        const auto& l = getSkinnable();
        if (l.getContentDisplay() == ContentDisplay::GRAPHIC_ONLY)
            return {};
        if (!l.isMnemonicParsing() || l.getText().find('_') == std::string::npos)
            return l.getText();
        return detail::MnemonicText(l.getText()).text;
    }

    TextLayout::Options LabeledSkin::textOptions(double width) const
    {
        TextLayout::Options options;
        options.wrappingWidth = getSkinnable().isWrapText() && width > 0 ? width : 0;
        // The lines of a label are a whole number of pixels high, as TextLayout::controlLine() tells: 16 with a font of
        // 13, so two lines are 32 high, not 30.27. So they are also when the label does not snap to pixels; only its
        // padding then counts as it is (tools/javafx-probes/LabelSnapLab.java).
        const auto& l = getSkinnable();
        const auto line = TextLayout::controlLine(l.getFont());
        options.lineSpacing = l.getLineSpacing() + line.height + line.gap - TextLayout::lineHeight(l.getFont());
        return options;
    }

    namespace
    {
        // As measured in JavaFX 21 the padding of the label counts in whole pixels, rounded up: 5.4 are 6.
        geometry::Insets snappedLabelPadding(const Labeled& l)
        {
            if (l.getText().empty() && !l.getGraphic()) // nothing to keep a distance from: a check box without a text is its box
                return {};
            const auto& pad = l.getLabelPadding();
            return {l.snapSize(pad.getTop()), l.snapSize(pad.getRight()), l.snapSize(pad.getBottom()), l.snapSize(pad.getLeft())};
        }
    }

    double LabeledSkin::computePrefWidth(double, double, double right, double, double left) const
    {
        const auto& l = getSkinnable();
        const auto text = displayedText();
        const double textWidth = text.empty() ? 0 : TextLayout(text, l.getFont(), textOptions(0)).width();
        const auto graphic = shownGraphic();
        double width = textWidth;
        if (graphic)
        {
            const double g = graphic->prefWidth(-1);
            width = text.empty() ? g : isHorizontal() ? g + l.getGraphicTextGap() + textWidth : std::max(g, textWidth);
        }
        return left + snappedLabelPadding(l).getLeft() + width + snappedLabelPadding(l).getRight() + right;
    }

    double LabeledSkin::computePrefHeight(double width, double top, double right, double bottom, double left) const
    {
        const auto& l = getSkinnable();
        const auto text = displayedText();
        const auto graphic = shownGraphic();
        double available = width < 0 ? 0 : std::max(1.0, width - left - right - snappedLabelPadding(l).getLeft() - snappedLabelPadding(l).getRight());
        if (graphic && isHorizontal() && available > 0)
            available = std::max(1.0, available - graphic->prefWidth(-1) - l.getGraphicTextGap());
        // Whole pixels for the text, as JavaFX has them: a label of one line of 15.13 is 16 high.
        const double exact = text.empty() ? (graphic ? 0 : TextLayout::lineHeight(l.getFont())) : TextLayout(text, l.getFont(), textOptions(available)).height();
        // With whole pixels the last line is as high as the others, see textOptions().
        const double textHeight = exact > 0 ? exact - TextLayout::lineHeight(l.getFont()) + TextLayout::controlLine(l.getFont()).height : exact;
        double height = textHeight;
        if (graphic)
        {
            const double g = graphic->prefHeight(-1);
            const auto display = l.getContentDisplay();
            height = !text.empty() && (display == ContentDisplay::TOP || display == ContentDisplay::BOTTOM) ? g + l.getGraphicTextGap() + textHeight : std::max(g, textHeight);
        }
        return top + snappedLabelPadding(l).getTop() + height + snappedLabelPadding(l).getBottom() + bottom;
    }

    double LabeledSkin::computeMinWidth(double, double, double right, double, double left) const
    {
        const auto& l = getSkinnable();
        const auto text = displayedText();
        double width = 0;
        if (!text.empty())
        {
            const double full = TextLayout::measure(text.substr(0, text.find('\n')), l.getFont());
            width = l.getTextOverrun() == OverrunStyle::CLIP ? 0 : std::min(full, TextLayout::measure(l.getEllipsisString(), l.getFont()));
        }
        if (const auto graphic = shownGraphic())
        {
            const double g = graphic->minWidth(-1);
            width = text.empty() ? g : isHorizontal() ? g + l.getGraphicTextGap() + width : std::max(g, width);
        }
        return left + snappedLabelPadding(l).getLeft() + width + snappedLabelPadding(l).getRight() + right;
    }

    double LabeledSkin::computeMinHeight(double, double top, double, double bottom, double) const
    {
        const auto& l = getSkinnable();
        const auto text = displayedText();
        // As measured in JavaFX 21 (tools/javafx-probes/EmptyLabelLab.java), a label without text and graphic is still a
        // line high, at least as at most. With a graphic and no text it keeps the line, not rounded, as its least height,
        // though it prefers the height of the graphic (EmptyLabel2Lab): a layout gives it the line, as to a legend item.
        const auto shown = shownGraphic();
        double height = text.empty() && shown ? TextLayout::lineHeight(l.getFont()) : TextLayout::controlLine(l.getFont()).height;
        if (const auto& graphic = shown)
        {
            const double g = graphic->minHeight(-1);
            const auto display = l.getContentDisplay();
            height = !text.empty() && (display == ContentDisplay::TOP || display == ContentDisplay::BOTTOM) ? g + l.getGraphicTextGap() + height : std::max(g, height);
        }
        return top + snappedLabelPadding(l).getTop() + height + snappedLabelPadding(l).getBottom() + bottom;
    }

    double LabeledSkin::computeMaxWidth(double, double, double, double, double) const { return getSkinnable().prefWidth(-1); }
    double LabeledSkin::computeMaxHeight(double width, double, double, double, double) const { return getSkinnable().prefHeight(width); }

    double LabeledSkin::computeBaselineOffset(double top, double right, double bottom, double left) const
    {
        const auto& l = getSkinnable();
        const double text = TextLayout::lineHeight(l.getFont());
        // The baseline is at a whole pixel as well, 13 with a font of 13, as in JavaFX.
        double offset = TextLayout::controlLine(l.getFont()).baseline;
        if (const auto graphic = shownGraphic())
        {
            const double g = graphic->prefHeight(-1);
            const auto display = l.getContentDisplay();
            if (display == ContentDisplay::TOP)
                offset += g + l.getGraphicTextGap();
            else if (display != ContentDisplay::BOTTOM)
                offset += std::max(0.0, g - text) / 2;
        }
        (void)right;
        (void)bottom;
        (void)left;
        return top + snappedLabelPadding(l).getTop() + offset;
    }

    void LabeledSkin::layoutLabelInArea(double x, double y, double w, double h)
    {
        auto& l = getSkinnable();
        const auto pad = snappedLabelPadding(l);
        x += pad.getLeft();
        y += pad.getTop();
        w = std::max(0.0, w - pad.getLeft() - pad.getRight());
        h = std::max(0.0, h - pad.getTop() - pad.getBottom());
        const auto graphic = shownGraphic();
        const std::string full = displayedText();
        const auto display = l.getContentDisplay();
        const bool beside = isHorizontal(), stacked = display == ContentDisplay::TOP || display == ContentDisplay::BOTTOM;
        double gw = 0, gh = 0, gap = 0;
        if (graphic)
        {
            if (graphic->isResizable() && graphic->isManaged())
            {
                graphic->autosize();
                if (full.empty() && graphic->getLayoutBounds().getWidth() > w) // the whole label is the graphic
                    graphic->resize(std::max(w, graphic->minWidth(-1)), graphic->getLayoutBounds().getHeight());
            }
            gw = graphic->getLayoutBounds().getWidth();
            gh = graphic->getLayoutBounds().getHeight();
            gap = full.empty() ? 0 : l.getGraphicTextGap();
        }
        const double textW = std::max(0.0, beside ? w - gw - gap : w), textH = std::max(0.0, stacked ? h - gh - gap : h);

        // Shorten the text to the room there is.
        std::string shown = full;
        auto options = textOptions(textW);
        if (l.getTextOverrun() != OverrunStyle::CLIP && !full.empty())
        {
            static constexpr std::pair<detail::Truncate, bool> modes[] = {{detail::Truncate::None, false}, {detail::Truncate::End, false}, {detail::Truncate::End, true}, {detail::Truncate::Center, false},
                                                                          {detail::Truncate::Center, true}, {detail::Truncate::Start, false}, {detail::Truncate::Start, true}};
            const auto [where, words] = modes[static_cast<std::size_t>(l.getTextOverrun())];
            // A cut text shows only with 2 beside it, as measured in JavaFX 21 (tools/javafx-probes/EllipsisWidth2Lab).
            constexpr double cutMargin = 2;
            const TextLayout wanted(full, l.getFont(), options);
            if (l.isWrapText())
            {
                const auto& lines = wanted.lines();
                std::size_t fitting = lines.size();
                while (fitting > 1 && lines[fitting - 1].y + lines[fitting - 1].height > textH + 0.5)
                    --fitting;
                if (fitting < lines.size())
                {
                    const auto& last = lines[fitting - 1];
                    const std::string rest = full.substr(static_cast<std::size_t>(last.start), static_cast<std::size_t>(last.end - last.start));
                    shown = full.substr(0, static_cast<std::size_t>(last.start)) +
                            detail::truncateText(rest + std::string(200, ' ') + ".", l.getFont(), textW, l.getEllipsisString(), detail::Truncate::End, words, cutMargin);
                }
            }
            else if (wanted.width() > textW + 0.01)
            {
                shown.clear();
                for (std::size_t start = 0; start <= full.size();)
                {
                    const std::size_t end = std::min(full.find('\n', start), full.size());
                    shown += (start > 0 ? "\n" : "") + detail::truncateText(full.substr(start, end - start), l.getFont(), textW, l.getEllipsisString(), where, words, cutMargin);
                    start = end + 1;
                }
            }
        }
        l.textTruncated_.store(shown != full);
        text_->setText(shown);
        const TextLayout measured(shown, l.getFont(), options);
        // Wrapped and aligned lines need a common width.
        text_->setWrappingWidth(l.isWrapText() ? std::min(textW, measured.width() + 0.01) : 0);
        const auto line = TextLayout::controlLine(l.getFont());
        const double tw = shown.empty() ? 0 : measured.width();
        const double th = shown.empty() ? 0 : measured.height() - TextLayout::lineHeight(l.getFont()) + line.height;

        const HPos hpos = l.getAlignment().getHpos();
        const VPos vpos = l.getAlignment().getVpos();
        const double cw = !graphic ? tw : beside ? gw + gap + tw : std::max(gw, tw), ch = !graphic ? th : stacked ? gh + gap + th : std::max(gh, th);
        const double cx = x + (hpos == HPos::CENTER ? (w - cw) / 2 : hpos == HPos::RIGHT ? w - cw : 0);
        const double cy = y + (vpos == VPos::TOP ? 0 : vpos == VPos::BOTTOM ? h - ch : (h - ch) / 2);
        const auto across = [](double size, double inner, auto pos, auto low, auto high) { return pos == low ? 0 : pos == high ? size - inner : (size - inner) / 2; };
        double tx = cx, ty = cy, gx = cx, gy = cy;
        switch (display)
        {
        case ContentDisplay::LEFT:
            tx = cx + (graphic ? gw + gap : 0);
            ty = cy + (ch - th) / 2;
            gy = cy + (ch - gh) / 2;
            break;
        case ContentDisplay::RIGHT:
            gx = cx + tw + gap;
            ty = cy + (ch - th) / 2;
            gy = cy + (ch - gh) / 2;
            break;
        case ContentDisplay::TOP:
            ty = cy + (graphic ? gh + gap : 0);
            tx = cx + across(cw, tw, hpos, HPos::LEFT, HPos::RIGHT);
            gx = cx + across(cw, gw, hpos, HPos::LEFT, HPos::RIGHT);
            break;
        case ContentDisplay::BOTTOM:
            gy = cy + th + gap;
            tx = cx + across(cw, tw, hpos, HPos::LEFT, HPos::RIGHT);
            gx = cx + across(cw, gw, hpos, HPos::LEFT, HPos::RIGHT);
            break;
        default:
            tx = cx + (cw - tw) / 2;
            ty = cy + (ch - th) / 2;
            gx = cx + (cw - gw) / 2;
            gy = cy + (ch - gh) / 2;
        }
        // Whole pixels keep glyphs sharp; the baseline is at a whole pixel, as in JavaFX.
        const double ascent = TextLayout(std::string("x"), l.getFont()).baseline();
        text_->setLineSpacing(options.lineSpacing);
        text_->relocate(std::round(tx), std::round(ty) + line.baseline - ascent);
        if (underline_->getParent() != nullptr)
        {
            // Hidden if the character was cut off.
            const int index = detail::MnemonicText(l.getText()).index, end = detail::nextGrapheme(full, index);
            const bool there = shown.compare(0, static_cast<std::size_t>(end), full, 0, static_cast<std::size_t>(end)) == 0;
            underline_->setOpacity(there ? 1 : 0);
            if (const auto range = there ? measured.range(index, end) : std::vector<geometry::Bounds>(); !range.empty())
            {
                const auto& marked = measured.lines()[static_cast<std::size_t>(measured.lineOf(index))];
                const double below = std::round(ty) + std::round(marked.y + marked.ascent) + 1.5;
                underline_->setStartX(std::round(tx) + range.front().getMinX());
                underline_->setEndX(std::round(tx) + range.front().getMaxX());
                underline_->setStartY(below);
                underline_->setEndY(below);
            }
        }
        if (graphic && graphic->isManaged())
            graphic->relocate(std::round(gx), std::round(gy));
        if (l.getTextOverrun() == OverrunStyle::CLIP && tw > textW)
        {
            auto clip = std::dynamic_pointer_cast<layout::Region>(text_->getClip());
            if (!clip)
                text_->setClip(clip = std::make_shared<layout::Region>());
            // the text is placed by its baseline: its glyphs are above its origin
            clip->resizeRelocate(0, text_->getLayoutBounds().getMinY(), textW, std::max(textH, th));
        }
        else if (text_->getClip())
            text_->setClip(nullptr);
    }
}
