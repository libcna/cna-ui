// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/Control.hpp"

namespace cnaui::scene::control
{
    /// Shows a part of a larger node.
    class ScrollPane : public Control
    {
    public:
        enum class ScrollBarPolicy { NEVER, ALWAYS, AS_NEEDED };

        explicit ScrollPane(NodePtr content = nullptr);
        CNAUI_PROPERTY(NodePtr, Content, content)
        /// Adds CONTENTS, a NodePtr.
        [[nodiscard]] std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override
        {
            if (attribute == AccessibleAttribute::CONTENTS)
                return getContent() ? std::any(getContent()) : std::any();
            return Control::queryAccessibleAttribute(attribute, parameters);
        }
        CNAUI_PROPERTY(ScrollBarPolicy, HbarPolicy, hbarPolicy)
        CNAUI_PROPERTY(ScrollBarPolicy, VbarPolicy, vbarPolicy)
        /// Position between hmin and hmax, or vmin and vmax.
        CNAUI_PROPERTY(double, Hvalue, hvalue)
        CNAUI_PROPERTY(double, Vvalue, vvalue)
        CNAUI_PROPERTY(double, Hmin, hmin)
        CNAUI_PROPERTY(double, Hmax, hmax)
        CNAUI_PROPERTY(double, Vmin, vmin)
        CNAUI_PROPERTY(double, Vmax, vmax)
        /// Whether the content gets the size of the viewport as far as its limits allow.
        CNAUI_BOOL_PROPERTY(FitToWidth, fitToWidth)
        CNAUI_BOOL_PROPERTY(FitToHeight, fitToHeight)
        /// Whether the content can be dragged with the mouse.
        CNAUI_BOOL_PROPERTY(Pannable, pannable)
        CNAUI_PROPERTY(double, PrefViewportWidth, prefViewportWidth)
        CNAUI_PROPERTY(double, PrefViewportHeight, prefViewportHeight)
        CNAUI_PROPERTY(double, MinViewportWidth, minViewportWidth)
        CNAUI_PROPERTY(double, MinViewportHeight, minViewportHeight)
        /// Place and size of the visible part.
        CNAUI_READ_ONLY_PROPERTY(Bounds, ViewportBounds, viewportBounds)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "ScrollPane"; }

        /// @internal Scrolls as little as necessary to show a box in the content's coordinates.
        void reveal(const Bounds& box);

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;

    private:
        friend class ScrollPaneSkin;
        css::OwnedProperty<NodePtr> content_;
        css::StyleableProperty<ScrollBarPolicy> hbarPolicy_, vbarPolicy_;
        css::OwnedProperty<double> hvalue_, vvalue_, hmin_, hmax_, vmin_, vmax_;
        css::StyleableProperty<bool> fitToWidth_, fitToHeight_, pannable_;
        css::OwnedProperty<double> prefViewportWidth_, prefViewportHeight_, minViewportWidth_, minViewportHeight_;
        css::StoredProperty<Bounds> viewportBounds_;
    };
}
