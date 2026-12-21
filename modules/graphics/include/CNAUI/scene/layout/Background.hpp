// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "CNAUI/detail/render/Painter.hpp"
#include "CNAUI/geometry/Insets.hpp"
#include "CNAUI/scene/image/Image.hpp"
#include "CNAUI/scene/paint/Paint.hpp"

namespace cnaui::scene::layout
{
    /// Radius of each corner of a region, in pixels or as a fraction of its size.
    class CornerRadii
    {
    public:
        constexpr CornerRadii() = default;
        constexpr explicit CornerRadii(double all) : CornerRadii(all, false) {}
        constexpr CornerRadii(double all, bool asPercent) : CornerRadii(all, all, all, all, asPercent) {}
        constexpr CornerRadii(double topLeft, double topRight, double bottomRight, double bottomLeft, bool asPercent)
            : radii_{topLeft, topRight, bottomRight, bottomLeft}, percent_(asPercent)
        {
        }
        static const CornerRadii EMPTY;
        [[nodiscard]] double getTopLeft() const { return radii_[0]; }
        [[nodiscard]] double getTopRight() const { return radii_[1]; }
        [[nodiscard]] double getBottomRight() const { return radii_[2]; }
        [[nodiscard]] double getBottomLeft() const { return radii_[3]; }
        /// @name JavaFX's names. Corners are round: both radii of a corner are the same here.
        /// @{
#define CNAUI_CORNER(name, index)                                                             \
    [[nodiscard]] double get##name##HorizontalRadius() const { return radii_[index]; }        \
    [[nodiscard]] double get##name##VerticalRadius() const { return radii_[index]; }          \
    [[nodiscard]] bool is##name##HorizontalRadiusAsPercentage() const { return percent_; }    \
    [[nodiscard]] bool is##name##VerticalRadiusAsPercentage() const { return percent_; }
        CNAUI_CORNER(TopLeft, 0)
        CNAUI_CORNER(TopRight, 1)
        CNAUI_CORNER(BottomRight, 2)
        CNAUI_CORNER(BottomLeft, 3)
#undef CNAUI_CORNER
        [[nodiscard]] bool isUniform() const { return radii_[0] == radii_[1] && radii_[1] == radii_[2] && radii_[2] == radii_[3]; }
        /// @}
        [[nodiscard]] detail::Corners corners(double width, double height) const;
        friend constexpr bool operator==(const CornerRadii&, const CornerRadii&) = default;

    private:
        std::array<double, 4> radii_{};
        bool percent_ = false;
    };
    inline constexpr CornerRadii CornerRadii::EMPTY{};

    struct BackgroundFill
    {
        BackgroundFill(paint::Paint paint, const CornerRadii& cornerRadii, const geometry::Insets& fillInsets) : fill(std::move(paint)), radii(cornerRadii), insets(fillInsets) {}
        explicit BackgroundFill(paint::Paint paint) : BackgroundFill(std::move(paint), {}, {}) {}
        [[nodiscard]] const paint::Paint& getFill() const { return fill; }
        [[nodiscard]] const CornerRadii& getRadii() const { return radii; }
        [[nodiscard]] const geometry::Insets& getInsets() const { return insets; }
        friend bool operator==(const BackgroundFill&, const BackgroundFill&) = default;
        paint::Paint fill;
        CornerRadii radii;
        geometry::Insets insets;
    };

    enum class BackgroundRepeat { REPEAT, SPACE, ROUND, NO_REPEAT };

    /// Size of a background image: a fixed or relative size, its own size, or fitted to the region.
    struct BackgroundSize
    {
        double width = AUTO, height = AUTO;
        bool widthAsPercentage = false, heightAsPercentage = false;
        bool contain = false, cover = false;
        static constexpr double AUTO = -1;
        static const BackgroundSize DEFAULT;
        [[nodiscard]] double getWidth() const { return width; }
        [[nodiscard]] double getHeight() const { return height; }
        [[nodiscard]] bool isWidthAsPercentage() const { return widthAsPercentage; }
        [[nodiscard]] bool isHeightAsPercentage() const { return heightAsPercentage; }
        [[nodiscard]] bool isContain() const { return contain; }
        [[nodiscard]] bool isCover() const { return cover; }
        friend bool operator==(const BackgroundSize&, const BackgroundSize&) = default;
    };
    inline constexpr BackgroundSize BackgroundSize::DEFAULT{};

