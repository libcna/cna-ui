// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <span>
#include <string>
#include <vector>

#include "CNAUI/detail/render/DrawList.hpp"
#include "CNAUI/css/StyleableProperty.hpp"
#include "CNAUI/detail/PropertyMacros.hpp"
#include "CNAUI/scene/image/PixelReader.hpp"
#include "CNAUI/scene/paint/Color.hpp"

namespace cnaui::scene::image
{
    /// An immutable picture decoded from PNG, JPEG, BMP or GIF (first frame).
    ///
    /// Loading is synchronous, also when the background is asked for. As in JavaFX a file that cannot be loaded does not throw: isError()
    /// is true, getException() tells why, and the image has no size and draws nothing.
    class Image
    {
    public:
        /// @param url a file path or a file: URL.
        explicit Image(const std::string& url, bool backgroundLoading = false);
        /// Scales the image while loading. A size of 0 stands for that of the file; with
        /// @p preserveRatio the image fits into the size.
        Image(const std::string& url, double requestedWidth, double requestedHeight, bool preserveRatio, bool smooth, bool backgroundLoading = false);
        virtual ~Image() = default;
        Image(const Image&) = delete;
        Image& operator=(const Image&) = delete;
        /// Decodes an image file held in memory.
        explicit Image(std::span<const unsigned char> fileContent);
        /// Creates an image from straight (not premultiplied) RGBA bytes, row by row.
        Image(int width, int height, std::span<const unsigned char> rgba);

        CNAUI_READ_ONLY_PROPERTY(double, Width, width)
        CNAUI_READ_ONLY_PROPERTY(double, Height, height)
        CNAUI_READ_ONLY_BOOL_PROPERTY(Error, error)
        /// Why the image could not be loaded.
        CNAUI_READ_ONLY_PROPERTY(std::string, Exception, exception)
        CNAUI_READ_ONLY_PROPERTY(double, Progress, progress)
        [[nodiscard]] double getRequestedWidth() const { return requestedWidth_; }
        [[nodiscard]] double getRequestedHeight() const { return requestedHeight_; }
        [[nodiscard]] bool isPreserveRatio() const { return preserveRatio_; }
        [[nodiscard]] bool isSmooth() const { return smooth_; }
        [[nodiscard]] bool isBackgroundLoading() const { return backgroundLoading_; }
        /// Stops loading in the background; there is nothing to stop.
        void cancel() {}
        /// nullptr if the image could not be loaded.
        [[nodiscard]] std::shared_ptr<PixelReader> getPixelReader() const { return texture_ ? std::make_shared<PixelReader>(texture_) : nullptr; }
        [[nodiscard]] const std::string& getUrl() const { return url_; }
        /// Color of one pixel (`getPixelReader().getColor(x, y)`).
        [[nodiscard]] paint::Color getColor(int x, int y) const;

        /// @internal
        [[nodiscard]] const detail::TexturePtr& texture() const { return texture_; }

    protected:
        Image() = default;
        void setTexture(detail::TexturePtr texture);

    private:
        void load();
        void fail(const std::string& message);
        void decode(const unsigned char* data, std::size_t size);
        void assign(int width, int height, const unsigned char* rgba);
        std::string url_;
        double requestedWidth_ = 0, requestedHeight_ = 0;
        bool preserveRatio_ = false, smooth_ = true, backgroundLoading_ = false;
        css::StoredProperty<double> width_{this, "width", 0.0}, height_{this, "height", 0.0}, progress_{this, "progress", 1.0};
        css::StoredProperty<bool> error_{this, "error", false};
        css::StoredProperty<std::string> exception_{this, "exception", std::string()};
        detail::TexturePtr texture_;
    };
}
