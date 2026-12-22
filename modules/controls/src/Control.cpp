// SPDX-License-Identifier: MIT
#include "CNAUI/scene/control/Control.hpp"

#include "CNAUI/scene/control/ContextMenu.hpp"
#include "CNAUI/scene/control/Skin.hpp"
#include "CNAUI/scene/control/Tooltip.hpp"
#include "Styles.hpp"

namespace cnaui::scene::control
{
    Control::Control()
        : skin_(this, "skin", nullptr, [this] { skinChanged(); }), tooltip_(this, "tooltip", nullptr, [this] { installContextMenu(); }),
          contextMenu_(this, "contextMenu", nullptr, [this] { installContextMenu(); })
    {
        installStyles();
    }

    Control::~Control()
    {
        // The skin refers to members of the derived class, which are gone already. Subclasses keep
        // no skin state, so all that is left is to end its subscriptions quietly.
        installedSkin_.reset();
    }

    void Control::ensureSkin() const
    {
        if (!skin_.get())
        {
            auto& self = const_cast<Control&>(*this); // NOLINT(cppcoreguidelines-pro-type-const-cast): lazy creation
            self.setSkin(self.createDefaultSkin());
        }
    }

    void Control::skinChanged()
    {
        const auto next = getSkin();
        if (next == installedSkin_)
            return;
        if (installedSkin_)
            installedSkin_->dispose();
        installedSkin_ = next;
        if (next)
            next->install();
        else
            getChildren().clear();
        requestLayout();
    }

    void Control::installContextMenu()
    {
        Tooltip::uninstall(*this);
        if (getTooltip())
            Tooltip::install(*this, getTooltip());
        popupHandlers_.clear();
        if (getContextMenu())
            popupHandlers_.emplace_back(addEventHandler(input::ContextMenuEvent::CONTEXT_MENU_REQUESTED, [this](input::ContextMenuEvent& event) {
                getContextMenu()->show(*this, event.getScreenX(), event.getScreenY());
                event.consume();
            }));
    }

    void Control::sceneChanged(Scene* oldScene)
    {
        Region::sceneChanged(oldScene);
        if (getScene() != nullptr)
            ensureSkin();
    }

    double Control::computeMinWidth(double height) const
    {
        ensureSkin();
        return getSkin() ? getSkin()->computeMinWidth(height, snappedTopInset(), snappedRightInset(), snappedBottomInset(), snappedLeftInset()) : 0;
    }
    double Control::computeMinHeight(double width) const
    {
        ensureSkin();
        return getSkin() ? getSkin()->computeMinHeight(width, snappedTopInset(), snappedRightInset(), snappedBottomInset(), snappedLeftInset()) : 0;
    }
    double Control::computePrefWidth(double height) const
    {
        ensureSkin();
        return getSkin() ? getSkin()->computePrefWidth(height, snappedTopInset(), snappedRightInset(), snappedBottomInset(), snappedLeftInset()) : 0;
    }
    double Control::computePrefHeight(double width) const
    {
        ensureSkin();
        return getSkin() ? getSkin()->computePrefHeight(width, snappedTopInset(), snappedRightInset(), snappedBottomInset(), snappedLeftInset()) : 0;
    }
    double Control::computeMaxWidth(double height) const
    {
        ensureSkin();
        return getSkin() ? getSkin()->computeMaxWidth(height, snappedTopInset(), snappedRightInset(), snappedBottomInset(), snappedLeftInset()) : 0;
    }
    double Control::computeMaxHeight(double width) const
    {
        ensureSkin();
        return getSkin() ? getSkin()->computeMaxHeight(width, snappedTopInset(), snappedRightInset(), snappedBottomInset(), snappedLeftInset()) : 0;
    }
    double Control::getBaselineOffset() const
    {
        ensureSkin();
        return getSkin() ? getSkin()->computeBaselineOffset(snappedTopInset(), snappedRightInset(), snappedBottomInset(), snappedLeftInset()) : Region::getBaselineOffset();
    }

    void Control::layoutChildren()
    {
        if (const auto skin = getSkin())
            skin->layoutChildren(snappedLeftInset(), snappedTopInset(), std::max(0.0, innerWidth()), std::max(0.0, innerHeight()));
    }

    // ---- Skin ---------------------------------------------------------------------------------

    Skin::Skin(Control& control) : control_(control) { control.getChildren().clear(); }

    void Skin::consumeMouseEvents(bool consume)
    {
        if (consume)
            consuming_ = control_.addEventHandler(input::MouseEvent::ANY, [](input::MouseEvent& event) { event.consume(); });
        else
            consuming_ = {};
    }

    void Skin::dispose()
    {
        consuming_ = {};
        subscriptions_.clear();
        watched_.clear();
    }

    double Skin::computeMinWidth(double, double, double right, double, double left) const
    {
        double low = 0, high = 0;
        for (const auto& child : getChildren())
            if (child->isManaged())
            {
                const double x = child->getLayoutBounds().getMinX() + child->getLayoutX();
                low = std::min(low, x);
                high = std::max(high, x + child->minWidth(-1));
            }
        return left + high - low + right;
    }
    double Skin::computeMinHeight(double, double top, double, double bottom, double) const
    {
        double low = 0, high = 0;
        for (const auto& child : getChildren())
            if (child->isManaged())
            {
                const double y = child->getLayoutBounds().getMinY() + child->getLayoutY();
                low = std::min(low, y);
                high = std::max(high, y + child->minHeight(-1));
            }
        return top + high - low + bottom;
    }
    double Skin::computePrefWidth(double, double, double right, double, double left) const
    {
        double low = 0, high = 0;
        for (const auto& child : getChildren())
            if (child->isManaged())
            {
                const double x = child->getLayoutBounds().getMinX() + child->getLayoutX();
                low = std::min(low, x);
                high = std::max(high, x + child->prefWidth(-1));
            }
        return left + high - low + right;
    }
    double Skin::computePrefHeight(double, double top, double, double bottom, double) const
    {
        double low = 0, high = 0;
        for (const auto& child : getChildren())
            if (child->isManaged())
            {
                const double y = child->getLayoutBounds().getMinY() + child->getLayoutY();
                low = std::min(low, y);
                high = std::max(high, y + child->prefHeight(-1));
            }
        return top + high - low + bottom;
    }
    double Skin::computeMaxWidth(double, double, double, double, double) const { return layout::Region::MAX_VALUE; }
    double Skin::computeMaxHeight(double, double, double, double, double) const { return layout::Region::MAX_VALUE; }

    double Skin::computeBaselineOffset(double, double, double, double) const
    {
        for (const auto& child : getChildren())
            if (child->isManaged())
                if (const double offset = child->getBaselineOffset(); offset != Node::BASELINE_OFFSET_SAME_AS_HEIGHT)
                    return child->getLayoutBounds().getMinY() + child->getLayoutY() + offset;
        return Node::BASELINE_OFFSET_SAME_AS_HEIGHT;
    }

    void Skin::layoutChildren(double x, double y, double w, double h)
    {
        for (const auto& child : std::vector<NodePtr>(getChildren().asVector()))
            if (child->isManaged())
                layout::Region::layoutInArea(*child, x, y, w, h, 0, {}, true, true, geometry::HPos::CENTER, geometry::VPos::CENTER);
    }
}
