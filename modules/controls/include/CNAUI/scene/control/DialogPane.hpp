// SPDX-License-Identifier: MIT
#pragma once

#include <map>

#include "CNAUI/scene/control/ButtonType.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/layout/Pane.hpp"

namespace cnaui::scene::control
{
    class DialogBase;

    /// The content of a Dialog: header with graphic, content, more content that can be shown, and buttons.
    class DialogPane : public layout::Pane
    {
    public:
        DialogPane();
        /// A node in place of the header text and the graphic.
        CNAUI_PROPERTY(NodePtr, Header, header)
        CNAUI_PROPERTY(std::string, HeaderText, headerText)
        CNAUI_PROPERTY(NodePtr, Graphic, graphic)
        /// A node in place of the content text.
        CNAUI_PROPERTY(NodePtr, Content, content)
        CNAUI_PROPERTY(std::string, ContentText, contentText)
        /// Content below that the user can show and hide.
        CNAUI_PROPERTY(NodePtr, ExpandableContent, expandableContent)
        CNAUI_BOOL_PROPERTY(Expanded, expanded)
        [[nodiscard]] collections::ObservableList<ButtonType>& getButtonTypes() { return buttonTypes_; }
        /// The button made for this type, usually a Button; nothing if there is none.
        [[nodiscard]] NodePtr lookupButton(const ButtonType& type) const;
        [[nodiscard]] std::string_view getTypeSelector() const override { return "DialogPane"; }

        /// @internal
        void setDialog(DialogBase* dialog) { dialog_ = dialog; }
        /// @internal Puts the focus into the content, or else on the default button.
        void focusFirst();

    protected:
        virtual NodePtr createButton(const ButtonType& type);
        virtual NodePtr createButtonBar();
        virtual NodePtr createDetailsButton();
        [[nodiscard]] std::optional<geometry::Orientation> getContentBias() const override { return geometry::Orientation::HORIZONTAL; }
        [[nodiscard]] double computeMinWidth(double height) const override;
        [[nodiscard]] double computeMinHeight(double width) const override;
        [[nodiscard]] double computePrefWidth(double height) const override;
        [[nodiscard]] double computePrefHeight(double width) const override;
        void layoutChildren() override;

    private:
        void rebuild();
        void updateButtons();
        [[nodiscard]] std::vector<Node*> parts() const; ///< visible, from top to bottom
        css::OwnedProperty<NodePtr> header_;
        css::OwnedProperty<std::string> headerText_;
        css::OwnedProperty<NodePtr> graphic_, content_;
        css::OwnedProperty<std::string> contentText_;
        css::OwnedProperty<NodePtr> expandableContent_;
        css::OwnedProperty<bool> expanded_;
        collections::ObservableList<ButtonType> buttonTypes_;
        std::vector<std::pair<ButtonType, NodePtr>> buttons_;
        NodePtr top_, middle_, bar_, details_;
        [[nodiscard]] double sideWidth() const;
        [[nodiscard]] double partHeight(const Node& part, double width) const;
        NodePtr side_; ///< the graphic beside the content, when there is no header
        std::shared_ptr<Label> contentLabel_;
        DialogBase* dialog_ = nullptr;
    };
}
