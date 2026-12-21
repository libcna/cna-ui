// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <vector>

#include "CNAUI/scene/control/Control.hpp"

namespace cnaui::scene::control
{
    /// Appearance and behaviour of a control: it creates the nodes inside the control, lays them
    /// out and handles input. Base class for skins of your own, together with SkinBase.
    class Skin
    {
    public:
        virtual ~Skin() = default;
        Skin(const Skin&) = delete;
        Skin& operator=(const Skin&) = delete;
        /// Undoes everything the skin has done to its control.
        virtual void dispose();

        /// @name Asked by the control. The insets are border plus padding.
        /// @{
        [[nodiscard]] virtual double computeMinWidth(double height, double top, double right, double bottom, double left) const;
        [[nodiscard]] virtual double computeMinHeight(double width, double top, double right, double bottom, double left) const;
        [[nodiscard]] virtual double computePrefWidth(double height, double top, double right, double bottom, double left) const;
        [[nodiscard]] virtual double computePrefHeight(double width, double top, double right, double bottom, double left) const;
        [[nodiscard]] virtual double computeMaxWidth(double height, double top, double right, double bottom, double left) const;
        [[nodiscard]] virtual double computeMaxHeight(double width, double top, double right, double bottom, double left) const;
        [[nodiscard]] virtual double computeBaselineOffset(double top, double right, double bottom, double left) const;
        virtual void layoutChildren(double contentX, double contentY, double contentWidth, double contentHeight);
        /// @}

    protected:
        explicit Skin(Control& control) : control_(control) {}
        [[nodiscard]] Control& control() const { return control_; }
        /// The nodes inside the control.
        [[nodiscard]] collections::ObservableList<NodePtr>& getChildren() const { return control_.getChildren(); }
        /// Calls @p action whenever @p property changes, as long as the skin exists.
        template <typename Property>
        void registerChangeListener(Property& property, std::function<void()> action)
        {
            keep(property.subscribe([&property, action = std::move(action)] {
                (void)property.getValue();
                action();
            }));
        }
        /// Ends the subscription together with the skin.
        void keep(util::Subscription subscription) { subscriptions_.emplace_back(std::move(subscription)); }
        /// Whether mouse events end at the control instead of going on to its parents; true by default.
        void consumeMouseEvents(bool consume);

    private:
        friend class Control;
        Control& control_;
        util::ScopedSubscription consuming_;
        std::vector<util::ScopedSubscription> subscriptions_;
    };

    /// Base class of skins for a certain class of controls.
    template <typename C>
    class SkinBase : public Skin
    {
    public:
        [[nodiscard]] C& getSkinnable() const { return static_cast<C&>(control()); }

    protected:
        explicit SkinBase(C& control) : Skin(control) {}
    };
}
