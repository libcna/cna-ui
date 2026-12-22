// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/control/PopupControl.hpp"
#include "CNAUI/util/Duration.hpp"

namespace cnaui::scene::control
{
    namespace skin
    {
        class TooltipSkin;
    }

    /// A hint that appears while the pointer rests over a node. Set it with Control::setTooltip(), or
    /// for other nodes with install().
    class Tooltip : public PopupControl
    {
    public:
        explicit Tooltip(const std::string& text = {});
        [[nodiscard]] beans::property::Property<std::string>& textProperty() { return label_->textProperty(); }
        [[nodiscard]] const std::string& getText() const { return label_->getText(); }
        void setText(const std::string& text) { label_->setText(text); }
        [[nodiscard]] beans::property::Property<text::Font>& fontProperty() { return label_->fontProperty(); }
        [[nodiscard]] const text::Font& getFont() const { return label_->getFont(); }
        void setFont(const text::Font& font) { label_->setFont(font); }
        [[nodiscard]] beans::property::Property<bool>& wrapTextProperty() { return label_->wrapTextProperty(); }
        [[nodiscard]] bool isWrapText() const { return label_->isWrapText(); }
        void setWrapText(bool wrap) { label_->setWrapText(wrap); }
        [[nodiscard]] beans::property::Property<NodePtr>& graphicProperty() { return label_->graphicProperty(); }
        [[nodiscard]] const NodePtr& getGraphic() const { return label_->getGraphic(); }
        void setGraphic(NodePtr graphic) { label_->setGraphic(std::move(graphic)); }
        [[nodiscard]] beans::property::Property<ContentDisplay>& contentDisplayProperty() { return label_->contentDisplayProperty(); }
        [[nodiscard]] ContentDisplay getContentDisplay() const { return label_->getContentDisplay(); }
        void setContentDisplay(ContentDisplay value) { label_->setContentDisplay(value); }
        [[nodiscard]] beans::property::Property<double>& graphicTextGapProperty() { return label_->graphicTextGapProperty(); }
        [[nodiscard]] double getGraphicTextGap() const { return label_->getGraphicTextGap(); }
        void setGraphicTextGap(double value) { label_->setGraphicTextGap(value); }
        [[nodiscard]] beans::property::Property<text::TextAlignment>& textAlignmentProperty() { return label_->textAlignmentProperty(); }
        [[nodiscard]] text::TextAlignment getTextAlignment() const { return label_->getTextAlignment(); }
        void setTextAlignment(text::TextAlignment value) { label_->setTextAlignment(value); }
        [[nodiscard]] beans::property::Property<OverrunStyle>& textOverrunProperty() { return label_->textOverrunProperty(); }
        [[nodiscard]] OverrunStyle getTextOverrun() const { return label_->getTextOverrun(); }
        void setTextOverrun(OverrunStyle value) { label_->setTextOverrun(value); }
        /// Whether the pointer rests over the node, so that the tooltip shows or is about to.
        CNAUI_READ_ONLY_BOOL_PROPERTY(Activated, activated)
        CNAUI_PROPERTY(util::Duration, ShowDelay, showDelay)
        CNAUI_PROPERTY(util::Duration, ShowDuration, showDuration)
        CNAUI_PROPERTY(util::Duration, HideDelay, hideDelay)

        static void install(Node& node, const std::shared_ptr<Tooltip>& tooltip);
        static void uninstall(Node& node);
        static void uninstall(Node& node, const std::shared_ptr<Tooltip>& tooltip)
        {
            (void)tooltip; // a node has only one
            uninstall(node);
        }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;

    private:
        friend class skin::TooltipSkin;
        struct Watch;
        Tooltip(const std::shared_ptr<Label>& label, const std::string& text);
        std::shared_ptr<Label> label_;
        css::OwnedProperty<util::Duration> showDelay_, showDuration_, hideDelay_;
        css::StoredProperty<bool> activated_;
    };
}
