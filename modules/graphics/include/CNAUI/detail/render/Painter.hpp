// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <unordered_map>
#include <vector>

#include "CNAUI/detail/render/DrawList.hpp"
#include "CNAUI/detail/render/Path2D.hpp"
#include "CNAUI/detail/text/FontFace.hpp"
#include "CNAUI/geometry/Insets.hpp"
#include "CNAUI/scene/paint/Paint.hpp"
#include "CNAUI/scene/shape/ShapeEnums.hpp"

namespace cnaui::scene::effect
{
    class Effect;
}

namespace cnaui::detail
{
    struct StrokeStyle
    {
        double width = 1.0;
        scene::shape::StrokeType type = scene::shape::StrokeType::CENTERED;
        scene::shape::StrokeLineCap cap = scene::shape::StrokeLineCap::SQUARE;
        scene::shape::StrokeLineJoin join = scene::shape::StrokeLineJoin::MITER;
        double miterLimit = 10.0;
        std::vector<double> dashes;
        double dashOffset = 0.0;
        friend bool operator==(const StrokeStyle&, const StrokeStyle&) = default;
    };

    /// Horizontal and vertical radius of each corner: top left, top right, bottom right, bottom left.
    struct Corners
    {
        std::array<double, 4> rx{}, ry{};
        [[nodiscard]] static Corners uniform(double r) { return {{r, r, r, r}, {r, r, r, r}}; }
        [[nodiscard]] bool isSquare() const;
        /// Scales the radii down so that neighbouring corners do not overlap.
        [[nodiscard]] Corners fitted(double width, double height) const;
        /// The corners of the rectangle grown by the given amounts; square corners stay square.
        [[nodiscard]] Corners grown(double top, double right, double bottom, double left) const;
    };

    /// A place in a texture, in texture coordinates.
    struct TextureRegion
    {
        TexturePtr texture;
        float u0 = 0, v0 = 0, u1 = 0, v1 = 0;
        int width = 0, height = 0;
        bool shared = false; ///< whether the texture is an atlas page
        int offsetX = 0, offsetY = 0; ///< of the bitmap relative to its anchor, for glyphs and masks
    };

    /// Generated images shared by all scenes: glyphs, coverage masks, gradients and white.
    ///
    /// Small ones are packed into atlas pages, so that a typical user interface is one or two
    /// batches. When the pages run full they are replaced; draw lists made earlier keep the old
    /// pages alive and stay valid.
    class RenderCache
    {
    public:
        static RenderCache& instance();

        /// Call before a scene is painted.
        void beginFrame();
        [[nodiscard]] TextureRegion white();
        [[nodiscard]] TextureRegion glyph(const std::shared_ptr<FontFace>& face, std::uint32_t glyph, double pixelSize, int subpixel);
        /// Returns the region stored under @p key or makes it with @p create.
        template <typename Create>
        TextureRegion cached(std::uint64_t key, Create create)
        {
            if (const auto it = regions_.find(key); it != regions_.end())
            {
                it->second.lastFrame = frame_;
                return it->second.region;
            }
            const TextureRegion region = create();
            regions_[key] = {region, frame_};
            return region;
        }
        /// Stores pixels in an atlas page, or in a texture of their own when they are large.
        [[nodiscard]] TextureRegion store(int width, int height, const std::vector<Pixel>& pixels);
        [[nodiscard]] std::size_t pageCount() const { return pages_.size(); }

    private:
        struct Page
        {
            std::shared_ptr<TextureSource> texture;
            int x = 0, y = 0, rowHeight = 0;
        };
        struct GlyphKey
        {
            const FontFace* face;
            std::uint32_t glyph;
            int size;
            int subpixel;
            friend auto operator<=>(const GlyphKey&, const GlyphKey&) = default;
        };
        struct Entry
        {
            TextureRegion region;
            std::uint64_t lastFrame = 0;
        };
        std::vector<Page> pages_;
        std::map<GlyphKey, TextureRegion> glyphs_;
        std::vector<std::shared_ptr<FontFace>> usedFaces_; // keeps the addresses in the keys unique
        std::unordered_map<std::uint64_t, Entry> regions_;
        TextureRegion white_;
        std::uint64_t frame_ = 0;
    };

    /// Turns shapes, text and images into the triangles of a DrawList.
    ///
    /// Works in the local coordinates of the current transform; edges are antialiased in device
    /// space. Rectangles, rounded rectangles and convex polygons become geometry with a one pixel
    /// soft edge. Any other path is rasterized into a coverage mask by FreeType. Clipping is done
    /// here, against a convex polygon, so it neither breaks batches nor needs the backend.
    class Painter
    {
    public:
        Painter(DrawList& target, const Bounds& deviceBounds, double scale = 1.0);

        class Scope;

        [[nodiscard]] const Matrix& transform() const { return state_.transform; }
        void concat(const Matrix& local) { state_.transform = state_.transform * local; }
        void multiplyOpacity(double opacity) { state_.opacity *= opacity; }
        [[nodiscard]] double opacity() const { return state_.opacity; }
        [[nodiscard]] BlendMode blendMode() const { return state_.mode.blend; }
        void setBlendMode(BlendMode mode) { state_.mode.blend = mode; }
        void clip(const Bounds& local);
        /// Clips to the convex hull of @p path.
        void clip(const Path2D& path);
        /// Whether nothing inside @p local can be visible.
        [[nodiscard]] bool isHidden(const Bounds& local) const;
        /// Average scale from local units to device pixels.
        [[nodiscard]] double deviceScale() const;

