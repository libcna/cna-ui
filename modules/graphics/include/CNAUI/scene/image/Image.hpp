// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <span>
#include <string>
#include <vector>

#include "CNAUI/detail/render/DrawList.hpp"
#include "CNAUI/scene/paint/Color.hpp"

namespace cnaui::scene::image
{
    /// An immutable picture decoded from PNG, JPEG, BMP or GIF (first frame).
    ///
    /// Loading is synchronous. As in JavaFX a file that cannot be loaded does not throw: isError()
    /// is true, getException() tells why, and the image has no size and draws nothing.
    class Image
    {
    public:
        /// @param url a file path or a file: URL.
        explicit Image(const std::string& url);
        /// Decodes an image file held in memory.
        explicit Image(std::span<const unsigned char> fileContent);
        /// Creates an image from straight (not premultiplied) RGBA bytes, row by row.
        Image(int width, int height, std::span<const unsigned char> rgba);

        [[nodiscard]] double getWidth() const { return texture_ ? texture_->width() : 0; }
        [[nodiscard]] double getHeight() const { return texture_ ? texture_->height() : 0; }
        [[nodiscard]] bool isError() const { return texture_ == nullptr; }
        [[nodiscard]] const std::string& getException() const { return error_; }
        [[nodiscard]] const std::string& getUrl() const { return url_; }
        /// Color of one pixel (`getPixelReader().getColor(x, y)`).
        [[nodiscard]] paint::Color getColor(int x, int y) const;

        /// @internal
        [[nodiscard]] const detail::TexturePtr& texture() const { return texture_; }

    private:
        void decode(const unsigned char* data, std::size_t size);
        void assign(int width, int height, const unsigned char* rgba);
        std::string url_, error_;
        detail::TexturePtr texture_;
    };
}
