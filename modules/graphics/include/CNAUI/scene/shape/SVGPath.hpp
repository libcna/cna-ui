// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/shape/Shape.hpp"

namespace cnaui::scene::shape
{
    /// A figure given as SVG path data.
    class SVGPath : public Shape
    {
    public:
        SVGPath() {}
        CNAUI_PROPERTY(std::string, Content, content)
        CNAUI_PROPERTY(shape::FillRule, FillRule, fillRule)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "SVGPath"; }

    protected:
        [[nodiscard]] detail::Path2D outline() const override;
        [[nodiscard]] shape::FillRule fillRule() const override { return getFillRule(); }

    private:
        css::OwnedProperty<std::string> content_{this, "content", "", [this] { shapeChanged(); }};
        css::OwnedProperty<shape::FillRule> fillRule_{this, "fillRule", FillRule::NON_ZERO, [this] { shapeChanged(); }};
    };
}
