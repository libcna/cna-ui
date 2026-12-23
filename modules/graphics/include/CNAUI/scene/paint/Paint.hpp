// SPDX-License-Identifier: MIT
#pragma once

#include <concepts>
#include <memory>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "CNAUI/scene/paint/Color.hpp"

namespace cnaui::scene::image
{
    class Image;
}

namespace cnaui::scene::paint
{
    enum class CycleMethod { NO_CYCLE, REFLECT, REPEAT };

    /// One color of a gradient at an offset; the gradient holds the offset to 0..1 (a Stop keeps what it is given).
    struct Stop
    {
        Stop(double stopOffset, const Color& stopColor);
        [[nodiscard]] double getOffset() const { return offset; }
        [[nodiscard]] const Color& getColor() const { return color; }
        /// "0xff0000ff 50.0%"
        [[nodiscard]] std::string toString() const;
        friend bool operator==(const Stop&, const Stop&) = default;
        double offset;
        Color color;
    };

    /// Sorted stops that cover the whole range from 0 to 1.
    [[nodiscard]] std::vector<Stop> normalizeStops(std::vector<Stop> stops);
    [[nodiscard]] Color colorAt(const std::vector<Stop>& stops, double t);

    class LinearGradient
    {
    public:
        /// With @p proportional the coordinates are fractions of the painted shape's bounds.
        LinearGradient(double startX, double startY, double endX, double endY, bool proportional, CycleMethod cycleMethod, std::vector<Stop> stops);
        template <std::same_as<Stop>... Stops>
            requires(sizeof...(Stops) > 0)
        LinearGradient(double startX, double startY, double endX, double endY, bool proportional, CycleMethod cycleMethod, Stops... stops)
            : LinearGradient(startX, startY, endX, endY, proportional, cycleMethod, std::vector<Stop>{std::move(stops)...})
        {
        }
        [[nodiscard]] double getStartX() const { return startX_; }
        [[nodiscard]] double getStartY() const { return startY_; }
        [[nodiscard]] double getEndX() const { return endX_; }
        [[nodiscard]] double getEndY() const { return endY_; }
        [[nodiscard]] bool isProportional() const { return proportional_; }
        [[nodiscard]] CycleMethod getCycleMethod() const { return cycle_; }
        [[nodiscard]] const std::vector<Stop>& getStops() const { return stops_; }
        /// Whether nothing behind it shows through.
        [[nodiscard]] bool isOpaque() const;
        /// A text that Paint::valueOf() reads: "linear-gradient(from 0.0% 0.0% to 100.0% 0.0%, 0xff0000ff 0.0%, 0x0000ffff 100.0%)"
        [[nodiscard]] std::string toString() const;
        friend bool operator==(const LinearGradient&, const LinearGradient&) = default;

    private:
        double startX_, startY_, endX_, endY_;
        bool proportional_;
        CycleMethod cycle_;
        std::vector<Stop> stops_;
    };

    class RadialGradient
    {
    public:
        RadialGradient(double focusAngle, double focusDistance, double centerX, double centerY, double radius, bool proportional,
                       CycleMethod cycleMethod, std::vector<Stop> stops);
        template <std::same_as<Stop>... Stops>
            requires(sizeof...(Stops) > 0)
        RadialGradient(double focusAngle, double focusDistance, double centerX, double centerY, double radius, bool proportional, CycleMethod cycleMethod, Stops... stops)
            : RadialGradient(focusAngle, focusDistance, centerX, centerY, radius, proportional, cycleMethod, std::vector<Stop>{std::move(stops)...})
        {
        }
        [[nodiscard]] double getFocusAngle() const { return focusAngle_; }
        [[nodiscard]] double getFocusDistance() const { return focusDistance_; }
        [[nodiscard]] double getCenterX() const { return centerX_; }
        [[nodiscard]] double getCenterY() const { return centerY_; }
        [[nodiscard]] double getRadius() const { return radius_; }
        [[nodiscard]] bool isProportional() const { return proportional_; }
        [[nodiscard]] CycleMethod getCycleMethod() const { return cycle_; }
        [[nodiscard]] const std::vector<Stop>& getStops() const { return stops_; }
        /// Whether nothing behind it shows through.
        [[nodiscard]] bool isOpaque() const;
        /// A text that Paint::valueOf() reads: "radial-gradient(focus-angle 45.0deg, focus-distance 30.0% , center 50.0% 50.0%, radius 70.0%, ...)"
        [[nodiscard]] std::string toString() const;
        friend bool operator==(const RadialGradient&, const RadialGradient&) = default;