    struct BackgroundPosition
    {
        double x = 0, y = 0;
        bool xAsPercentage = true, yAsPercentage = true;
        static const BackgroundPosition DEFAULT, CENTER;
        [[nodiscard]] double getHorizontalPosition() const { return x; }
        [[nodiscard]] double getVerticalPosition() const { return y; }
        [[nodiscard]] bool isHorizontalAsPercentage() const { return xAsPercentage; }
        [[nodiscard]] bool isVerticalAsPercentage() const { return yAsPercentage; }
        friend bool operator==(const BackgroundPosition&, const BackgroundPosition&) = default;
    };
    inline constexpr BackgroundPosition BackgroundPosition::DEFAULT{};
    inline constexpr BackgroundPosition BackgroundPosition::CENTER{0.5, 0.5, true, true};

    struct BackgroundImage
    {
        std::shared_ptr<image::Image> image;
        BackgroundRepeat repeatX = BackgroundRepeat::REPEAT, repeatY = BackgroundRepeat::REPEAT;
        BackgroundPosition position;
        BackgroundSize size;
        [[nodiscard]] const std::shared_ptr<image::Image>& getImage() const { return image; }
        [[nodiscard]] BackgroundRepeat getRepeatX() const { return repeatX; }
        [[nodiscard]] BackgroundRepeat getRepeatY() const { return repeatY; }
        [[nodiscard]] const BackgroundPosition& getPosition() const { return position; }
        [[nodiscard]] const BackgroundSize& getSize() const { return size; }
        friend bool operator==(const BackgroundImage&, const BackgroundImage&) = default;
    };

    /// Fills and images painted behind the children of a region, the first one at the back.
    class Background
    {
    public:
        Background() = default;
        explicit Background(BackgroundFill fill) : fills_{std::move(fill)} {}
        explicit Background(BackgroundImage image) : images_{std::move(image)} {}
        explicit Background(std::vector<BackgroundFill> fills, std::vector<BackgroundImage> images = {}) : fills_(std::move(fills)), images_(std::move(images)) {}
        [[nodiscard]] static Background fill(paint::Paint paint) { return Background(BackgroundFill(std::move(paint))); }
        static const Background EMPTY;
        [[nodiscard]] const std::vector<BackgroundFill>& getFills() const { return fills_; }
        [[nodiscard]] const std::vector<BackgroundImage>& getImages() const { return images_; }
        [[nodiscard]] bool isEmpty() const { return fills_.empty() && images_.empty(); }
        friend bool operator==(const Background&, const Background&) = default;

    private:
        std::vector<BackgroundFill> fills_;
        std::vector<BackgroundImage> images_;
    };
    inline const Background Background::EMPTY{};

    /// Widths of the four sides of a border.
    class BorderWidths
    {
    public:
        constexpr BorderWidths() : BorderWidths(1) {}
        constexpr explicit BorderWidths(double all) : BorderWidths(all, all, all, all) {}
        constexpr BorderWidths(double top, double right, double bottom, double left) : widths_(top, right, bottom, left) {}
        static const BorderWidths DEFAULT, EMPTY;
        [[nodiscard]] constexpr double getTop() const { return widths_.getTop(); }
        [[nodiscard]] constexpr double getRight() const { return widths_.getRight(); }
        [[nodiscard]] constexpr double getBottom() const { return widths_.getBottom(); }
        [[nodiscard]] constexpr double getLeft() const { return widths_.getLeft(); }
        [[nodiscard]] constexpr const geometry::Insets& insets() const { return widths_; }
        friend constexpr bool operator==(const BorderWidths&, const BorderWidths&) = default;

