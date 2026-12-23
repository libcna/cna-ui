// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <vector>

#include "CNAUI/scene/control/Control.hpp"

namespace cnaui::detail
{
    class SkinWithParts;
}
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
        /// Called when the control has taken the skin and the previous one is gone.
        virtual void install() {}
        /// The control, as JavaFX skins return it.
        [[nodiscard]] NodePtr getNode() const { return control_.shared_from_this(); }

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

        /// @name Accessibility
        /// The control asks its skin for what it does not answer itself, and hands it the actions it does not do
        /// itself. A skin that knows parts the control does not, such as its own scroll bars, overrides these; an
        /// empty result means that the skin does not know the attribute. The skins of CNAUI need not: its controls
        /// answer for their parts.
        /// @{
        [[nodiscard]] virtual std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {});
        virtual void executeAccessibleAction(AccessibleAction action, const std::vector<std::any>& parameters = {});
        /// @}

    protected:
        /// Removes the nodes of the skin before.
        explicit Skin(Control& control);
        [[nodiscard]] Control& control() const { return control_; }
        /// The nodes inside the control.
        [[nodiscard]] collections::ObservableList<NodePtr>& getChildren() const { return control_.getChildren(); }
        /// Calls @p action whenever @p property changes, as long as the skin exists.
        template <typename Property>
        void registerChangeListener(Property& property, std::function<void()> action)
        {
            watched_.push_back({&property, Watch::Change, property.subscribe([&property, action = std::move(action)] {
                                    (void)property.getValue();
                                    action();
                                })});
        }
        void registerInvalidationListener(beans::Observable& observable, std::function<void()> action)
        {
            watched_.push_back({&observable, Watch::Invalidation, observable.subscribe(std::move(action))});
        }
        template <typename T, typename F>
        void registerListChangeListener(collections::ObservableList<T>& list, F action)
        {
            watched_.push_back({&list, Watch::ListChange, list.addListener(std::move(action))});
        }
        /// Ends what was registered for an object. @{
        void unregisterChangeListeners(const auto& property) { unregister(&property, Watch::Change); }
        void unregisterInvalidationListeners(const auto& observable) { unregister(&observable, Watch::Invalidation); }
        void unregisterListChangeListeners(const auto& list) { unregister(&list, Watch::ListChange); }
        /// @}
        void pseudoClassStateChanged(css::PseudoClass pseudoClass, bool active) { control_.pseudoClassStateChanged(pseudoClass, active); }

        /// @name As in Region, for the control
        /// @{
        [[nodiscard]] double snapSizeX(double value) const { return control_.snapSizeX(value); }
        [[nodiscard]] double snapSizeY(double value) const { return control_.snapSizeY(value); }
        [[nodiscard]] double snapSpaceX(double value) const { return control_.snapSpaceX(value); }
        [[nodiscard]] double snapSpaceY(double value) const { return control_.snapSpaceY(value); }
        [[nodiscard]] double snapPositionX(double value) const { return control_.snapPositionX(value); }
        [[nodiscard]] double snapPositionY(double value) const { return control_.snapPositionY(value); }
        [[nodiscard]] double snappedTopInset() const { return control_.snappedTopInset(); }
        [[nodiscard]] double snappedRightInset() const { return control_.snappedRightInset(); }
        [[nodiscard]] double snappedBottomInset() const { return control_.snappedBottomInset(); }
        [[nodiscard]] double snappedLeftInset() const { return control_.snappedLeftInset(); }
        void layoutInArea(Node& child, double x, double y, double width, double height, double baseline, geometry::HPos hpos, geometry::VPos vpos) const
        {
            layout::Region::layoutInArea(child, x, y, width, height, baseline, {}, true, true, hpos, vpos, control_.isSnapToPixel());
        }
        void layoutInArea(Node& child, double x, double y, double width, double height, double baseline, const geometry::Insets& margin, geometry::HPos hpos, geometry::VPos vpos) const
        {
            layoutInArea(child, x, y, width, height, baseline, margin, true, true, hpos, vpos);
        }
        void layoutInArea(Node& child, double x, double y, double width, double height, double baseline, const geometry::Insets& margin, bool fillWidth, bool fillHeight, geometry::HPos hpos,
                          geometry::VPos vpos) const
        {
            layout::Region::layoutInArea(child, x, y, width, height, baseline, margin, fillWidth, fillHeight, hpos, vpos, control_.isSnapToPixel());
        }
        void positionInArea(Node& child, double x, double y, double width, double height, double baseline, geometry::HPos hpos, geometry::VPos vpos) const
        {
            layout::Region::positionInArea(child, x, y, width, height, baseline, {}, hpos, vpos, control_.isSnapToPixel());
        }
        void positionInArea(Node& child, double x, double y, double width, double height, double baseline, const geometry::Insets& margin, geometry::HPos hpos, geometry::VPos vpos) const
        {
            layout::Region::positionInArea(child, x, y, width, height, baseline, margin, hpos, vpos, control_.isSnapToPixel());
        }
        /// @}
        /// Ends the subscription together with the skin.
        void keep(util::Subscription subscription) { subscriptions_.emplace_back(std::move(subscription)); }
        /// Whether mouse events end at the control instead of going on to its parents; true by default.
        void consumeMouseEvents(bool consume);

    private:
        friend class Control;
        friend class cnaui::detail::SkinWithParts;
        Control& control_;
        enum class Watch { Change, Invalidation, ListChange };
        struct Watched
        {
            const void* object;
            Watch kind;
            util::ScopedSubscription subscription;
        };
        void unregister(const void* object, Watch kind)
        {
            std::erase_if(watched_, [&](const Watched& w) { return w.object == object && w.kind == kind; });
        }
        util::ScopedSubscription consuming_;
        std::vector<Watched> watched_;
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
