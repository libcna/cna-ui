// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/animation/Transition.hpp"
#include "CNAUI/scene/shape/Shape.hpp"

namespace cnaui::animation
{
    /// Changes the fill of a shape from one color to another.
    class FillTransition final : public Transition
    {
    public:
        using Color = scene::paint::Color;
        using ShapePtr = std::shared_ptr<scene::shape::Shape>;
        explicit FillTransition(util::Duration duration = util::Duration(400), ShapePtr shape = nullptr, std::optional<Color> fromValue = {}, std::optional<Color> toValue = {});
        FillTransition(util::Duration duration, const Color& fromValue, const Color& toValue) : FillTransition(duration, nullptr, fromValue, toValue) {}
        /// Without one, the node of the transition around this one is used.
        CNAUI_PROPERTY(ShapePtr, Shape, shape)
        CNAUI_PROPERTY(util::Duration, Duration, duration)
        /// Without a value it starts with the present fill, if that is a color.
        CNAUI_PROPERTY(std::optional<Color>, FromValue, fromValue)
        CNAUI_PROPERTY(std::optional<Color>, ToValue, toValue)

    protected:
        void prepare() override;
        void interpolate(double fraction) override;

    private:
        css::OwnedProperty<ShapePtr> shape_;
        css::OwnedProperty<util::Duration> duration_;
        css::OwnedProperty<std::optional<Color>> fromValue_, toValue_;
        ShapePtr target_;
        std::optional<Color> start_, end_;
    };
}
