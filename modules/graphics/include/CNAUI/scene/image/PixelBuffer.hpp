// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <type_traits>

#include "CNAUI/detail/ListenerList.hpp"
#include "CNAUI/geometry/Rectangle2D.hpp"
#include "CNAUI/scene/image/WritablePixelFormat.hpp"
#include "CNAUI/util/Subscription.hpp"

namespace cnaui::scene::image
{
    /// Pixels in memory of the application that images show; see the constructor of WritableImage. The memory must
    /// live as long as the buffer is used. @p T is std::uint32_t for INT_ARGB_PRE or unsigned char for BYTE_BGRA_PRE.
    template <typename T>
    class PixelBuffer
    {
        static_assert(std::is_same_v<T, std::uint32_t> || std::is_same_v<T, unsigned char>);

    public:
        PixelBuffer(int width, int height, std::span<T> buffer, const PixelFormat& format) : width_(width), height_(height), buffer_(buffer), format_(format)
        {
            constexpr bool bytes = std::is_same_v<T, unsigned char>;
            if (width <= 0 || height <= 0)
                throw std::invalid_argument("PixelBuffer dimensions must be positive (w,h > 0)");
            if (format.getType() != (bytes ? PixelFormat::Type::BYTE_BGRA_PRE : PixelFormat::Type::INT_ARGB_PRE))
                throw std::invalid_argument("Unsupported PixelFormat");
            if (buffer.size() < static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * (bytes ? 4 : 1))
                throw std::invalid_argument("Insufficient memory allocated for the buffer");
        }
        PixelBuffer(const PixelBuffer&) = delete;
        PixelBuffer& operator=(const PixelBuffer&) = delete;

        [[nodiscard]] std::span<T> getBuffer() const { return buffer_; }
        [[nodiscard]] int getWidth() const { return width_; }
        [[nodiscard]] int getHeight() const { return height_; }
        [[nodiscard]] const PixelFormat& getPixelFormat() const { return format_; }

        /// Calls @p callback on the UI thread to change the pixels. It returns the area that it changed, or std::nullopt
        /// for all of it; the images show it from the next frame on.
        void updateBuffer(const std::function<std::optional<geometry::Rectangle2D>(PixelBuffer&)>& callback)
        {
            const auto area = callback(*this).value_or(geometry::Rectangle2D(0, 0, width_, height_));
            changed_.fire(area);
        }
        /// @internal
        [[nodiscard]] util::Subscription onChanged(std::function<void(const geometry::Rectangle2D&)> action) { return changed_.add(std::move(action)); }

    private:
        int width_, height_;
        std::span<T> buffer_;
        PixelFormat format_;
        detail::ListenerList<const geometry::Rectangle2D&> changed_;
    };
}