    private:
        double focusAngle_, focusDistance_, centerX_, centerY_, radius_;
        bool proportional_;
        CycleMethod cycle_;
        std::vector<Stop> stops_;
    };

    /// Fills with a repeated image. A width or height of 0 means the image's own size.
    class ImagePattern
    {
    public:
        explicit ImagePattern(std::shared_ptr<image::Image> image) : ImagePattern(std::move(image), 0, 0, 1, 1, true) {}
        ImagePattern(std::shared_ptr<image::Image> image, double x, double y, double width, double height, bool proportional)
            : image_(std::move(image)), x_(x), y_(y), width_(width), height_(height), proportional_(proportional)
        {
        }
        [[nodiscard]] const std::shared_ptr<image::Image>& getImage() const { return image_; }
        [[nodiscard]] double getX() const { return x_; }
        [[nodiscard]] double getY() const { return y_; }
        [[nodiscard]] double getWidth() const { return width_; }
        [[nodiscard]] double getHeight() const { return height_; }
        [[nodiscard]] bool isProportional() const { return proportional_; }
        /// Whether nothing behind it shows through.
        [[nodiscard]] bool isOpaque() const;
        friend bool operator==(const ImagePattern&, const ImagePattern&) = default;

    private:
        std::shared_ptr<image::Image> image_;
        double x_, y_, width_, height_;
        bool proportional_;
    };

    /// What an area is filled with. JavaFX's abstract class is a value here that converts from
    /// Color and the gradients; the default-constructed Paint paints nothing (Java's null).
    class Paint
    {
    public:
        Paint() = default;
        Paint(std::nullptr_t) {} // NOLINT(google-explicit-constructor)
        Paint(const Color& color) : value_(color) {} // NOLINT(google-explicit-constructor)
        Paint(LinearGradient gradient) : value_(std::make_shared<const LinearGradient>(std::move(gradient))) {} // NOLINT
        Paint(RadialGradient gradient) : value_(std::make_shared<const RadialGradient>(std::move(gradient))) {} // NOLINT
        Paint(ImagePattern pattern) : value_(std::make_shared<const ImagePattern>(std::move(pattern))) {} // NOLINT
        /// Parses a color, linear-gradient(...) or radial-gradient(...).
        [[nodiscard]] static Paint valueOf(std::string_view text);

        /// False for "paints nothing", which includes fully transparent colors.
        [[nodiscard]] bool isVisible() const;
        [[nodiscard]] bool isOpaque() const;
        [[nodiscard]] bool isNull() const { return std::holds_alternative<std::monostate>(value_); }
        [[nodiscard]] const Color* asColor() const { return std::get_if<Color>(&value_); }
        [[nodiscard]] const LinearGradient* asLinearGradient() const { return pointee<LinearGradient>(); }
        [[nodiscard]] const RadialGradient* asRadialGradient() const { return pointee<RadialGradient>(); }
        [[nodiscard]] const ImagePattern* asImagePattern() const { return pointee<ImagePattern>(); }
        /// The text of the color or of the gradient; "null" for no paint and "ImagePattern" for a pattern.
        [[nodiscard]] std::string toString() const;
        friend bool operator==(const Paint& a, const Paint& b);

    private:
        template <typename T>
        [[nodiscard]] const T* pointee() const
        {
            const auto* pointer = std::get_if<std::shared_ptr<const T>>(&value_);
            return pointer ? pointer->get() : nullptr;
        }
        std::variant<std::monostate, Color, std::shared_ptr<const LinearGradient>, std::shared_ptr<const RadialGradient>, std::shared_ptr<const ImagePattern>> value_;
    };
}
