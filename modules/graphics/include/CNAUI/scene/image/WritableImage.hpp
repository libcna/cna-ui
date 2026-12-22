// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/image/Image.hpp"
#include "CNAUI/scene/image/PixelWriter.hpp"

namespace cnaui::scene::image
{
    /// An image made of pixels set by the application, or of a snapshot.
    class WritableImage : public Image
    {
    public:
        /// Transparent at first.
        WritableImage(int width, int height);
        WritableImage(const PixelReader& reader, int width, int height) : WritableImage(reader, 0, 0, width, height) {}
        WritableImage(const PixelReader& reader, int x, int y, int width, int height);
        [[nodiscard]] std::shared_ptr<PixelWriter> getPixelWriter() const { return std::make_shared<PixelWriter>(target_); }

    private:
        std::shared_ptr<detail::TextureSource> target_;
    };
}
