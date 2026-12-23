// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <string>
#include <span>
#include <vector>

#include "CNAUI/scene/Node.hpp"
#include "CNAUI/scene/image/Image.hpp"
#include "CNAUI/scene/image/PixelWriter.hpp"
#include "CNAUI/scene/text/Font.hpp"

namespace cnaui::scene::canvas
{
    class Canvas;

    /// Draws on a Canvas.
    ///
    /// The canvas has no bitmap: it keeps the commands and repeats them. Commands that a later one
    /// hides completely, by clearRect() or an opaque fillRect(), are forgotten, so an animation
    /// that starts each frame with one of these does not grow. A program that only ever adds makes
    /// its canvas slower and slower.
    ///
    /// applyEffect(), drawing with an effect and the PixelWriter need pixels. What was drawn until
    /// then becomes an image; for the first two with the resolution of the window.
    class GraphicsContext
    {
    public:
        [[nodiscard]] Canvas& getCanvas() const { return canvas_; }

        /// @name State
        /// @{
        void save();
        void restore();
        void setFill(const paint::Paint& paint) { state_.fill = paint; }
        [[nodiscard]] const paint::Paint& getFill() const { return state_.fill; }
        void setStroke(const paint::Paint& paint) { state_.stroke = paint; }
        [[nodiscard]] const paint::Paint& getStroke() const { return state_.stroke; }
        void setLineWidth(double width);
        [[nodiscard]] double getLineWidth() const { return state_.line.width; }
        void setLineCap(shape::StrokeLineCap cap) { state_.line.cap = cap; }
        [[nodiscard]] shape::StrokeLineCap getLineCap() const { return state_.line.cap; }
        void setLineJoin(shape::StrokeLineJoin join) { state_.line.join = join; }
        [[nodiscard]] shape::StrokeLineJoin getLineJoin() const { return state_.line.join; }
        /// A limit that is not above 0 is ignored, as in JavaFX.
        void setMiterLimit(double limit);
        [[nodiscard]] double getMiterLimit() const { return state_.line.miterLimit; }
        /// As in JavaFX: a negative length leaves the dashes as they are, lengths that are all 0 (or none) end them, and
        /// an odd number of lengths is taken twice.
        void setLineDashes(std::vector<double> dashes);
        template <typename... Dashes>
            requires(sizeof...(Dashes) > 0 && (std::is_arithmetic_v<Dashes> && ...))
        void setLineDashes(Dashes... dashes) { setLineDashes(std::vector<double>{static_cast<double>(dashes)...}); }
        [[nodiscard]] const std::vector<double>& getLineDashes() const { return state_.line.dashes; }
        /// An offset that is not a finite number is ignored, as in JavaFX.
        void setLineDashOffset(double offset);
        [[nodiscard]] double getLineDashOffset() const { return state_.line.dashOffset; }
        void setGlobalAlpha(double alpha) { state_.alpha = alpha; }
        [[nodiscard]] double getGlobalAlpha() const { return state_.alpha; }
        void setFont(const text::Font& font) { state_.font = font; }
        [[nodiscard]] const text::Font& getFont() const { return state_.font; }
        void setTextAlign(text::TextAlignment align) { state_.textAlign = align; }
        [[nodiscard]] text::TextAlignment getTextAlign() const { return state_.textAlign; }
        void setTextBaseline(geometry::VPos baseline) { state_.textBaseline = baseline; }
        [[nodiscard]] geometry::VPos getTextBaseline() const { return state_.textBaseline; }
        void setFillRule(shape::FillRule rule) { state_.fillRule = rule; }
        [[nodiscard]] shape::FillRule getFillRule() const { return state_.fillRule; }
        /// @}

