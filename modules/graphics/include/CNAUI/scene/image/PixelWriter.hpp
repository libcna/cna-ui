// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/image/PixelReader.hpp"

namespace cnaui::scene::image
{
    /// Changes the pixels of a WritableImage. What shows the image is painted again.
    class PixelWriter
    {
    public:
        explicit PixelWriter(std::shared_ptr<detail::TextureSource> target) : target_(std::move(target)) {}
        [[nodiscard]] const PixelFormat& getPixelFormat() const { return PixelFormat::getByteBgraPreInstance(); }
        void setArgb(int x, int y, std::uint32_t argb);
        void setColor(int x, int y, const paint::Color& color);
        void setPixels(int x, int y, int width, int height, const PixelFormat& format, std::span<const std::uint32_t> buffer, int offset, int scanlineStride);
        void setPixels(int x, int y, int width, int height, const PixelFormat& format, std::span<const unsigned char> buffer, int offset, int scanlineStride);
        void setPixels(int x, int y, int width, int height, const PixelReader& reader, int sourceX, int sourceY);

    private:
        void write(int x, int y, int width, int height, const detail::Pixel* pixels);
        std::shared_ptr<detail::TextureSource> target_;
    };
}
