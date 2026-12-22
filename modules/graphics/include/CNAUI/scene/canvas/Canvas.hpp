// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/canvas/GraphicsContext.hpp"

namespace cnaui::scene::canvas
{
    /// An area that a program paints on with immediate drawing commands.
    class Canvas : public Node
    {
    public:
        explicit Canvas(double width = 0, double height = 0);
        CNAUI_PROPERTY(double, Width, width)
        CNAUI_PROPERTY(double, Height, height)
        [[nodiscard]] GraphicsContext& getGraphicsContext2D() { return context_; }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Canvas"; }

    protected:
        [[nodiscard]] bool inheritsNodeOrientation() const override { return false; }
        [[nodiscard]] Bounds computeLayoutBounds() const override { return {0, 0, getWidth(), getHeight()}; }
        void paint(detail::Painter& painter) const override;

    private:
        friend class GraphicsContext;
        css::OwnedProperty<double> width_, height_;
        GraphicsContext context_;
    };
}