        /// @name Combining with what is there
        /// @{
        /// Modes other than SRC_OVER are done by the processor.
        void setGlobalBlendMode(std::optional<effect::BlendMode> mode)
        {
            if (mode)
                state_.blend = *mode;
        }
        [[nodiscard]] effect::BlendMode getGlobalBlendMode() const { return state_.blend; }
        /// Everything is drawn with this effect. Later changes of the effect do not change what is drawn already.
        void setEffect(std::shared_ptr<effect::Effect> effect) { state_.effect = std::move(effect); }
        /// Not a copy, unlike in JavaFX. @param unused only for compatibility.
        [[nodiscard]] const std::shared_ptr<effect::Effect>& getEffect(const std::shared_ptr<effect::Effect>& unused = nullptr) const
        {
            (void)unused;
            return state_.effect;
        }
        /// Applies an effect to everything drawn until now.
        void applyEffect(const std::shared_ptr<effect::Effect>& effect);
        /// Whether magnified images are blurred rather than showing their pixels.
        void setImageSmoothing(bool smoothing) { state_.smoothing = smoothing; }
        [[nodiscard]] bool isImageSmoothing() const { return state_.smoothing; }
        /// Kept for compatibility: edges have shades of gray, never colors.
        void setFontSmoothingType(text::FontSmoothingType type) { state_.fontSmoothing = type; }
        [[nodiscard]] text::FontSmoothingType getFontSmoothingType() const { return state_.fontSmoothing; }
        /// Replaces pixels, whatever the state is. What is outside the canvas is ignored.
        [[nodiscard]] std::shared_ptr<image::PixelWriter> getPixelWriter();
        /// @}

        /// @name Transformation
        /// @{
        void translate(double x, double y) { transform(transform::Matrix::translation(x, y)); }
        void rotate(double degrees) { transform(transform::Matrix::rotation(degrees)); }
        void scale(double x, double y) { transform(transform::Matrix::scaling(x, y)); }
        void transform(const transform::Matrix& t) { state_.transform = state_.transform * t; }
        void transform(const transform::Transform& t) { transform(t.toMatrix()); }
        void transform(double mxx, double myx, double mxy, double myy, double mxt, double myt) { transform(transform::Matrix(mxx, mxy, mxt, myx, myy, myt)); }
        void setTransform(const transform::Transform& t) { setTransform(t.toMatrix()); }
        void setTransform(double mxx, double myx, double mxy, double myy, double mxt, double myt) { setTransform(transform::Matrix(mxx, mxy, mxt, myx, myy, myt)); }
        void setTransform(const transform::Matrix& t) { state_.transform = t; }
        [[nodiscard]] const transform::Matrix& getTransform() const { return state_.transform; }
        /// Copies the transform into @p into and returns it.
        transform::Affine& getTransform(transform::Affine& into) const
        {
            const auto& m = state_.transform;
            into.setToTransform(m.getMxx(), m.getMxy(), m.getTx(), m.getMyx(), m.getMyy(), m.getTy());
            return into;
        }
        /// @}

        /// @name Figures
        /// @{
        void clearRect(double x, double y, double w, double h);
        void fillRect(double x, double y, double w, double h);
        void strokeRect(double x, double y, double w, double h);
        void fillRoundRect(double x, double y, double w, double h, double arcWidth, double arcHeight);
        void strokeRoundRect(double x, double y, double w, double h, double arcWidth, double arcHeight);
        void fillOval(double x, double y, double w, double h);
        void strokeOval(double x, double y, double w, double h);
        void fillArc(double x, double y, double w, double h, double startAngle, double arcExtent, shape::ArcType closure);
        void strokeArc(double x, double y, double w, double h, double startAngle, double arcExtent, shape::ArcType closure);
        void strokeLine(double x1, double y1, double x2, double y2);
        void fillPolygon(const std::vector<double>& x, const std::vector<double>& y);
        void strokePolygon(const std::vector<double>& x, const std::vector<double>& y);
        void strokePolyline(const std::vector<double>& x, const std::vector<double>& y);
        /// Only the first @p count points. @{
        void fillPolygon(std::span<const double> x, std::span<const double> y, int count);
        void strokePolygon(std::span<const double> x, std::span<const double> y, int count);
        void strokePolyline(std::span<const double> x, std::span<const double> y, int count);
        /// @}
        void fillText(const std::string& text, double x, double y);
        /// @param maxWidth wider text is compressed to it.
        void fillText(const std::string& text, double x, double y, double maxWidth);
        void strokeText(const std::string& text, double x, double y);
        void strokeText(const std::string& text, double x, double y, double maxWidth);
        void drawImage(const std::shared_ptr<image::Image>& image, double x, double y);
        void drawImage(const std::shared_ptr<image::Image>& image, double x, double y, double w, double h);
        void drawImage(const std::shared_ptr<image::Image>& image, double sx, double sy, double sw, double sh, double dx, double dy, double dw, double dh);
        /// @}

