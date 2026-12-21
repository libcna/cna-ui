// SPDX-License-Identifier: MIT
#include "CNAUI/scene/image/Image.hpp"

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
    Image::Image(const std::string& url) : url_(url)
    {
        std::string path = url;
        if (path.starts_with("file://"))
            path.erase(0, 7);
        else if (path.starts_with("file:"))
            path.erase(0, 5);
        std::ifstream file(path, std::ios::binary);
        if (!file)
        {
            error_ = "Cannot open '" + path + "'";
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
            error_ = std::string("Cannot decode image: ") + stbi_failure_reason();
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
        texture_ = std::make_shared<detail::TextureSource>(width, height, std::move(pixels));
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
