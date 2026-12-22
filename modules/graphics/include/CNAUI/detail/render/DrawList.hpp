// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "CNAUI/geometry/Bounds.hpp"
#include "CNAUI/scene/effect/BlendMode.hpp"

namespace cnaui::detail
{
    /// Premultiplied RGBA, red in the lowest byte: the memory layout of CNA's SurfaceFormat::Color.
    using Pixel = std::uint32_t;

    [[nodiscard]] constexpr Pixel packPixel(std::uint32_t r, std::uint32_t g, std::uint32_t b, std::uint32_t a)
    {
        return r | (g << 8) | (b << 16) | (a << 24);
    }

    enum class TextureWrap { Clamp, Repeat, Mirror };

    /// An image the backend can draw from. The pixels live here; a backend keeps its own copy per
    /// source and refreshes it when the revision moves on, so that nothing is lost with a graphics
    /// device. A backend must not extend the lifetime of a source.
    class TextureSource
    {
    public:
        TextureSource(int textureWidth, int textureHeight, std::vector<Pixel> texturePixels = {}, bool smoothSampling = true,
                      TextureWrap wrapMode = TextureWrap::Clamp);

        [[nodiscard]] int width() const { return width_; }
        [[nodiscard]] int height() const { return height_; }
        [[nodiscard]] bool smooth() const { return smooth_; }
        [[nodiscard]] TextureWrap wrap() const { return wrap_; }
        [[nodiscard]] const std::vector<Pixel>& pixels() const { return pixels_; }
        [[nodiscard]] std::uint64_t revision() const { return revision_; }

        /// Whether pixels are only added to unused places, so that a drawn part never changes.
        [[nodiscard]] bool appendOnly() const { return appendOnly_; }
        void setAppendOnly() { appendOnly_ = true; }

        /// Copies a tightly packed block of pixels to (x, y).
        void write(int x, int y, int blockWidth, int blockHeight, const Pixel* source);

    private:
        int width_, height_;
        bool smooth_, appendOnly_ = false;
        TextureWrap wrap_;
        std::vector<Pixel> pixels_;
        std::uint64_t revision_ = 1;
    };
    using TexturePtr = std::shared_ptr<const TextureSource>;

    struct Vertex
    {
        float x, y; ///< device pixels; (0, 0) is the top left corner of the target
        float u, v;
        Pixel color; ///< multiplied with the texel
    };

    using scene::effect::BlendMode;

    /// Whether a graphics device can blend like this over an opaque image. Everything else is done by the processor.
    [[nodiscard]] constexpr bool isSimpleBlend(BlendMode mode)
    {
        return mode == BlendMode::SRC_OVER || mode == BlendMode::ADD || mode == BlendMode::MULTIPLY || mode == BlendMode::SCREEN;
    }

    /// How triangles are drawn, besides their texture.
    struct DrawMode
    {
        BlendMode blend = BlendMode::SRC_OVER;
        bool smooth = true; ///< false: the nearest texel, whatever the texture says
        friend bool operator==(const DrawMode&, const DrawMode&) = default;
    };

    /// Triangles that share one texture and mode. Indices are relative to firstVertex.
    struct DrawBatch
    {
        TexturePtr texture;
        std::uint32_t firstVertex = 0;
        std::uint32_t vertexCount = 0;
        std::uint32_t firstIndex = 0;
        std::uint32_t indexCount = 0;
        DrawMode mode;
    };

    /// Everything a backend needs to draw one scene: painter's order, premultiplied
    /// colors, clipping already applied. Lists for a graphics device have only the blend modes of isSimpleBlend(). This is the whole contract between CNAUI and a renderer.
    struct DrawList
    {
        std::vector<Vertex> vertices;
        std::vector<std::uint16_t> indices;
        std::vector<DrawBatch> batches;

        void clear();
        /// The batch to append @p vertexCount vertices to; starts a new one when needed.
        DrawBatch& batchFor(const TexturePtr& texture, std::size_t vertexCount, DrawMode mode = {});
        /// Appends a convex polygon as a triangle fan.
        void addPolygon(const TexturePtr& texture, const Vertex* polygon, std::size_t count, DrawMode mode = {});
    };
}
