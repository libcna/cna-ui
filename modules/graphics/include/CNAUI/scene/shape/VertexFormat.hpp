// SPDX-License-Identifier: MIT
#pragma once

#include <string>
#include <string_view>

namespace cnaui::scene::shape
{
    /// What a corner of a face of a TriangleMesh refers to: a point and a texture coordinate, or a point, a normal and
    /// a texture coordinate, and where in the corner each index is.
    class VertexFormat
    {
    public:
        static const VertexFormat POINT_TEXCOORD;
        static const VertexFormat POINT_NORMAL_TEXCOORD;

        /// How many indices a corner has.
        [[nodiscard]] constexpr int getVertexIndexSize() const { return size_; }
        [[nodiscard]] constexpr int getPointIndexOffset() const { return point_; }
        /// -1 when the corner has no normal.
        [[nodiscard]] constexpr int getNormalIndexOffset() const { return normal_; }
        [[nodiscard]] constexpr int getTexCoordIndexOffset() const { return texCoord_; }
        /// Its name, as in JavaFX.
        [[nodiscard]] std::string toString() const { return std::string(name_); }
        friend constexpr bool operator==(const VertexFormat& a, const VertexFormat& b) { return a.size_ == b.size_; }

    private:
        constexpr VertexFormat(std::string_view name, int size, int point, int normal, int texCoord)
            : name_(name), size_(size), point_(point), normal_(normal), texCoord_(texCoord)
        {
        }
        std::string_view name_;
        int size_, point_, normal_, texCoord_;
    };

    // The offsets printed by JavaFX 21 (tools/javafx-probes/Shape3DLab).
    inline constexpr VertexFormat VertexFormat::POINT_TEXCOORD{"POINT_TEXCOORD", 2, 0, -1, 1};
    inline constexpr VertexFormat VertexFormat::POINT_NORMAL_TEXCOORD{"POINT_NORMAL_TEXCOORD", 3, 0, 1, 2};
}
