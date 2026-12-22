// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/layout/Region.hpp"
#include "CNAUI/stage/PopupWindow.hpp"

namespace cnaui::scene::control
{
    class PopupControl;

    /// Appearance of a PopupControl: it has the node that fills the popup. What JavaFX calls a Skin of a popup.
    class PopupSkin
    {
    public:
        explicit PopupSkin(PopupControl& control) : control_(control) {}
        virtual ~PopupSkin() = default;
        PopupSkin(const PopupSkin&) = delete;
        PopupSkin& operator=(const PopupSkin&) = delete;
        [[nodiscard]] PopupControl& getSkinnable() const { return control_; }
        /// The content of the popup; always the same node.
        [[nodiscard]] virtual NodePtr getNode() const = 0;
        /// Called when the popup gets another skin.
        virtual void dispose() {}

    private:
        PopupControl& control_;
    };

    /// Base class of popups with a style and a skin of their own, such as menus and tooltips.
    class PopupControl : public stage::PopupWindow
    {
    public:
        static constexpr double USE_COMPUTED_SIZE = layout::Region::USE_COMPUTED_SIZE;
        static constexpr double USE_PREF_SIZE = layout::Region::USE_PREF_SIZE;
        using SkinPtr = std::shared_ptr<PopupSkin>;

        /// An empty popup; setSkin() fills it.
        PopupControl();
        ~PopupControl() override;

        CNAUI_PROPERTY(SkinPtr, Skin, skin)
        /// @name For style sheets, as with a node
        /// @{
        CNAUI_PROPERTY(std::string, Id, id)
        CNAUI_PROPERTY(std::string, Style, style)
        [[nodiscard]] collections::ObservableList<std::string>& getStyleClass() { return styleClass_; }
        [[nodiscard]] const collections::ObservableList<std::string>& getStyleClass() const { return styleClass_; }
        void pseudoClassStateChanged(css::PseudoClass pseudoClass, bool active);
        /// The node to which style sheets apply.
        [[nodiscard]] Node* getStyleableNode() const { return styled_.get(); }
        /// @}

        /// @name Limits of the size, as in Region
        /// @{
        CNAUI_PROPERTY(double, MinWidth, minWidth)
        CNAUI_PROPERTY(double, MinHeight, minHeight)
        CNAUI_PROPERTY(double, PrefWidth, prefWidth)
        CNAUI_PROPERTY(double, PrefHeight, prefHeight)
        CNAUI_PROPERTY(double, MaxWidth, maxWidth)
        CNAUI_PROPERTY(double, MaxHeight, maxHeight)
        void setMinSize(double width, double height)
        {
            setMinWidth(width);
            setMinHeight(height);
        }
        void setPrefSize(double width, double height)
        {
            setPrefWidth(width);
            setPrefHeight(height);
        }
        void setMaxSize(double width, double height)
        {
            setMaxWidth(width);
            setMaxHeight(height);
        }
        [[nodiscard]] double minWidth(double height) const { return styled_->minWidth(height); }
        [[nodiscard]] double minHeight(double width) const { return styled_->minHeight(width); }
        [[nodiscard]] double prefWidth(double height) const { return styled_->prefWidth(height); }
        [[nodiscard]] double prefHeight(double width) const { return styled_->prefHeight(width); }
        [[nodiscard]] double maxWidth(double height) const { return styled_->maxWidth(height); }
        [[nodiscard]] double maxHeight(double width) const { return styled_->maxHeight(width); }
        /// @}

    protected:
        /// @param content the node of the default skin. It has the style of the popup itself.
        explicit PopupControl(const std::shared_ptr<layout::Region>& content);
        /// Creates the skin used when the popup appears and no other was set.
        [[nodiscard]] virtual SkinPtr createDefaultSkin() { return nullptr; }
        void aboutToShow() override;

    private:
        class Bridge;
        void skinChanged();
        void styleNode(const std::shared_ptr<layout::Region>& node);
        void copyStyleClass();
        std::shared_ptr<layout::Region> content_, styled_;
        SkinPtr installed_;
        css::OwnedProperty<SkinPtr> skin_;
        css::OwnedProperty<std::string> id_, style_;
        css::OwnedProperty<double> minWidth_, minHeight_, prefWidth_, prefHeight_, maxWidth_, maxHeight_;
        collections::ObservableList<std::string> styleClass_;
        std::vector<std::string> copied_; ///< style classes that the node has from here
        std::vector<css::PseudoClass> states_; ///< the active ones
        util::ScopedSubscription styleClassChanges_;
    };
}
