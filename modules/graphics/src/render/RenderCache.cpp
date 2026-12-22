// SPDX-License-Identifier: MIT
#include <algorithm>
#include <cmath>

#include "CNAUI/detail/render/Painter.hpp"

namespace cnaui::detail
{
    namespace
    {
        constexpr int pageSize = 1024;
        constexpr int largestShared = 300;
        constexpr std::size_t pageLimit = 4;
        constexpr std::uint64_t keptFrames = 4;
    }

    RenderCache& RenderCache::instance()
    {
        static RenderCache cache;
        return cache;
    }

    void RenderCache::beginFrame()
    {
        ++frame_;
        if (pages_.size() > pageLimit)
        {
            pages_.clear();
            glyphs_.clear();
            usedFaces_.clear();
            regions_.clear();
            white_ = {};
        }
        // Large images have their own texture and are dropped when they fall out of use.
        std::erase_if(regions_, [this](const auto& item) {
            const auto& [region, lastFrame] = item.second;
            return lastFrame + keptFrames < frame_ && region.texture && !region.shared;
        });
    }

    TextureRegion RenderCache::white()
    {
        if (!white_.texture)
        {
            white_ = store(3, 3, std::vector<Pixel>(9, 0xFFFFFFFF));
            const float u = (white_.u0 + white_.u1) / 2, v = (white_.v0 + white_.v1) / 2;
            white_.u0 = white_.u1 = u;
            white_.v0 = white_.v1 = v;
        }
        return white_;
    }

    TextureRegion RenderCache::store(int width, int height, const std::vector<Pixel>& pixels)
    {
        TextureRegion region;
        region.width = width;
        region.height = height;
        if (width <= 0 || height <= 0)
            return region;
        if (width > largestShared || height > largestShared)
        {
            region.texture = std::make_shared<TextureSource>(width, height, pixels);
            region.u1 = region.v1 = 1;
            return region;
        }
        constexpr int gap = 1; // keeps bilinear sampling from reaching a neighbour
        const auto fits = [&](Page& page) {
            if (page.x + width + gap > pageSize)
            {
                page.y += page.rowHeight + gap;
                page.x = page.rowHeight = 0;
            }
            return page.y + height + gap <= pageSize;
        };
        if (pages_.empty() || !fits(pages_.back()))
        {
            pages_.push_back({std::make_shared<TextureSource>(pageSize, pageSize)});
            pages_.back().texture->setAppendOnly();
        }
        Page& page = pages_.back();
        page.texture->write(page.x, page.y, width, height, pixels.data());
        region.texture = page.texture;
        region.shared = true;
        region.u0 = static_cast<float>(page.x) / pageSize;
        region.v0 = static_cast<float>(page.y) / pageSize;
        region.u1 = static_cast<float>(page.x + width) / pageSize;
        region.v1 = static_cast<float>(page.y + height) / pageSize;
        page.x += width + gap;
        page.rowHeight = std::max(page.rowHeight, height);
        return region;
    }

    TextureRegion RenderCache::glyph(const std::shared_ptr<FontFace>& face, std::uint32_t glyph, double pixelSize, int subpixel)
    {
        const GlyphKey key{face.get(), glyph, static_cast<int>(std::lround(pixelSize * 64)), subpixel};
        if (const auto it = glyphs_.find(key); it != glyphs_.end())
            return it->second;
        if (std::ranges::find(usedFaces_, face) == usedFaces_.end())
            usedFaces_.push_back(face);
        const GlyphBitmap bitmap = face->rasterize(glyph, pixelSize, subpixel);
        std::vector<Pixel> pixels;
        pixels.reserve(bitmap.coverage.size());
        for (const std::uint32_t c : bitmap.coverage)
            pixels.push_back(packPixel(c, c, c, c));
        TextureRegion region = store(bitmap.width, bitmap.height, pixels);
        region.offsetX = bitmap.left;
        region.offsetY = bitmap.top;
        glyphs_.emplace(key, region);
        return region;
    }
}
