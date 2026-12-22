// SPDX-License-Identifier: MIT
#pragma once

#include <vector>

#include "CNAUI/geometry/Dimension2D.hpp"
#include "CNAUI/scene/Cursor.hpp"
#include "CNAUI/scene/image/Image.hpp"

namespace cnaui::scene
{
    struct Cursor::Picture
    {
        beans::property::ReadOnlyWrapper<std::shared_ptr<image::Image>> image{nullptr, "image"};
        beans::property::ReadOnlyWrapper<double> hotspotX{nullptr, "hotspotX", 0.0}, hotspotY{nullptr, "hotspotY", 0.0};
    };

    /// A mouse pointer that looks like an image. Without an image it is the default pointer.
    class ImageCursor : public Cursor
    {
    public:
        using ImagePtr = std::shared_ptr<image::Image>;
        ImageCursor() : ImageCursor(nullptr) {}
        /// The hotspot, the pixel that points at something, is moved into the image.
        explicit ImageCursor(ImagePtr image, double hotspotX = 0, double hotspotY = 0);

        [[nodiscard]] const beans::property::ReadOnlyProperty<ImagePtr>& imageProperty() const { return picture()->image; }
        [[nodiscard]] const ImagePtr& getImage() const { return picture()->image.getValue(); }
        [[nodiscard]] const beans::property::ReadOnlyProperty<double>& hotspotXProperty() const { return picture()->hotspotX; }
        [[nodiscard]] double getHotspotX() const { return picture()->hotspotX.getValue(); }
        [[nodiscard]] const beans::property::ReadOnlyProperty<double>& hotspotYProperty() const { return picture()->hotspotY; }
        [[nodiscard]] double getHotspotY() const { return picture()->hotspotY.getValue(); }

        /// Every size is possible, so it is the preferred one.
        [[nodiscard]] static geometry::Dimension2D getBestSize(double preferredWidth, double preferredHeight) { return {preferredWidth, preferredHeight}; }
        [[nodiscard]] static int getMaximumColors() { return 1 << 24; }
        /// The first of the images, as they all can be shown as they are.
        [[nodiscard]] static ImageCursor chooseBestCursor(const std::vector<ImagePtr>& images, double hotspotX, double hotspotY)
        {
            return images.empty() ? ImageCursor() : ImageCursor(images.front(), hotspotX, hotspotY);
        }
    };
}