        /// @name The current path
        /// @{
        void beginPath() { path_ = {}; }
        void moveTo(double x, double y);
        void lineTo(double x, double y);
        void quadraticCurveTo(double cx, double cy, double x, double y);
        void bezierCurveTo(double c1x, double c1y, double c2x, double c2y, double x, double y);
        void arcTo(double x1, double y1, double x2, double y2, double radius);
        void arc(double centerX, double centerY, double radiusX, double radiusY, double startAngle, double length);
        void rect(double x, double y, double w, double h);
        void appendSVGPath(const std::string& data);
        void closePath() { path_.close(); }
        void fill();
        void stroke();
        /// Restricts all drawing until restore() to the convex hull of the path.
        void clip();
        /// Whether the path contains a point of the canvas; the transformation does not count.
        [[nodiscard]] bool isPointInPath(double x, double y) const { return path_.contains(x, y, state_.fillRule == shape::FillRule::EVEN_ODD); }
        /// @}

        /// @internal
        [[nodiscard]] std::size_t commandCount() const { return commands_.size(); }

    private:
        friend class Canvas;
        using Bounds = geometry::Bounds;
        struct State
        {
            transform::Matrix transform;
            paint::Paint fill = paint::Color::BLACK, stroke = paint::Color::BLACK;
            detail::StrokeStyle line;
            double alpha = 1;
            text::Font font;
            text::TextAlignment textAlign = text::TextAlignment::LEFT;
            geometry::VPos textBaseline = geometry::VPos::BASELINE;
            shape::FillRule fillRule = shape::FillRule::NON_ZERO;
            effect::BlendMode blend = effect::BlendMode::SRC_OVER;
            std::shared_ptr<effect::Effect> effect;
            bool smoothing = true;
            text::FontSmoothingType fontSmoothing = text::FontSmoothingType::GRAY;
            std::vector<detail::Path2D> clips; ///< in the coordinates of the canvas
        };
        struct Command
        {
            std::function<void(detail::Painter&)> draw;
            std::vector<Bounds> visible; ///< what later clears left over
            bool blends = false;
        };
        explicit GraphicsContext(Canvas& canvas) : canvas_(canvas) {}
        /// Forgets what lies beyond the canvas, which has become smaller: it does not come back when the canvas grows
        /// again, as in JavaFX.
        void crop();
        /// @param content of what is drawn, without its transform.
        void record(const Bounds& content, std::function<void(detail::Painter&)> draw);
        /// Paints an area of the canvas into an image and lets an effect work on it.
        [[nodiscard]] std::function<void(detail::Painter&)> picture(const Bounds& area, const effect::Effect* effect, const std::function<void(detail::Painter&)>& paint) const;
        [[nodiscard]] double resolution() const;
        void drawText(const std::string& text, double x, double y, double maxWidth, bool stroked);
        void replay(detail::Painter& painter) const;
        void hide(const Bounds& area);
        void fillPath(const detail::Path2D& path);
        void strokePath(const detail::Path2D& path);
        [[nodiscard]] detail::Path2D localPath() const;
        [[nodiscard]] Bounds all() const;

        Canvas& canvas_;
        State state_;
        std::vector<State> saved_;
        detail::Path2D path_; ///< in the coordinates of the canvas
        std::vector<Command> commands_;
        std::shared_ptr<detail::TextureSource> bitmap_; ///< of the first command, if a PixelWriter made it
    };
}
