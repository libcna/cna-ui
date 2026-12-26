// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <optional>
#include <cstdint>
#include <memory>
#include <vector>

#include "CNAUI/detail/render/MeshGeometry.hpp"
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

    /// A picture that something other than CNAUI draws with the graphics device, as cnaui::cna::CnaView does. Only the
    /// backend knows what is behind it; whoever has no graphics device shows the texture of the batch instead.
    class DevicePicture
    {
    public:
        DevicePicture() = default;
        virtual ~DevicePicture() = default;
        DevicePicture(const DevicePicture&) = delete;
        DevicePicture& operator=(const DevicePicture&) = delete;
    };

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

    /// A 4×4 matrix, row by row, for points in homogeneous coordinates (a column vector on the right).
    struct Matrix4
    {
        std::array<double, 16> m{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
        /// This matrix applied after @p inner.
        [[nodiscard]] Matrix4 operator*(const Matrix4& inner) const;
        [[nodiscard]] std::array<double, 4> transform(double x, double y, double z) const;
        [[nodiscard]] std::array<double, 4> transform(double x, double y, double z, double w) const;
        /// The inverse; nothing when there is none.
        [[nodiscard]] std::optional<Matrix4> inverse() const;
        friend bool operator==(const Matrix4&, const Matrix4&) = default;
    };

    /// A corner of a triangle in space, in the coordinates of a 3D view.
    struct Vertex3D
    {
        float x, y, z;
        float u, v;
        Pixel color; ///< multiplied with the texel
    };

    /// Where the triangles of a 3D view go: toDevice takes their points to homogeneous device pixels (x / w and y / w
    /// are pixels of the target, z / w the depth from 0 near to 1 far; what lies outside 0 .. 1 is clipped away), and
    /// nothing is drawn outside the scissor box of device pixels. The triangles of a view come one after the other; the
    /// depth buffer is cleared where those of another view begin.
    struct View3D
    {
        Matrix4 toDevice;
        geometry::Bounds scissor;
        bool smooth = false; ///< SceneAntialiasing.BALANCED: several samples a pixel where the device has them
    };

    /// How triangles are drawn, besides their texture.
    struct DrawMode
    {
        BlendMode blend = BlendMode::SRC_OVER;
        bool smooth = true;     ///< false: the nearest texel, whatever the texture says
        std::int32_t view = -1; ///< a View3D of the list: the triangles are in space, their corners in vertices3D
        bool depthTest = false; ///< hidden by what is nearer in the depth buffer, and hides what is farther
        bool lines = false;     ///< in a view: lines a pixel wide, two indices each, instead of triangles
        std::int32_t mesh = -1; ///< a MeshDraw of the list, lit by the renderer; the batch has no vertices then
        std::int32_t picture = -1; ///< a DevicePicture of the list, which takes the place of the texture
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

    /// A light that reaches a mesh, in the coordinates of the scene, with what JavaFX's formulas need of it.
    struct MeshLamp
    {
        enum class Kind : std::uint8_t { Point = 1, Spot = 2, Directional = 3 };
        Kind kind = Kind::Point;
        std::array<float, 3> color{1, 1, 1}, position{}, direction{};
        float constant = 1, linear = 0, quadratic = 0;
        float range = 0; ///< negative: no end
        float cosInner = 1, cosOuter = -1, falloff = 1;
    };

    /// A shape in space that the renderer lights itself, per pixel, by JavaFX's formulas (decision 19): Lambert's diffuse
    /// light, Phong's (R·V)^power highlight, attenuation, range and cone of the lamps, the specular map raising the power by
    /// the brightness of its texel and colouring the highlight, the self-illumination map added.
    struct MeshDraw
    {
        std::shared_ptr<const MeshGeometry> mesh; ///< kept alive with what owns it
        Matrix4 toView;                           ///< the shape's coordinates to those that its view's toDevice takes
        Matrix4 toScene;                          ///< the shape's coordinates to the scene's, where the lamps and the eye are
        std::array<float, 4> diffuse{};           ///< straight colour and opacity of the material
        std::array<float, 3> specular{};          ///< zero without a highlight
        float power = 32;
        TexturePtr diffuseMap, specularMap, glowMap;
        TexturePtr bumpMap; ///< normals in the plane of a face: x where u grows, y where v grows (BumpLab)
        std::array<float, 3> ambient{};
        std::vector<MeshLamp> lamps; ///< at most three
        std::array<float, 3> eye{};
        float opacity = 1;
        enum class Cull : std::uint8_t { None, Back, Front } cull = Cull::Back; ///< front faces are counter-clockwise on the screen
    };

    /// Everything a backend needs to draw one scene: painter's order, premultiplied
    /// colors, clipping already applied. Lists for a graphics device have only the blend modes of isSimpleBlend(). This is the whole contract between CNAUI and a renderer.
    struct DrawList
    {
        std::vector<Vertex> vertices;
        std::vector<Vertex3D> vertices3D;
        std::vector<std::uint16_t> indices;
        std::vector<DrawBatch> batches;
        std::vector<View3D> views;
        std::vector<MeshDraw> meshes;
        std::vector<std::shared_ptr<DevicePicture>> pictures;
        /// Set by a renderer that lights meshes itself: shapes in space then become MeshDraws instead of lit triangles.
        /// clear() keeps it.
        bool litMeshes = false;

        void clear();
        /// The batch to append @p vertexCount vertices to; starts a new one when needed.
        DrawBatch& batchFor(const TexturePtr& texture, std::size_t vertexCount, DrawMode mode = {});
        /// Appends a convex polygon as a triangle fan.
        void addPolygon(const TexturePtr& texture, const Vertex* polygon, std::size_t count, DrawMode mode = {});
        /// Appends a polygon in space to the view of @p mode, as a triangle fan.
        void addPolygon(const TexturePtr& texture, const Vertex3D* polygon, std::size_t count, DrawMode mode);
        /// Appends a line in space to the view of @p mode.
        void addLine(const TexturePtr& texture, const Vertex3D& from, const Vertex3D& to, DrawMode mode);
    };
}
