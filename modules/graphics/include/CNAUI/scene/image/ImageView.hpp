// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/Node.hpp"
#include "CNAUI/scene/image/Image.hpp"

namespace cnaui::scene::image
{
    using ImagePtr = std::shared_ptr<Image>;

    /// Shows an image, or a part of it, at any size.
    class ImageView : public Node
    {
    protected:
        [[nodiscard]] bool inheritsNodeOrientation() const override { return false; }

    public:
        static constexpr bool SMOOTH_DEFAULT = true;
        ImageView();
        explicit ImageView(ImagePtr image) : ImageView() { setImage(std::move(image)); }
        explicit ImageView(const std::string& url) : ImageView(std::make_shared<image::Image>(url)) {}
        CNAUI_PROPERTY(ImagePtr, Image, image)
        CNAUI_PROPERTY(double, X, x)
        CNAUI_PROPERTY(double, Y, y)
        /// Size of the box to scale the image to; 0: its own size.
        CNAUI_PROPERTY(double, FitWidth, fitWidth)
        CNAUI_PROPERTY(double, FitHeight, fitHeight)
        CNAUI_BOOL_PROPERTY(PreserveRatio, preserveRatio)
        CNAUI_BOOL_PROPERTY(Smooth, smooth)
        /// The part of the image to show; empty: all of it.
        CNAUI_PROPERTY(geometry::Rectangle2D, Viewport, viewport)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "ImageView"; }

    protected:
        [[nodiscard]] Bounds computeLayoutBounds() const override;
        void paint(detail::Painter& painter) const override;
        [[nodiscard]] bool paintsOverlapping() const override { return false; }

    private:
        [[nodiscard]] Bounds source() const;
        css::StyleableProperty<ImagePtr> image_;
        css::OwnedProperty<double> x_, y_, fitWidth_, fitHeight_;
        css::OwnedProperty<bool> preserveRatio_, smooth_;
        css::OwnedProperty<geometry::Rectangle2D> viewport_;
    };
}
