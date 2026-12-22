// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/image/Image.hpp"
#include "CNAUI/scene/image/PixelBuffer.hpp"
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
        /// Shows the pixels of a buffer. @{
        explicit WritableImage(const std::shared_ptr<PixelBuffer<std::uint32_t>>& buffer);
        explicit WritableImage(const std::shared_ptr<PixelBuffer<unsigned char>>& buffer);
        /// @}
        /// Throws std::logic_error if the image shows a PixelBuffer.
        [[nodiscard]] std::shared_ptr<PixelWriter> getPixelWriter() const;

    private:
        template <typename T>
        void show(const std::shared_ptr<PixelBuffer<T>>& buffer);
        std::shared_ptr<detail::TextureSource> target_;
        std::shared_ptr<void> buffer_;
        util::ScopedSubscription bufferChanges_;
    };
}
