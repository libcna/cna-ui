// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/layout/Region.hpp"

namespace cnaui::scene::control
{
    class ContextMenu;
    class Skin;
    class Tooltip;
    using SkinPtr = std::shared_ptr<Skin>;

    /// Base class of all controls: a region whose appearance comes from a replaceable Skin.
    ///
    /// The default skin is created when the control becomes part of a scene or is first measured.
    class Control : public layout::Region
    {
    public:
        ~Control() override;
        CNAUI_PROPERTY(SkinPtr, Skin, skin)
        CNAUI_PROPERTY(std::shared_ptr<Tooltip>, Tooltip, tooltip)
        CNAUI_PROPERTY(std::shared_ptr<ContextMenu>, ContextMenu, contextMenu)
        [[nodiscard]] bool blocksMouse() const override { return true; }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Control"; }
        [[nodiscard]] double getBaselineOffset() const override;

        /// HELP is the accessible help, else the text of the tooltip, else an empty text. Other attributes go to the
        /// skin first, as in JavaFX.
        [[nodiscard]] std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override;
        /// The skin gets every action that reaches the control.
        void executeAccessibleAction(AccessibleAction action, const std::vector<std::any>& parameters = {}) override;

    protected:
        Control();
        /// Creates the skin used when no other was set.
        [[nodiscard]] virtual SkinPtr createDefaultSkin() = 0;
        [[nodiscard]] double computeMinWidth(double height) const override;
        [[nodiscard]] double computeMinHeight(double width) const override;
        [[nodiscard]] double computePrefWidth(double height) const override;
        [[nodiscard]] double computePrefHeight(double width) const override;
        [[nodiscard]] double computeMaxWidth(double height) const override;
        [[nodiscard]] double computeMaxHeight(double width) const override;
        void layoutChildren() override;
        void sceneChanged(Scene* oldScene) override;
        /// Creates the default skin if there is none yet.
        void ensureSkin() const;

    private:
        friend class Skin;
        void skinChanged();
        void installContextMenu();
        void installMenuKeys();
        css::OwnedProperty<SkinPtr> skin_;
        SkinPtr installedSkin_;
        css::OwnedProperty<std::shared_ptr<Tooltip>> tooltip_;
        css::OwnedProperty<std::shared_ptr<ContextMenu>> contextMenu_;
        std::vector<util::ScopedSubscription> popupHandlers_;
        std::shared_ptr<void> menuKeys_; ///< the accelerators of the context menu in the scene
    };
}
