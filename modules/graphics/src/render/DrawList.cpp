// SPDX-License-Identifier: MIT
#include "CNAUI/detail/render/DrawList.hpp"

#include <algorithm>
#include <stdexcept>

namespace cnaui::detail
{
    TextureSource::TextureSource(int textureWidth, int textureHeight, std::vector<Pixel> texturePixels, bool smoothSampling, TextureWrap wrapMode)
        : width_(textureWidth), height_(textureHeight), smooth_(smoothSampling), wrap_(wrapMode), pixels_(std::move(texturePixels))
    {
        if (width_ <= 0 || height_ <= 0)
            throw std::invalid_argument("TextureSource: the size must be positive");
        pixels_.resize(static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_));
    }

    void TextureSource::write(int x, int y, int blockWidth, int blockHeight, const Pixel* source)
    {
        if (x < 0 || y < 0 || x + blockWidth > width_ || y + blockHeight > height_)
            throw std::out_of_range("TextureSource::write");
        for (int row = 0; row < blockHeight; ++row)
            std::copy_n(source + static_cast<std::ptrdiff_t>(row) * blockWidth, blockWidth,
                        pixels_.begin() + static_cast<std::ptrdiff_t>(y + row) * width_ + x);
        ++revision_;
    }

    void DrawList::clear()
    {
        vertices.clear();
        indices.clear();
        batches.clear();
    }

    DrawBatch& DrawList::batchFor(const TexturePtr& texture, std::size_t vertexCount, DrawMode mode)
    {
        constexpr std::size_t limit = 65535;
        if (batches.empty() || batches.back().texture != texture || batches.back().mode != mode || batches.back().vertexCount + vertexCount > limit)
            batches.push_back({texture, static_cast<std::uint32_t>(vertices.size()), 0, static_cast<std::uint32_t>(indices.size()), 0, mode});
        return batches.back();
    }

    void DrawList::addPolygon(const TexturePtr& texture, const Vertex* polygon, std::size_t count, DrawMode mode)
    {
        if (count < 3)
            return;
        auto& batch = batchFor(texture, count, mode);
        const auto base = batch.vertexCount;
        vertices.insert(vertices.end(), polygon, polygon + count);
        for (std::size_t i = 2; i < count; ++i)
        {
            indices.push_back(static_cast<std::uint16_t>(base));
            indices.push_back(static_cast<std::uint16_t>(base + i - 1));
            indices.push_back(static_cast<std::uint16_t>(base + i));
        }
        batch.vertexCount += static_cast<std::uint32_t>(count);
        batch.indexCount += static_cast<std::uint32_t>((count - 2) * 3);
    }
}
