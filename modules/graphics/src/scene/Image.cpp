// SPDX-License-Identifier: MIT
#include "CNAUI/scene/image/Image.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>
#include <stdexcept>

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_ONLY_BMP
#define STBI_ONLY_GIF
#define STBI_NO_STDIO
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wshadow"
#endif
#include "stb_image.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace cnaui::scene::image
{
    Image::Image(const std::string& url, bool backgroundLoading) : url_(url), smooth_(false), backgroundLoading_(backgroundLoading) { load(); } // not smooth, as in JavaFX
    Image::Image(const std::string& url, double requestedWidth, double requestedHeight, bool preserveRatio, bool smooth, bool backgroundLoading)
        : url_(url), requestedWidth_(requestedWidth), requestedHeight_(requestedHeight), preserveRatio_(preserveRatio), smooth_(smooth), backgroundLoading_(backgroundLoading)
    {
        load();
    }

    void Image::setTexture(detail::TexturePtr texture)
    {
        texture_ = std::move(texture);
        width_.store(texture_->width());
        height_.store(texture_->height());
    }
    void Image::fail(const std::string& message)
    {
        exception_.store(message);
        error_.store(true);
    }

    void Image::load()
    {
        std::string path = url_;
        if (path.starts_with("file://"))
            path.erase(0, 7);
        else if (path.starts_with("file:"))
            path.erase(0, 5);
        std::ifstream file(path, std::ios::binary);
        if (!file)
        {
            fail("Cannot open '" + path + "'");
            return;
        }
        const std::vector<char> content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        decode(reinterpret_cast<const unsigned char*>(content.data()), content.size());
    }

    Image::Image(std::span<const unsigned char> fileContent) { decode(fileContent.data(), fileContent.size()); }

    Image::Image(int width, int height, std::span<const unsigned char> rgba)
    {
        if (width <= 0 || height <= 0 || rgba.size() != static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4)
            throw std::invalid_argument("Image: the pixel data does not match the size");
        assign(width, height, rgba.data());
    }

    void Image::decode(const unsigned char* data, std::size_t size)
    {
        int width = 0, height = 0, channels = 0;
        const std::unique_ptr<stbi_uc, void (*)(void*)> pixels(stbi_load_from_memory(data, static_cast<int>(size), &width, &height, &channels, 4), stbi_image_free);
        if (pixels)
            assign(width, height, pixels.get());
        else
            fail(std::string("Cannot decode image: ") + stbi_failure_reason());
    }

    namespace
    {
        std::vector<detail::Pixel> transposed(const std::vector<detail::Pixel>& pixels, int width, int height)
        {
            std::vector<detail::Pixel> result;
            result.reserve(pixels.size());
            for (int x = 0; x < width; ++x)
                for (int y = 0; y < height; ++y)
                    result.push_back(pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x)]);
            return result;
        }
        /// Changes the width. Smooth: each new pixel is the mean of the old ones around it, weighted by
        /// distance, over at least one old pixel to each side.
        std::vector<detail::Pixel> scaleRows(const std::vector<detail::Pixel>& pixels, int width, int height, int newWidth, bool smooth)
        {
            const double step = static_cast<double>(width) / newWidth, reach = std::max(1.0, step);
            std::vector<detail::Pixel> result(static_cast<std::size_t>(newWidth) * static_cast<std::size_t>(height));
            for (int x = 0; x < newWidth; ++x)
            {
                const double center = (x + 0.5) * step - 0.5;
                const int first = smooth ? static_cast<int>(std::ceil(center - reach)) : static_cast<int>(std::lround(center));
                const int last = smooth ? static_cast<int>(std::floor(center + reach)) : first;
                for (int y = 0; y < height; ++y)
                {
                    double sum[4] = {}, total = 0;
                    for (int from = first; from <= last; ++from)
                    {
                        const double weight = smooth ? 1 - std::abs(from - center) / reach : 1;
                        const auto p = pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(std::clamp(from, 0, width - 1))];
                        for (unsigned i = 0; i < 4; ++i)
                            sum[i] += weight * ((p >> (8 * i)) & 255U);
                        total += weight;
                    }
                    const auto mean = [&](int i) { return static_cast<std::uint32_t>(std::lround(sum[i] / total)); };
                    result[static_cast<std::size_t>(y) * static_cast<std::size_t>(newWidth) + static_cast<std::size_t>(x)] = detail::packPixel(mean(0), mean(1), mean(2), mean(3));
                }
            }
            return result;
        }
    }

    void Image::assign(int width, int height, const unsigned char* rgba)
    {
        std::vector<detail::Pixel> pixels(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
        for (std::size_t i = 0; i < pixels.size(); ++i)
        {
            const unsigned a = rgba[i * 4 + 3];
            const auto scaled = [&](std::size_t c) { return (rgba[i * 4 + c] * a + 127) / 255; };
            pixels[i] = detail::packPixel(scaled(0), scaled(1), scaled(2), a);
        }
        // As in JavaFX the wanted size counts in whole pixels, and less than half a pixel or a negative number is no wish.
        const double wantedWidth = std::floor(requestedWidth_ + 0.5), wantedHeight = std::floor(requestedHeight_ + 0.5);
        double w = wantedWidth > 0 ? wantedWidth : width, h = wantedHeight > 0 ? wantedHeight : height;
        if (preserveRatio_ && (wantedWidth > 0 || wantedHeight > 0))
        {
            const double byWidth = wantedWidth > 0 ? w / width : h / height, byHeight = wantedHeight > 0 ? h / height : byWidth;
            const double factor = std::min(byWidth, byHeight);
            w = width * factor;
            h = height * factor;
        }
        const int newWidth = std::max(1, static_cast<int>(std::lround(w))), newHeight = std::max(1, static_cast<int>(std::lround(h)));
        if (newWidth != width)
            pixels = scaleRows(pixels, width, height, newWidth, smooth_);
        if (newHeight != height)
        {
            pixels = transposed(scaleRows(transposed(pixels, newWidth, height), height, newWidth, newHeight, smooth_), newHeight, newWidth);
        }
        setTexture(std::make_shared<detail::TextureSource>(newWidth, newHeight, std::move(pixels)));
    }

    paint::Color Image::getColor(int x, int y) const
    {
        if (!texture_ || x < 0 || y < 0 || x >= texture_->width() || y >= texture_->height())
            throw std::out_of_range("Image::getColor");
        const auto p = texture_->pixels()[static_cast<std::size_t>(y) * static_cast<std::size_t>(texture_->width()) + static_cast<std::size_t>(x)];
        const double a = p >> 24;
        const auto straight = [&](unsigned shift) { return a == 0 ? 0.0 : std::min(1.0, ((p >> shift) & 255) / a); };
        return {straight(0), straight(8), straight(16), a / 255};
    }
}
