// SPDX-License-Identifier: MIT
#include "CNAUI/scene/shape/TriangleMesh.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <unordered_map>

namespace cnaui::scene::shape
{
    TriangleMesh::TriangleMesh(VertexFormat format) : vertexFormat_(this, "vertexFormat", format, [this] { changed(); })
    {
        for (collections::ObservableArray<float>* array : {&points_, &normals_, &texCoords_})
            subscriptions_.push_back(array->subscribe([this] { changed(); }));
        for (collections::ObservableArray<int>* array : {static_cast<collections::ObservableArray<int>*>(&faces_), &faceSmoothingGroups_})
            subscriptions_.push_back(array->subscribe([this] { changed(); }));
    }

    void TriangleMesh::changed()
    {
        dirty_ = true;
        fireInvalidation();
    }

    geometry::Bounds TriangleMesh::bounds() const
    {
        const auto points = points_.asSpan();
        if (points.size() < 3)
            return {};
        std::array<double, 3> least{}, most{};
        least.fill(std::numeric_limits<double>::infinity());
        most.fill(-std::numeric_limits<double>::infinity());
        for (std::size_t i = 0; i + 2 < points.size(); i += 3)
            for (std::size_t k = 0; k < 3; ++k)
            {
                least[k] = std::min(least[k], static_cast<double>(points[i + k]));
                most[k] = std::max(most[k], static_cast<double>(points[i + k]));
            }
        return geometry::Bounds::ofCorners(least[0], least[1], least[2], most[0], most[1], most[2]);
    }

    namespace
    {
        struct Vec
        {
            double x = 0, y = 0, z = 0;
            Vec operator-(const Vec& o) const { return {x - o.x, y - o.y, z - o.z}; }
            Vec operator+(const Vec& o) const { return {x + o.x, y + o.y, z + o.z}; }
            [[nodiscard]] Vec cross(const Vec& o) const { return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x}; }
            [[nodiscard]] double dot(const Vec& o) const { return x * o.x + y * o.y + z * o.z; }
            [[nodiscard]] Vec unit() const
            {
                const double length = std::hypot(x, y, z);
                return length > 0 ? Vec{x / length, y / length, z / length} : Vec{};
            }
        };
    }

    const detail::MeshGeometry& TriangleMesh::geometry() const
    {
        if (!dirty_)
            return geometry_;
        dirty_ = false;
        geometry_ = {};
        geometry_.revision = detail::nextMeshRevision();
        const VertexFormat format = getVertexFormat();
        const int corner = format.getVertexIndexSize(), faceSize = 3 * corner;
        const auto points = points_.asSpan(), normals = normals_.asSpan(), texCoords = texCoords_.asSpan();
        const auto faces = faces_.asSpan(), groups = faceSmoothingGroups_.asSpan();
        const auto pointCount = static_cast<long long>(points.size() / 3), normalCount = static_cast<long long>(normals.size() / 3),
                   texCoordCount = static_cast<long long>(texCoords.size() / 2);
        struct Face
        {
            std::array<int, 3> point, normal, texCoord;
            Vec weighted; // (b - a) × (c - a): its length is twice the area
            int group;
            int index; // in the faces of the mesh
        };
        std::vector<Face> valid;
        const std::size_t faceCount = faces.size() / static_cast<std::size_t>(faceSize);
        const bool grouped = !groups.empty() && groups.size() == faceCount;
        const auto pointAt = [&](int i) { return Vec{points[static_cast<std::size_t>(i) * 3], points[static_cast<std::size_t>(i) * 3 + 1], points[static_cast<std::size_t>(i) * 3 + 2]}; };
        for (std::size_t f = 0; f < faceCount; ++f)
        {
            Face face{};
            bool ok = true;
            for (int c = 0; c < 3; ++c)
            {
                const std::size_t at = f * static_cast<std::size_t>(faceSize) + static_cast<std::size_t>(c * corner);
                face.point[static_cast<std::size_t>(c)] = faces[at + static_cast<std::size_t>(format.getPointIndexOffset())];
                face.texCoord[static_cast<std::size_t>(c)] = faces[at + static_cast<std::size_t>(format.getTexCoordIndexOffset())];
                face.normal[static_cast<std::size_t>(c)] = format.getNormalIndexOffset() >= 0 ? faces[at + static_cast<std::size_t>(format.getNormalIndexOffset())] : -1;
                ok = ok && face.point[static_cast<std::size_t>(c)] >= 0 && face.point[static_cast<std::size_t>(c)] < pointCount && face.texCoord[static_cast<std::size_t>(c)] >= 0 &&
                     face.texCoord[static_cast<std::size_t>(c)] < texCoordCount &&
                     (format.getNormalIndexOffset() < 0 || (face.normal[static_cast<std::size_t>(c)] >= 0 && face.normal[static_cast<std::size_t>(c)] < normalCount));
            }
            if (!ok)
                continue;
            const Vec a = pointAt(face.point[0]), b = pointAt(face.point[1]), c = pointAt(face.point[2]);
            face.weighted = (b - a).cross(c - a);
            face.group = grouped ? groups[f] : -1; // -1: smooth with every face
            face.index = static_cast<int>(f);
            valid.push_back(face);
        }
        // The faces at each point, for smoothing.
        std::unordered_map<int, std::vector<std::size_t>> atPoint;
        if (format.getNormalIndexOffset() < 0)
            for (std::size_t f = 0; f < valid.size(); ++f)
                for (const int p : valid[f].point)
                    atPoint[p].push_back(f);
        for (std::size_t f = 0; f < valid.size(); ++f)
        {
            const Face& face = valid[f];
            geometry_.faceOf.push_back(face.index);
            for (std::size_t c = 0; c < 3; ++c)
            {
                Vec normal;
                if (format.getNormalIndexOffset() >= 0)
                {
                    const auto n = static_cast<std::size_t>(face.normal[c]) * 3;
                    normal = Vec{normals[n], normals[n + 1], normals[n + 2]}.unit();
                }
                else
                {
                    // A face turned the other way, as the back of a two-sided face over the same points, is not
                    // smoothed with (tools/javafx-probes/TwoSidedLab and the book's Tetrahedron).
                    const Vec facing = face.weighted.unit();
                    for (const std::size_t other : atPoint[face.point[c]])
                    {
                        const int g = valid[other].group;
                        const bool together = (face.group == -1 && g == -1) || (face.group != -1 && g != -1 && (face.group & g) != 0);
                        if (other == f || (together && valid[other].weighted.unit().dot(facing) > -0.99))
                            normal = normal + valid[other].weighted;
                    }
                    normal = normal.unit();
                    if (normal.x == 0 && normal.y == 0 && normal.z == 0)
                        normal = face.weighted.unit();
                }
                const Vec p = pointAt(face.point[c]);
                const auto t = static_cast<std::size_t>(face.texCoord[c]) * 2;
                geometry_.vertices.push_back({static_cast<float>(p.x), static_cast<float>(p.y), static_cast<float>(p.z), static_cast<float>(normal.x), static_cast<float>(normal.y),
                                              static_cast<float>(normal.z), texCoords[t], texCoords[t + 1]});
                geometry_.triangles.push_back(static_cast<std::uint32_t>(geometry_.vertices.size() - 1));
            }
        }
        return geometry_;
    }
}