        /// What drawLayer() does with the picture.
        struct Layer
        {
            Bounds content;                                 ///< of what is painted
            const scene::effect::Effect* effect = nullptr;
            std::uint64_t effectStamp = 0;
            std::function<void(Painter&)> mask;             ///< paints where the layer is visible, if not everywhere
        };
        /// Paints into an image and draws that as a whole: with the opacity, clip and effect of all of
        /// it. The image is made by the processor and kept as long as the same is painted again.
        void drawLayer(const Layer& layer, const std::function<void(Painter&)>& paint);

        void fillRect(const Bounds& rect, const scene::paint::Paint& paint) { fillRect(rect, paint, rect); }
        /// @param paintBounds the area that proportional gradients refer to.
        void fillRect(const Bounds& rect, const scene::paint::Paint& paint, const Bounds& paintBounds);
        void fillRoundRect(const Bounds& rect, const Corners& corners, const scene::paint::Paint& paint);
        /// Fills between @p outer and the rectangle inside it.
        void fillFrame(const Bounds& outer, const Corners& corners, const geometry::Insets& widths, const scene::paint::Paint& paint);
        void fill(const Path2D& path, const scene::paint::Paint& paint, scene::shape::FillRule rule = scene::shape::FillRule::NON_ZERO,
                  const Bounds* paintBounds = nullptr);
        /// @param shapeBounds the area that proportional gradients refer to.
        void stroke(const Path2D& path, const StrokeStyle& style, const scene::paint::Paint& paint, const Bounds& shapeBounds);
        /// @param smooth false: shows the pixels of a magnified image.
        void drawImage(const TexturePtr& texture, const Bounds& source, const Bounds& target, bool smooth = true);
        /// A picture that the graphics device has, stretched over @p target. In a layer, a snapshot and everything else that the
        /// processor draws, an even grey area takes its place.
        void drawPicture(std::shared_ptr<DevicePicture> picture, const Bounds& target);
        void drawGlyph(const std::shared_ptr<FontFace>& face, std::uint32_t glyph, double size, double x, double baseline, const scene::paint::Paint& paint,
                       const Bounds& paintBounds);
        /// A view into space whose points @p toLocal takes to homogeneous coordinates of the local space, shown in @p area
        /// of it: the index to draw in it with drawPolygon3D().
        [[nodiscard]] int addView(const Matrix4& toLocal, const Bounds& area, bool smooth = false);
        /// A view of the local space as the painter places it on the device, with the depth from -halfDepth to
        /// +halfDepth in z of the device; for a Shape3D in a scene that is drawn flat.
        [[nodiscard]] int addFlatView(double halfDepth);
        /// Whether shapes in space become MeshDraws, lit by the renderer (DrawList::litMeshes).
        [[nodiscard]] bool litMeshes() const { return target_.litMeshes; }
        /// A shape in space in a view of addView(), lit by the renderer, with the opacity of the painter.
        void drawMesh(MeshDraw draw, int view, bool depthTest);
        /// A polygon in space in a view of addView(), with the opacity of the painter.
        void drawPolygon3D(const TexturePtr& texture, const Vertex3D* corners, std::size_t count, int view, bool depthTest, bool smooth = true,
                           BlendMode blend = BlendMode::SRC_OVER);
        /// A line a pixel wide in space in a view of addView(), with the opacity of the painter.
        void drawLine3D(const TexturePtr& texture, const Vertex3D& from, const Vertex3D& to, int view, bool depthTest);
        /// Paints into a picture of width × height whose pixels @p toImage maps the local space to; kept as long as
        /// the same is painted. Nothing if nothing is painted.
        [[nodiscard]] TexturePtr paintImage(int width, int height, const Matrix& toImage, const std::function<void(Painter&)>& paint) const;
        /// A soft rounded box, the shadow of a rectangle. @p radius is the blur reach outside it.
        void drawBoxShadow(const Bounds& rect, double cornerRadius, double radius, const scene::paint::Color& color);

    private:
        struct State
        {
            Matrix transform;
            double opacity = 1.0;
            DrawMode mode;
            Bounds clipBounds;                // device space
            std::vector<Point2D> clipPolygon; // empty: the clip is clipBounds
        };
        /// Maps device points to texture coordinates and carries the color.
        struct Source
        {
            TexturePtr texture;
            Matrix toTexture; // device space to texture coordinates
            float minU = 0, maxU = 1;
            bool clampU = false;
            bool tiled = false;       // repeats the unit square of texture coordinates
            scene::paint::Color color;
        };
        struct Corner
        {
            Point2D position;
            double coverage;
        };

        [[nodiscard]] Source sourceFor(const scene::paint::Paint& paint, const Bounds& paintBounds) const;
        [[nodiscard]] Vertex vertex(const Source& source, const Corner& corner) const;
        void emit(const Source& source, const Corner* corners, std::size_t count);
        void emit(const TexturePtr& texture, const Vertex* polygon, std::size_t count);
        void fillDeviceRect(const Bounds& device, const Source& source);
        void fillConvex(const std::vector<Point2D>& device, const Source& source);
        void drawMask(const std::vector<Path2D::Polyline>& device, scene::shape::FillRule rule, const StrokeStyle* stroke, double strokeScale,
                      const scene::paint::Paint& paint, const Bounds& paintBounds);
        void clipToPolygon(std::vector<Point2D> polygon);
        void emitTiles(const Source& source, const std::vector<Vertex>& polygon);

        DrawList& target_;
        State state_;
        double outputScale_;
        std::vector<Vertex> scratch_, clipped_;
    };

    /// Saves the state of a painter and restores it at the end of the scope.
    class Painter::Scope
    {
    public:
        explicit Scope(Painter& painter) : painter_(painter), saved_(painter.state_) {}
        ~Scope() { painter_.state_ = std::move(saved_); }
        Scope(const Scope&) = delete;
        Scope& operator=(const Scope&) = delete;

    private:
        Painter& painter_;
        State saved_;
    };
}
