// SPDX-License-Identifier: MIT
#pragma once

#include <concepts>
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "CNAUI/detail/render/Painter.hpp"
#include "CNAUI/geometry/Enums.hpp"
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
            : CornerRadii(topLeft, topLeft, topRight, topRight, bottomRight, bottomRight, bottomLeft, bottomLeft, asPercent, asPercent, asPercent, asPercent, asPercent, asPercent, asPercent,
                          asPercent)
        {
        }
        /// Corners that are quarters of ellipses. The order is that of JavaFX: around the region, beginning with the
        /// horizontal radius of the top left corner.
        constexpr CornerRadii(double topLeftHorizontalRadius, double topLeftVerticalRadius, double topRightVerticalRadius, double topRightHorizontalRadius, double bottomRightHorizontalRadius,
                              double bottomRightVerticalRadius, double bottomLeftVerticalRadius, double bottomLeftHorizontalRadius, bool topLeftHorizontalRadiusAsPercent,
                              bool topLeftVerticalRadiusAsPercent, bool topRightVerticalRadiusAsPercent, bool topRightHorizontalRadiusAsPercent, bool bottomRightHorizontalRadiusAsPercent,
                              bool bottomRightVerticalRadiusAsPercent, bool bottomLeftVerticalRadiusAsPercent, bool bottomLeftHorizontalRadiusAsPercent)
            : radii_{topLeftHorizontalRadius, topRightHorizontalRadius, bottomRightHorizontalRadius, bottomLeftHorizontalRadius},
              vertical_{topLeftVerticalRadius, topRightVerticalRadius, bottomRightVerticalRadius, bottomLeftVerticalRadius},
              percent_{topLeftHorizontalRadiusAsPercent, topRightHorizontalRadiusAsPercent, bottomRightHorizontalRadiusAsPercent, bottomLeftHorizontalRadiusAsPercent},
              verticalPercent_{topLeftVerticalRadiusAsPercent, topRightVerticalRadiusAsPercent, bottomRightVerticalRadiusAsPercent, bottomLeftVerticalRadiusAsPercent}
        {
        }
        static const CornerRadii EMPTY;
        [[nodiscard]] double getTopLeft() const { return radii_[0]; }
        [[nodiscard]] double getTopRight() const { return radii_[1]; }
        [[nodiscard]] double getBottomRight() const { return radii_[2]; }
        [[nodiscard]] double getBottomLeft() const { return radii_[3]; }
        /// @name The radii of each corner.
        /// @{
#define CNAUI_CORNER(name, index)                                                             \
    [[nodiscard]] double get##name##HorizontalRadius() const { return radii_[index]; }        \
    [[nodiscard]] double get##name##VerticalRadius() const { return vertical_[index]; }       \
    [[nodiscard]] bool is##name##HorizontalRadiusAsPercentage() const { return percent_[index]; }\
    [[nodiscard]] bool is##name##VerticalRadiusAsPercentage() const { return verticalPercent_[index]; }
        CNAUI_CORNER(TopLeft, 0)
        CNAUI_CORNER(TopRight, 1)
        CNAUI_CORNER(BottomRight, 2)
        CNAUI_CORNER(BottomLeft, 3)
