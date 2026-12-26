// SPDX-License-Identifier: MIT
#include "CNAUI/detail/render/DrawList.hpp"

#include <atomic>

#include <cmath>
#include <utility>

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

    Matrix4 Matrix4::operator*(const Matrix4& inner) const
    {
        Matrix4 r;
        for (std::size_t row = 0; row < 4; ++row)
            for (std::size_t column = 0; column < 4; ++column)
            {
                double sum = 0;
                for (std::size_t k = 0; k < 4; ++k)
                    sum += m[row * 4 + k] * inner.m[k * 4 + column];
                r.m[row * 4 + column] = sum;
            }
        return r;
    }

    std::array<double, 4> Matrix4::transform(double x, double y, double z) const
    {
        std::array<double, 4> r{};
        for (std::size_t row = 0; row < 4; ++row)
            r[row] = m[row * 4] * x + m[row * 4 + 1] * y + m[row * 4 + 2] * z + m[row * 4 + 3];
        return r;
    }

    std::array<double, 4> Matrix4::transform(double x, double y, double z, double w) const
    {
        std::array<double, 4> r{};
        for (std::size_t row = 0; row < 4; ++row)
            r[row] = m[row * 4] * x + m[row * 4 + 1] * y + m[row * 4 + 2] * z + m[row * 4 + 3] * w;
        return r;
    }

    std::optional<Matrix4> Matrix4::inverse() const
    {
        // Gauss-Jordan elimination with the largest pivot of each column.
        std::array<double, 16> a = m;
        Matrix4 r;
        for (std::size_t column = 0; column < 4; ++column)
        {
            std::size_t pivot = column;
            for (std::size_t row = column + 1; row < 4; ++row)
                if (std::abs(a[row * 4 + column]) > std::abs(a[pivot * 4 + column]))
                    pivot = row;
            if (a[pivot * 4 + column] == 0)
                return std::nullopt;
            for (std::size_t k = 0; k < 4; ++k)
            {
                std::swap(a[column * 4 + k], a[pivot * 4 + k]);
                std::swap(r.m[column * 4 + k], r.m[pivot * 4 + k]);
            }
            const double scale = 1 / a[column * 4 + column];
            for (std::size_t k = 0; k < 4; ++k)
            {
                a[column * 4 + k] *= scale;
                r.m[column * 4 + k] *= scale;
            }
            for (std::size_t row = 0; row < 4; ++row)
                if (row != column)
                {
                    const double f = a[row * 4 + column];
                    for (std::size_t k = 0; k < 4; ++k)
                    {
                        a[row * 4 + k] -= f * a[column * 4 + k];
                        r.m[row * 4 + k] -= f * r.m[column * 4 + k];
                    }
                }
        }
        return r;
    }

    std::uint64_t nextMeshRevision()
    {
        static std::atomic<std::uint64_t> next{1};
        return next++;
    }

    void DrawList::clear()
    {
        vertices.clear();
        vertices3D.clear();
        indices.clear();
        batches.clear();
        views.clear();
        meshes.clear();
        pictures.clear();
    }

    DrawBatch& DrawList::batchFor(const TexturePtr& texture, std::size_t vertexCount, DrawMode mode)
    {
        constexpr std::size_t limit = 65535;
        if (batches.empty() || batches.back().texture != texture || batches.back().mode != mode || batches.back().vertexCount + vertexCount > limit)
            batches.push_back({texture, static_cast<std::uint32_t>(mode.view >= 0 ? vertices3D.size() : vertices.size()), 0, static_cast<std::uint32_t>(indices.size()), 0, mode});
        return batches.back();
    }

    namespace
    {
        template <typename Corner>
        void addFan(DrawList& list, std::vector<Corner>& into, const TexturePtr& texture, const Corner* polygon, std::size_t count, DrawMode mode)
        {
            if (count < 3)
                return;
            auto& batch = list.batchFor(texture, count, mode);
            const auto base = batch.vertexCount;
            into.insert(into.end(), polygon, polygon + count);
            for (std::size_t i = 2; i < count; ++i)
            {
                list.indices.push_back(static_cast<std::uint16_t>(base));
                list.indices.push_back(static_cast<std::uint16_t>(base + i - 1));
                list.indices.push_back(static_cast<std::uint16_t>(base + i));
            }
            batch.vertexCount += static_cast<std::uint32_t>(count);
            batch.indexCount += static_cast<std::uint32_t>((count - 2) * 3);
        }
    }

    void DrawList::addPolygon(const TexturePtr& texture, const Vertex3D* polygon, std::size_t count, DrawMode mode)
    {
        mode.lines = false;
        addFan(*this, vertices3D, texture, polygon, count, mode);
    }

    void DrawList::addLine(const TexturePtr& texture, const Vertex3D& from, const Vertex3D& to, DrawMode mode)
    {
        mode.lines = true;
        auto& batch = batchFor(texture, 2, mode);
        const auto base = batch.vertexCount;
        vertices3D.push_back(from);
        vertices3D.push_back(to);
        indices.push_back(static_cast<std::uint16_t>(base));
        indices.push_back(static_cast<std::uint16_t>(base + 1));
        batch.vertexCount += 2;
        batch.indexCount += 2;
    }

    void DrawList::addPolygon(const TexturePtr& texture, const Vertex* polygon, std::size_t count, DrawMode mode)
    {
        mode.view = -1;
        addFan(*this, vertices, texture, polygon, count, mode);
    }
}