    private:
        geometry::Insets widths_;
    };
    inline constexpr BorderWidths BorderWidths::DEFAULT{1};
    inline constexpr BorderWidths BorderWidths::EMPTY{0};

    enum class BorderStrokeStyle { NONE, SOLID, DASHED, DOTTED };

    struct BorderStroke
    {
        BorderStroke(const paint::Paint& paint, BorderStrokeStyle strokeStyle, const CornerRadii& cornerRadii, const BorderWidths& strokeWidths, const geometry::Insets& strokeInsets = {})
            : BorderStroke({paint, paint, paint, paint}, strokeStyle, cornerRadii, strokeWidths, strokeInsets)
        {
        }
        /// @param sides paints of the top, right, bottom and left side.
        BorderStroke(std::array<paint::Paint, 4> sides, BorderStrokeStyle strokeStyle, const CornerRadii& cornerRadii, const BorderWidths& strokeWidths, const geometry::Insets& strokeInsets = {})
            : paints(std::move(sides)), style(strokeStyle), radii(cornerRadii), widths(strokeWidths), insets(strokeInsets)
        {
        }
        static const BorderWidths THIN, MEDIUM, THICK, DEFAULT_WIDTHS;
        [[nodiscard]] const paint::Paint& getTopStroke() const { return paints[0]; }
        [[nodiscard]] const paint::Paint& getRightStroke() const { return paints[1]; }
        [[nodiscard]] const paint::Paint& getBottomStroke() const { return paints[2]; }
        [[nodiscard]] const paint::Paint& getLeftStroke() const { return paints[3]; }
        /// All sides have the same style.
        [[nodiscard]] BorderStrokeStyle getTopStyle() const { return style; }
        [[nodiscard]] BorderStrokeStyle getRightStyle() const { return style; }
        [[nodiscard]] BorderStrokeStyle getBottomStyle() const { return style; }
        [[nodiscard]] BorderStrokeStyle getLeftStyle() const { return style; }
        [[nodiscard]] const CornerRadii& getRadii() const { return radii; }
        [[nodiscard]] const BorderWidths& getWidths() const { return widths; }
        [[nodiscard]] const geometry::Insets& getInsets() const { return insets; }
        [[nodiscard]] bool isStrokeUniform() const { return paints[0] == paints[1] && paints[1] == paints[2] && paints[2] == paints[3]; }
        friend bool operator==(const BorderStroke&, const BorderStroke&) = default;
        std::array<paint::Paint, 4> paints;
        BorderStrokeStyle style;
        CornerRadii radii;
        BorderWidths widths;
        geometry::Insets insets;
    };

    inline constexpr BorderWidths BorderStroke::THIN{1};
    inline constexpr BorderWidths BorderStroke::MEDIUM{3};
    inline constexpr BorderWidths BorderStroke::THICK{5};
    inline constexpr BorderWidths BorderStroke::DEFAULT_WIDTHS{1};

    class Border
    {
    public:
        Border() = default;
        explicit Border(BorderStroke stroke) : strokes_{std::move(stroke)} {}
        explicit Border(std::vector<BorderStroke> strokes) : strokes_(std::move(strokes)) {}
        [[nodiscard]] static Border stroke(const paint::Paint& paint) { return Border(BorderStroke(paint, BorderStrokeStyle::SOLID, {}, BorderWidths(1))); }
        static const Border EMPTY;
        [[nodiscard]] const std::vector<BorderStroke>& getStrokes() const { return strokes_; }
        [[nodiscard]] bool isEmpty() const { return strokes_.empty(); }
        /// Space the border takes inside the region.
        [[nodiscard]] geometry::Insets getInsets() const;
        friend bool operator==(const Border&, const Border&) = default;

    private:
        std::vector<BorderStroke> strokes_;
    };
    inline const Border Border::EMPTY{};
}
