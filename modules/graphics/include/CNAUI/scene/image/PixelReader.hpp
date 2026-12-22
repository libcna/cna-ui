// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <span>

#include "CNAUI/detail/render/DrawList.hpp"
#include "CNAUI/scene/image/PixelFormat.hpp"
#include "CNAUI/scene/paint/Color.hpp"

namespace cnaui::scene::image
{
    /// Reads the pixels of an image; see Image::getPixelReader(). Places outside the image throw
    /// std::out_of_range.
    class PixelReader
    {
    public:
        explicit PixelReader(detail::TexturePtr source) : source_(std::move(source)) {}
        [[nodiscard]] const PixelFormat& getPixelFormat() const { return PixelFormat::getByteBgraPreInstance(); }
        [[nodiscard]] std::uint32_t getArgb(int x, int y) const;
        [[nodiscard]] paint::Color getColor(int x, int y) const;
        /// Copies a block. @p scanlineStride is the distance between rows in elements of @p buffer.
        void getPixels(int x, int y, int width, int height, const PixelFormat& format, std::span<std::uint32_t> buffer, int offset, int scanlineStride) const;
        void getPixels(int x, int y, int width, int height, const PixelFormat& format, std::span<unsigned char> buffer, int offset, int scanlineStride) const;
        /// From the beginning of the buffer, as with a java.nio buffer. @{
        void getPixels(int x, int y, int width, int height, const PixelFormat& format, std::span<std::uint32_t> buffer, int scanlineStride) const { getPixels(x, y, width, height, format, buffer, 0, scanlineStride); }
        void getPixels(int x, int y, int width, int height, const PixelFormat& format, std::span<unsigned char> buffer, int scanlineStride) const { getPixels(x, y, width, height, format, buffer, 0, scanlineStride); }
        /// @}

        /// @internal
        [[nodiscard]] const detail::TexturePtr& source() const { return source_; }

    private:
        detail::TexturePtr source_;
    };
}