#undef CNAUI_CORNER
        /// Whether all radii are the same.
        [[nodiscard]] bool isUniform() const
        {
            for (std::size_t i = 0; i < 4; ++i)
                if (radii_[i] != radii_[0] || vertical_[i] != radii_[0] || percent_[i] != percent_[0] || verticalPercent_[i] != percent_[0])
                    return false;
            return true;
        }
        /// @}
        /// @internal
        [[nodiscard]] bool anyPercent() const { return std::ranges::count(percent_, true) + std::ranges::count(verticalPercent_, true) > 0; }
        [[nodiscard]] detail::Corners corners(double width, double height) const;
        friend constexpr bool operator==(const CornerRadii&, const CornerRadii&) = default;

    private:
        std::array<double, 4> radii_{}, vertical_{}; ///< horizontal and vertical, clockwise from the top left corner
        std::array<bool, 4> percent_{}, verticalPercent_{};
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

    /// Distance of an image from a side of the region, in pixels or as a fraction of the free space.
    struct BackgroundPosition
    {
        double x = 0, y = 0;
        bool xAsPercentage = true, yAsPercentage = true;
        geometry::Side horizontalSide = geometry::Side::LEFT, verticalSide = geometry::Side::TOP;
        constexpr BackgroundPosition() = default;
        constexpr BackgroundPosition(double horizontal, double vertical, bool horizontalAsPercentage, bool verticalAsPercentage)
            : x(horizontal), y(vertical), xAsPercentage(horizontalAsPercentage), yAsPercentage(verticalAsPercentage)
        {
        }
        constexpr BackgroundPosition(geometry::Side sideX, double horizontal, bool horizontalAsPercentage, geometry::Side sideY, double vertical, bool verticalAsPercentage)
            : x(horizontal), y(vertical), xAsPercentage(horizontalAsPercentage), yAsPercentage(verticalAsPercentage), horizontalSide(sideX), verticalSide(sideY)
        {
        }
        static const BackgroundPosition DEFAULT, CENTER;
        [[nodiscard]] double getHorizontalPosition() const { return x; }
        [[nodiscard]] double getVerticalPosition() const { return y; }
        [[nodiscard]] bool isHorizontalAsPercentage() const { return xAsPercentage; }
        [[nodiscard]] bool isVerticalAsPercentage() const { return yAsPercentage; }
        /// LEFT or RIGHT
        [[nodiscard]] geometry::Side getHorizontalSide() const { return horizontalSide; }
        /// TOP or BOTTOM
        [[nodiscard]] geometry::Side getVerticalSide() const { return verticalSide; }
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
        template <std::same_as<BackgroundFill>... Fills>
            requires(sizeof...(Fills) > 1)
        explicit Background(Fills... fills) : fills_{std::move(fills)...}
        {
        }
        template <std::same_as<BackgroundImage>... Images>
            requires(sizeof...(Images) > 1)
        explicit Background(Images... images) : images_{std::move(images)...}
        {
        }
        explicit Background(std::vector<BackgroundFill> fills, std::vector<BackgroundImage> images = {}) : fills_(std::move(fills)), images_(std::move(images)) {}
        [[nodiscard]] static Background fill(paint::Paint paint) { return Background(BackgroundFill(std::move(paint))); }
        static const Background EMPTY;
        [[nodiscard]] const std::vector<BackgroundFill>& getFills() const { return fills_; }
        [[nodiscard]] const std::vector<BackgroundImage>& getImages() const { return images_; }
        [[nodiscard]] bool isEmpty() const { return fills_.empty() && images_.empty(); }
        /// How far the fills reach out of the region.
        [[nodiscard]] geometry::Insets getOutsets() const;
        /// Whether a fill depends on the size of the region because of its radii.
        [[nodiscard]] bool isFillPercentageBased() const;
        friend bool operator==(const Background&, const Background&) = default;

    private:
        std::vector<BackgroundFill> fills_;
        std::vector<BackgroundImage> images_;
    };
    inline const Background Background::EMPTY{};

    /// Widths of the four sides of a border, in pixels or as fractions of the size of the region or image.
    class BorderWidths
    {
    public:
        /// Of the widths of a BorderImage: as wide as the slice of the image.
        static constexpr double AUTO = -1;
        constexpr BorderWidths() : BorderWidths(1) {}
        constexpr explicit BorderWidths(double all) : BorderWidths(all, all, all, all) {}
        constexpr BorderWidths(double top, double right, double bottom, double left) : BorderWidths(top, right, bottom, left, false, false, false, false) {}
        constexpr BorderWidths(double top, double right, double bottom, double left, bool topAsPercentage, bool rightAsPercentage, bool bottomAsPercentage, bool leftAsPercentage)
            : widths_(top, right, bottom, left), percent_{topAsPercentage, rightAsPercentage, bottomAsPercentage, leftAsPercentage}
        {
        }
        static const BorderWidths DEFAULT, EMPTY, FULL;
        [[nodiscard]] constexpr double getTop() const { return widths_.getTop(); }
        [[nodiscard]] constexpr double getRight() const { return widths_.getRight(); }
        [[nodiscard]] constexpr double getBottom() const { return widths_.getBottom(); }
        [[nodiscard]] constexpr double getLeft() const { return widths_.getLeft(); }
        [[nodiscard]] constexpr bool isTopAsPercentage() const { return percent_[0]; }
        [[nodiscard]] constexpr bool isRightAsPercentage() const { return percent_[1]; }
        [[nodiscard]] constexpr bool isBottomAsPercentage() const { return percent_[2]; }
        [[nodiscard]] constexpr bool isLeftAsPercentage() const { return percent_[3]; }
        /// The numbers, whatever they mean.
        [[nodiscard]] constexpr const geometry::Insets& insets() const { return widths_; }
        /// The widths in pixels for an area of this size.
        [[nodiscard]] constexpr geometry::Insets insets(double width, double height) const
        {
            return {getTop() * (percent_[0] ? height : 1), getRight() * (percent_[1] ? width : 1), getBottom() * (percent_[2] ? height : 1), getLeft() * (percent_[3] ? width : 1)};
        }
        friend constexpr bool operator==(const BorderWidths&, const BorderWidths&) = default;

    private:
        geometry::Insets widths_;
        std::array<bool, 4> percent_{};
    };
    inline constexpr BorderWidths BorderWidths::DEFAULT{1};
    inline constexpr BorderWidths BorderWidths::EMPTY{0};
    inline constexpr BorderWidths BorderWidths::FULL{1, 1, 1, 1, true, true, true, true};

    /// How the line of a border is drawn. The dashes of DASHED and DOTTED are multiples of its width,
    /// those of other styles are pixels.
    class BorderStrokeStyle
    {
    public:
        /// @param type whether the line is inside the insets of the BorderStroke, outside or on the edge.
        BorderStrokeStyle(shape::StrokeType type, shape::StrokeLineJoin lineJoin, shape::StrokeLineCap lineCap, double miterLimit, double dashOffset, std::vector<double> dashArray)
            : type_(type), join_(lineJoin), cap_(lineCap), miterLimit_(miterLimit), dashOffset_(dashOffset), dashes_(std::move(dashArray))
        {
        }
        static const BorderStrokeStyle NONE, SOLID, DASHED, DOTTED;
        [[nodiscard]] shape::StrokeType getType() const { return type_; }
        [[nodiscard]] shape::StrokeLineJoin getLineJoin() const { return join_; }
        [[nodiscard]] shape::StrokeLineCap getLineCap() const { return cap_; }
        [[nodiscard]] double getMiterLimit() const { return miterLimit_; }
        [[nodiscard]] double getDashOffset() const { return dashOffset_; }
        [[nodiscard]] const std::vector<double>& getDashArray() const { return dashes_; }
        /// @internal Whether nothing is drawn, and the line for a width.
        [[nodiscard]] bool isNone() const { return kind_ == Kind::None; }
        [[nodiscard]] detail::StrokeStyle line(double width) const;
        /// @internal The same dashes with other details.
        [[nodiscard]] BorderStrokeStyle with(shape::StrokeType type, shape::StrokeLineJoin lineJoin, shape::StrokeLineCap lineCap, double miterLimit, double dashOffset) const
        {
            BorderStrokeStyle result(type, lineJoin, lineCap, miterLimit, dashOffset, dashes_);
            result.kind_ = kind_;
            return result;
        }
        friend bool operator==(const BorderStrokeStyle&, const BorderStrokeStyle&) = default;

    private:
        enum class Kind : unsigned char { None, Relative, Custom };
        BorderStrokeStyle(Kind kind, shape::StrokeLineCap cap, double miterLimit, std::vector<double> dashes)
            : BorderStrokeStyle(shape::StrokeType::INSIDE, shape::StrokeLineJoin::MITER, cap, miterLimit, 0, std::move(dashes))
        {
            kind_ = kind;
        }
        shape::StrokeType type_;
        shape::StrokeLineJoin join_;
        shape::StrokeLineCap cap_;
        double miterLimit_, dashOffset_;
        std::vector<double> dashes_;
        Kind kind_ = Kind::Custom;
    };
    inline const BorderStrokeStyle BorderStrokeStyle::NONE{Kind::None, shape::StrokeLineCap::BUTT, 0, {}};
    inline const BorderStrokeStyle BorderStrokeStyle::SOLID{Kind::Relative, shape::StrokeLineCap::BUTT, 10, {}};
    inline const BorderStrokeStyle BorderStrokeStyle::DASHED{Kind::Relative, shape::StrokeLineCap::BUTT, 10, {2, 1.4}};
    inline const BorderStrokeStyle BorderStrokeStyle::DOTTED{Kind::Relative, shape::StrokeLineCap::ROUND, 10, {0, 2}};

    /// One line around a region. Arrays hold the values of the top, right, bottom and left side.
    struct BorderStroke
    {
        BorderStroke(const paint::Paint& stroke, const BorderStrokeStyle& style, const CornerRadii& cornerRadii, const BorderWidths& strokeWidths, const geometry::Insets& strokeInsets = {})
            : BorderStroke(std::array{stroke, stroke, stroke, stroke}, std::array{style, style, style, style}, cornerRadii, strokeWidths, strokeInsets)
        {
        }
        BorderStroke(const paint::Paint& topStroke, const paint::Paint& rightStroke, const paint::Paint& bottomStroke, const paint::Paint& leftStroke, const BorderStrokeStyle& topStyle,
                     const BorderStrokeStyle& rightStyle, const BorderStrokeStyle& bottomStyle, const BorderStrokeStyle& leftStyle, const CornerRadii& cornerRadii,
                     const BorderWidths& strokeWidths, const geometry::Insets& strokeInsets = {})
            : BorderStroke(std::array{topStroke, rightStroke, bottomStroke, leftStroke}, std::array{topStyle, rightStyle, bottomStyle, leftStyle}, cornerRadii, strokeWidths, strokeInsets)
        {
        }
        BorderStroke(std::array<paint::Paint, 4> sides, std::array<BorderStrokeStyle, 4> sideStyles, const CornerRadii& cornerRadii, const BorderWidths& strokeWidths,
                     const geometry::Insets& strokeInsets = {})
            : paints(std::move(sides)), styles(std::move(sideStyles)), radii(cornerRadii), widths(strokeWidths), insets(strokeInsets)
        {
        }
        static const BorderWidths THIN, MEDIUM, THICK, DEFAULT_WIDTHS;
        [[nodiscard]] const paint::Paint& getTopStroke() const { return paints[0]; }
        [[nodiscard]] const paint::Paint& getRightStroke() const { return paints[1]; }
        [[nodiscard]] const paint::Paint& getBottomStroke() const { return paints[2]; }
        [[nodiscard]] const paint::Paint& getLeftStroke() const { return paints[3]; }
        [[nodiscard]] const BorderStrokeStyle& getTopStyle() const { return styles[0]; }
        [[nodiscard]] const BorderStrokeStyle& getRightStyle() const { return styles[1]; }
        [[nodiscard]] const BorderStrokeStyle& getBottomStyle() const { return styles[2]; }
        [[nodiscard]] const BorderStrokeStyle& getLeftStyle() const { return styles[3]; }
        [[nodiscard]] const CornerRadii& getRadii() const { return radii; }
        [[nodiscard]] const BorderWidths& getWidths() const { return widths; }
        [[nodiscard]] const geometry::Insets& getInsets() const { return insets; }
        /// Whether all sides have the same paint and style.
        [[nodiscard]] bool isStrokeUniform() const
        {
            return paints[0] == paints[1] && paints[1] == paints[2] && paints[2] == paints[3] && styles[0] == styles[1] && styles[1] == styles[2] && styles[2] == styles[3];
        }
        friend bool operator==(const BorderStroke&, const BorderStroke&) = default;
        std::array<paint::Paint, 4> paints;
        std::array<BorderStrokeStyle, 4> styles;
        CornerRadii radii;
        BorderWidths widths;
        geometry::Insets insets;
    };

    inline constexpr BorderWidths BorderStroke::THIN{1};
    inline constexpr BorderWidths BorderStroke::MEDIUM{3};
    inline constexpr BorderWidths BorderStroke::THICK{5};
    inline constexpr BorderWidths BorderStroke::DEFAULT_WIDTHS{1};

    enum class BorderRepeat { STRETCH, REPEAT, SPACE, ROUND };

    /// A border made of an image that is cut into nine parts. The corners are drawn once, the parts between
    /// them are stretched or repeated.
    struct BorderImage
    {
        /// @param imageWidths of the border @param imageSlices where the image is cut; fractions refer to its size
        /// @param fill whether the middle of the image is drawn too
        BorderImage(std::shared_ptr<image::Image> source, const BorderWidths& imageWidths, const geometry::Insets& imageInsets, const BorderWidths& imageSlices, bool fill, BorderRepeat horizontal,
                    BorderRepeat vertical)
            : image(std::move(source)), widths(imageWidths), insets(imageInsets), slices(imageSlices), filled(fill), repeatX(horizontal), repeatY(vertical)
        {
        }
        [[nodiscard]] const std::shared_ptr<image::Image>& getImage() const { return image; }
        [[nodiscard]] const BorderWidths& getWidths() const { return widths; }
        [[nodiscard]] const geometry::Insets& getInsets() const { return insets; }
        [[nodiscard]] const BorderWidths& getSlices() const { return slices; }
        [[nodiscard]] bool isFilled() const { return filled; }
        [[nodiscard]] BorderRepeat getRepeatX() const { return repeatX; }
        [[nodiscard]] BorderRepeat getRepeatY() const { return repeatY; }
        friend bool operator==(const BorderImage&, const BorderImage&) = default;
        std::shared_ptr<image::Image> image;
        BorderWidths widths;
        geometry::Insets insets;
        BorderWidths slices;
        bool filled;
        BorderRepeat repeatX, repeatY;
    };

    /// Lines and images around a region, in front of its background.
    class Border
    {
    public:
        Border() = default;
        explicit Border(BorderStroke stroke) : strokes_{std::move(stroke)} {}
        explicit Border(BorderImage image) : images_{std::move(image)} {}
        template <std::same_as<BorderStroke>... Strokes>
            requires(sizeof...(Strokes) > 1)
        explicit Border(Strokes... strokes) : strokes_{std::move(strokes)...}
        {
        }
        template <std::same_as<BorderImage>... Images>
            requires(sizeof...(Images) > 1)
        explicit Border(Images... images) : images_{std::move(images)...}
        {
        }
        explicit Border(std::vector<BorderStroke> strokes, std::vector<BorderImage> images = {}) : strokes_(std::move(strokes)), images_(std::move(images)) {}
        [[nodiscard]] static Border stroke(const paint::Paint& paint) { return Border(BorderStroke(paint, BorderStrokeStyle::SOLID, {}, BorderWidths(1))); }
        static const Border EMPTY;
        [[nodiscard]] const std::vector<BorderStroke>& getStrokes() const { return strokes_; }
        [[nodiscard]] const std::vector<BorderImage>& getImages() const { return images_; }
        [[nodiscard]] bool isEmpty() const { return strokes_.empty() && images_.empty(); }
        /// Space the border takes inside the region. As in JavaFX, fractions count as if they were pixels.
        [[nodiscard]] geometry::Insets getInsets() const;
        /// How far it reaches out of the region.
        [[nodiscard]] geometry::Insets getOutsets() const;
        friend bool operator==(const Border&, const Border&) = default;

    private:
        std::vector<BorderStroke> strokes_;
        std::vector<BorderImage> images_;
    };
    inline const Border Border::EMPTY{};
}
