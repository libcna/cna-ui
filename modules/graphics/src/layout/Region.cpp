// SPDX-License-Identifier: MIT
#include "CNAUI/scene/layout/Region.hpp"

#include <algorithm>
#include <cmath>

#include "CNAUI/scene/shape/SVGPath.hpp"
#include "CNAUI/detail/UiHost.hpp"
#include "CNAUI/detail/render/SvgPath.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/stage/Window.hpp"

namespace cnaui::scene::layout
{
    using css::CssValue;
    using css::StyleOrigin;
    using geometry::HPos;
    using geometry::Insets;
    using geometry::VPos;

    detail::Corners CornerRadii::corners(double width, double height) const
    {
        detail::Corners c;
        for (std::size_t i = 0; i < 4; ++i)
        {
            c.rx[i] = percent_ ? radii_[i] * width : radii_[i];
            c.ry[i] = percent_ ? radii_[i] * height : radii_[i];
        }
        return c;
    }

    Insets Border::getInsets() const
    {
        double top = 0, right = 0, bottom = 0, left = 0;
        for (const auto& s : strokes_)
        {
            if (s.style == BorderStrokeStyle::NONE)
                continue;
            top = std::max(top, s.insets.getTop() + s.widths.getTop());
            right = std::max(right, s.insets.getRight() + s.widths.getRight());
            bottom = std::max(bottom, s.insets.getBottom() + s.widths.getBottom());
            left = std::max(left, s.insets.getLeft() + s.widths.getLeft());
        }
        return {top, right, bottom, left};
    }

    // ---- CSS ----------------------------------------------------------------------------------

    namespace
    {
        /// The layers of one declaration of a composite property. Missing layers repeat the last one.
        template <typename T, typename Convert>
        std::vector<T> readLayers(const css::StyleLookup& styles, css::NameId name, std::optional<StyleOrigin>& origin, Convert convert)
        {
            std::vector<T> result;
            const auto found = styles.find(name, false);
            if (!found)
                return result;
            origin = origin ? std::max(*origin, found->origin) : found->origin;
            for (const auto* layer : found->value.layers())
                if (auto value = convert(*layer))
                    result.push_back(std::move(*value));
            return result;
        }
        template <typename T>
        T layer(const std::vector<T>& layers, std::size_t i, T fallback)
        {
            return layers.empty() ? fallback : layers[std::min(i, layers.size() - 1)];
        }

        std::optional<CornerRadii> toRadii(const CssValue& value, const css::Units& units)
        {
            std::vector<double> n;
            bool percent = false;
            for (const auto* part : value.parts())
            {
                if (part->kind == CssValue::Kind::Slash)
                    break; // separate vertical radii are not supported
                bool p = false;
                const auto size = css::toSize(*part, units, &p);
                if (!size)
                    return std::nullopt;
                percent = percent || p;
                n.push_back(*size);
            }
            if (n.empty() || n.size() > 4)
                return std::nullopt;
            const double a = n[0], b = n.size() > 1 ? n[1] : a, c = n.size() > 2 ? n[2] : a, d = n.size() > 3 ? n[3] : b;
            return CornerRadii(a, b, c, d, percent);
        }

        using BackgroundRead = std::optional<std::pair<Background, StyleOrigin>>;
        BackgroundRead readBackground(const css::StyleLookup& styles, const Background&)
        {
            static const css::NameId colorName = css::nameId("-fx-background-color"), radiusName = css::nameId("-fx-background-radius"),
                                     insetsName = css::nameId("-fx-background-insets"), imageName = css::nameId("-fx-background-image"),
                                     repeatName = css::nameId("-fx-background-repeat"), positionName = css::nameId("-fx-background-position"),
                                     sizeName = css::nameId("-fx-background-size");
            const auto& units = styles.units();
            std::optional<StyleOrigin> origin;
            const auto paints = readLayers<paint::Paint>(styles, colorName, origin, [&](const CssValue& v) { return css::toPaint(v, units); });
            const auto images = readLayers<std::shared_ptr<image::Image>>(styles, imageName, origin, [&](const CssValue& v) -> std::optional<std::shared_ptr<image::Image>> {
                if (v.kind != CssValue::Kind::Url && v.kind != CssValue::Kind::String)
                    return std::nullopt;
                static std::map<std::string, std::weak_ptr<image::Image>> loaded;
                auto& entry = loaded[v.text];
                auto image = entry.lock();
                if (!image)
                    entry = image = std::make_shared<image::Image>(v.text);
                return image;
            });
            if (!origin)
                return std::nullopt;
            const auto radii = readLayers<CornerRadii>(styles, radiusName, origin, [&](const CssValue& v) { return toRadii(v, units); });
            const auto insets = readLayers<Insets>(styles, insetsName, origin, [&](const CssValue& v) { return css::StyleConverter<Insets>::convert(v, units); });
            std::vector<BackgroundFill> fills;
            for (std::size_t i = 0; i < paints.size(); ++i)
                if (paints[i].isVisible())
                    fills.emplace_back(paints[i], layer(radii, i, CornerRadii()), layer(insets, i, Insets()));
            std::vector<BackgroundImage> pictures;
            if (!images.empty())
            {
                using Repeat = std::pair<BackgroundRepeat, BackgroundRepeat>;
                const auto repeats = readLayers<Repeat>(styles, repeatName, origin, [](const CssValue& v) -> std::optional<Repeat> {
                    static constexpr std::pair<std::string_view, BackgroundRepeat> names[] = {{"repeat", BackgroundRepeat::REPEAT}, {"space", BackgroundRepeat::SPACE},
                                                                                              {"round", BackgroundRepeat::ROUND}, {"no-repeat", BackgroundRepeat::NO_REPEAT},
                                                                                              {"stretch", BackgroundRepeat::NO_REPEAT}};
                    if (v.isIdentifier("repeat-x"))
                        return Repeat(BackgroundRepeat::REPEAT, BackgroundRepeat::NO_REPEAT);
                    if (v.isIdentifier("repeat-y"))
                        return Repeat(BackgroundRepeat::NO_REPEAT, BackgroundRepeat::REPEAT);
                    const auto parts = v.parts();
                    const auto x = css::toEnum<BackgroundRepeat>(*parts.front(), names), y = css::toEnum<BackgroundRepeat>(*parts.back(), names);
                    return x && y ? std::optional(Repeat(*x, *y)) : std::nullopt;
                });
                const auto positions = readLayers<BackgroundPosition>(styles, positionName, origin, [&](const CssValue& v) -> std::optional<BackgroundPosition> {
                    BackgroundPosition result = BackgroundPosition::CENTER;
                    int count = 0;
                    for (const auto* part : v.parts())
                    {
                        bool percent = false;
                        if (part->isIdentifier("left") || part->isIdentifier("right"))
                            result.x = part->text == "right" ? 1 : 0;
                        else if (part->isIdentifier("top") || part->isIdentifier("bottom"))
                            result.y = part->text == "bottom" ? 1 : 0;
                        else if (part->isIdentifier("center"))
                            ;
                        else if (const auto size = css::toSize(*part, units, &percent))
                            (count == 0 ? result.x : result.y) = *size, (count == 0 ? result.xAsPercentage : result.yAsPercentage) = percent;
                        else
                            return std::nullopt;
                        ++count;
                    }
                    return result;
                });
                const auto sizes = readLayers<BackgroundSize>(styles, sizeName, origin, [&](const CssValue& v) -> std::optional<BackgroundSize> {
                    BackgroundSize result;
                    if (v.isIdentifier("cover"))
                        result.cover = true;
                    else if (v.isIdentifier("contain"))
                        result.contain = true;
                    else if (v.isIdentifier("stretch"))
                        result = {1, 1, true, true, false, false};
                    else
                    {
                        const auto parts = v.parts();
                        if (const auto w = css::toSize(*parts[0], units, &result.widthAsPercentage))
                            result.width = *w;
                        if (parts.size() > 1)
                            if (const auto h = css::toSize(*parts[1], units, &result.heightAsPercentage))
                                result.height = *h;
                    }
                    return result;
                });
                for (std::size_t i = 0; i < images.size(); ++i)
                {
                    const auto [x, y] = layer(repeats, i, Repeat(BackgroundRepeat::REPEAT, BackgroundRepeat::REPEAT));
                    pictures.push_back({images[i], x, y, layer(positions, i, BackgroundPosition::DEFAULT), layer(sizes, i, BackgroundSize::DEFAULT)});
                }
            }
            return std::pair(Background(std::move(fills), std::move(pictures)), *origin);
        }

        std::optional<std::pair<Border, StyleOrigin>> readBorder(const css::StyleLookup& styles, const Border&)
        {
            static const css::NameId colorName = css::nameId("-fx-border-color"), widthName = css::nameId("-fx-border-width"), radiusName = css::nameId("-fx-border-radius"),
                                     insetsName = css::nameId("-fx-border-insets"), styleName = css::nameId("-fx-border-style");
            const auto& units = styles.units();
            std::optional<StyleOrigin> origin;
            using Sides = std::array<paint::Paint, 4>;
            const auto paints = readLayers<Sides>(styles, colorName, origin, [&](const CssValue& v) -> std::optional<Sides> {
                std::vector<paint::Paint> p;
                for (const auto* part : v.parts())
                    if (auto paint = css::toPaint(*part, units))
                        p.push_back(*paint);
                if (p.empty())
                    return std::nullopt;
                const auto& right = p.size() > 1 ? p[1] : p[0];
                return Sides{p[0], right, p.size() > 2 ? p[2] : p[0], p.size() > 3 ? p[3] : right};
            });
            if (!origin)
                return std::nullopt;
            const auto widths = readLayers<Insets>(styles, widthName, origin, [&](const CssValue& v) { return css::StyleConverter<Insets>::convert(v, units); });
            const auto radii = readLayers<CornerRadii>(styles, radiusName, origin, [&](const CssValue& v) { return toRadii(v, units); });
            const auto insets = readLayers<Insets>(styles, insetsName, origin, [&](const CssValue& v) { return css::StyleConverter<Insets>::convert(v, units); });
            const auto lines = readLayers<BorderStrokeStyle>(styles, styleName, origin, [](const CssValue& v) {
                static constexpr std::pair<std::string_view, BorderStrokeStyle> names[] = {{"none", BorderStrokeStyle::NONE}, {"solid", BorderStrokeStyle::SOLID},
                                                                                           {"dashed", BorderStrokeStyle::DASHED}, {"dotted", BorderStrokeStyle::DOTTED}};
                return css::toEnum<BorderStrokeStyle>(*v.parts().front(), names);
            });
            std::vector<BorderStroke> strokes;
            for (std::size_t i = 0; i < paints.size(); ++i)
            {
                const Insets w = layer(widths, i, Insets(1));
                strokes.emplace_back(paints[i], layer(lines, i, BorderStrokeStyle::SOLID), layer(radii, i, CornerRadii()),
                                     BorderWidths(w.getTop(), w.getRight(), w.getBottom(), w.getLeft()), layer(insets, i, Insets()));
            }
            return std::pair(Border(std::move(strokes)), *origin);
        }
    }

    namespace
    {
        using ShapeRead = std::optional<std::pair<std::shared_ptr<shape::Shape>, StyleOrigin>>;
        ShapeRead readShape(const css::StyleLookup& styles, const std::shared_ptr<shape::Shape>&)
        {
            static const css::NameId name = css::nameId("-fx-shape");
            const auto found = styles.find(name, false);
            if (!found)
                return std::nullopt;
            const auto path = css::StyleConverter<std::string>::convert(found->value, styles.units());
            if (!path || path->empty())
                return std::pair(std::shared_ptr<shape::Shape>(), found->origin);
            static std::map<std::string, std::weak_ptr<shape::Shape>> known; // many arrows, few forms
            auto& entry = known[*path];
            auto shape = entry.lock();
            if (!shape)
            {
                auto svg = std::make_shared<shape::SVGPath>();
                svg->setContent(*path);
                entry = shape = svg;
            }
            return std::pair(shape, found->origin);
        }
    }

    Region::Region()
        : width_(this, "width", 0.0), height_(this, "height", 0.0), padding_(this, this, "padding", "-fx-padding", Insets(), [this] { sizeChanged(); }),
          background_(this, this, "background", "-fx-background-color", Background(), css::StyleableProperty<Background>::Reader(readBackground), [this] { geometryChanged(false); }),
          border_(this, this, "border", "-fx-border-color", Border(), css::StyleableProperty<Border>::Reader(readBorder),
                  [this] {
                      geometryChanged(false);
                      sizeChanged();
                  }),
          minWidth_(this, this, "minWidth", "-fx-min-width", USE_COMPUTED_SIZE, [this] { sizeChanged(); }),
          minHeight_(this, this, "minHeight", "-fx-min-height", USE_COMPUTED_SIZE, [this] { sizeChanged(); }),
          prefWidth_(this, this, "prefWidth", "-fx-pref-width", USE_COMPUTED_SIZE, [this] { sizeChanged(); }),
          prefHeight_(this, this, "prefHeight", "-fx-pref-height", USE_COMPUTED_SIZE, [this] { sizeChanged(); }),
          maxWidth_(this, this, "maxWidth", "-fx-max-width", USE_COMPUTED_SIZE, [this] { sizeChanged(); }),
          maxHeight_(this, this, "maxHeight", "-fx-max-height", USE_COMPUTED_SIZE, [this] { sizeChanged(); }),
          snapToPixel_(this, this, "snapToPixel", "-fx-snap-to-pixel", true, [this] { requestLayout(); }),
          shape_(this, this, "shape", "-fx-shape", nullptr, css::StyleableProperty<std::shared_ptr<shape::Shape>>::Reader(readShape), [this] { shapeSet(); }),
          scaleShape_(this, this, "scaleShape", "-fx-scale-shape", true, [this] { requestRepaint(); }),
          centerShape_(this, this, "centerShape", "-fx-position-shape", true, [this] { requestRepaint(); })
    {
        setPickOnBounds(true);
    }

    void Region::shapeSet()
    {
        shapeWatch_ = {};
        outline_ = {};
        if (const auto& shape = getShape())
        {
            const auto take = [this, raw = shape.get()] {
                (void)raw->getBoundsInLocal(); // so that the next change is reported too
                outline_ = raw->clipOutline();
                requestRepaint();
            };
            take();
            shapeWatch_ = shape->boundsInLocalProperty().subscribe(take);
        }
        requestRepaint();
    }

    detail::Path2D Region::placedOutline(const Bounds& area) const
    {
        const Bounds o = outline_.bounds();
        const double sx = isScaleShape() && o.getWidth() > 0 ? area.getWidth() / o.getWidth() : 1, sy = isScaleShape() && o.getHeight() > 0 ? area.getHeight() / o.getHeight() : 1;
        const auto scaled = transform::Matrix::scaling(sx, sy);
        detail::Path2D result;
        if (isCenterShape())
            result.append(outline_, transform::Matrix::translation(area.getCenterX(), area.getCenterY()) * scaled * transform::Matrix::translation(-o.getCenterX(), -o.getCenterY()));
        else if (isScaleShape())
            result.append(outline_, transform::Matrix::translation(area.getMinX(), area.getMinY()) * scaled * transform::Matrix::translation(-o.getMinX(), -o.getMinY()));
        else
            result = outline_;
        return result;
    }

    void Region::setMinSize(double width, double height)
    {
        setMinWidth(width);
        setMinHeight(height);
    }
    void Region::setPrefSize(double width, double height)
    {
        setPrefWidth(width);
        setPrefHeight(height);
    }
    void Region::setMaxSize(double width, double height)
    {
        setMaxWidth(width);
        setMaxHeight(height);
    }

    void Region::resize(double width, double height)
    {
        if (width == getWidth() && height == getHeight())
            return;
        width_.store(width);
        height_.store(height);
        geometryChanged();
        requestLayout();
    }

    // ---- Sizes --------------------------------------------------------------------------------

    double Region::snapSize(double value) const
    {
        if (!isSnapToPixel())
            return value;
        const auto* scene = getScene();
        const double scale = scene != nullptr && scene->getWindow() != nullptr && scene->getWindow()->host() != nullptr ? scene->getWindow()->host()->scale() : 1;
        return std::ceil(value * scale - 1e-6) / scale;
    }
    double Region::snapSpace(double value) const
    {
        if (!isSnapToPixel())
            return value;
        const auto* scene = getScene();
        const double scale = scene != nullptr && scene->getWindow() != nullptr && scene->getWindow()->host() != nullptr ? scene->getWindow()->host()->scale() : 1;
        return std::floor(value * scale + 0.5) / scale;
    }

    double Region::minWidth(double height) const
    {
        const double wanted = getMinWidth();
        return wanted == USE_COMPUTED_SIZE ? Parent::minWidth(height) : wanted == USE_PREF_SIZE ? prefWidth(height) : wanted;
    }
    double Region::minHeight(double width) const
    {
        const double wanted = getMinHeight();
        return wanted == USE_COMPUTED_SIZE ? Parent::minHeight(width) : wanted == USE_PREF_SIZE ? prefHeight(width) : wanted;
    }
    double Region::prefWidth(double height) const { return getPrefWidth() == USE_COMPUTED_SIZE ? Parent::prefWidth(height) : getPrefWidth(); }
    double Region::prefHeight(double width) const { return getPrefHeight() == USE_COMPUTED_SIZE ? Parent::prefHeight(width) : getPrefHeight(); }
    double Region::maxWidth(double height) const
    {
        const double wanted = getMaxWidth();
        return wanted == USE_COMPUTED_SIZE ? computeMaxWidth(height) : wanted == USE_PREF_SIZE ? prefWidth(height) : wanted;
    }
    double Region::maxHeight(double width) const
    {
        const double wanted = getMaxHeight();
        return wanted == USE_COMPUTED_SIZE ? computeMaxHeight(width) : wanted == USE_PREF_SIZE ? prefHeight(width) : wanted;
    }

    double Region::computeMinWidth(double) const { return snappedLeftInset() + snappedRightInset(); }
    double Region::computeMinHeight(double) const { return snappedTopInset() + snappedBottomInset(); }
    double Region::computePrefWidth(double height) const
    {
        return getChildren().isEmpty() ? snappedLeftInset() + snappedRightInset() : snappedLeftInset() + snapSize(Parent::computePrefWidth(height)) + snappedRightInset();
    }
    double Region::computePrefHeight(double width) const
    {
        return getChildren().isEmpty() ? snappedTopInset() + snappedBottomInset() : snappedTopInset() + snapSize(Parent::computePrefHeight(width)) + snappedBottomInset();
    }

    namespace
    {
        double horizontal(const Insets& m) { return m.getLeft() + m.getRight(); }
        double vertical(const Insets& m) { return m.getTop() + m.getBottom(); }
        double limited(double value, double low, double high) { return std::max(low, std::min(value, high)); }
        using Bias = geometry::Orientation;
    }

    double Region::areaMinWidth(const Node& child, const Insets& m, double height, bool fillHeight)
    {
        double h = -1;
        if (height >= 0 && child.isResizable() && child.getContentBias() == Bias::VERTICAL)
            h = limited(fillHeight ? height - vertical(m) : child.prefHeight(-1), child.minHeight(-1), child.maxHeight(-1));
        return horizontal(m) + std::ceil(child.minWidth(h) - 1e-6);
    }
    double Region::areaMinHeight(const Node& child, const Insets& m, double width, bool fillWidth)
    {
        double w = -1;
        if (child.isResizable() && child.getContentBias() == Bias::HORIZONTAL)
            w = limited(width >= 0 && fillWidth ? width - horizontal(m) : width >= 0 ? std::min(width - horizontal(m), child.prefWidth(-1)) : child.prefWidth(-1), child.minWidth(-1), child.maxWidth(-1));
        return vertical(m) + std::ceil(child.minHeight(w) - 1e-6);
    }
    double Region::areaPrefWidth(const Node& child, const Insets& m, double height, bool fillHeight)
    {
        double h = -1;
        if (height >= 0 && child.isResizable() && child.getContentBias() == Bias::VERTICAL)
            h = limited(fillHeight ? height - vertical(m) : child.prefHeight(-1), child.minHeight(-1), child.maxHeight(-1));
        return horizontal(m) + std::ceil(limited(child.prefWidth(h), child.minWidth(h), child.maxWidth(h)) - 1e-6);
    }
    double Region::areaPrefHeight(const Node& child, const Insets& m, double width, bool fillWidth)
    {
        double w = -1;
        if (child.isResizable() && child.getContentBias() == Bias::HORIZONTAL)
            w = limited(width >= 0 && fillWidth ? width - horizontal(m) : width >= 0 ? std::min(width - horizontal(m), child.prefWidth(-1)) : child.prefWidth(-1), child.minWidth(-1), child.maxWidth(-1));
        return vertical(m) + std::ceil(limited(child.prefHeight(w), child.minHeight(w), child.maxHeight(w)) - 1e-6);
    }
    double Region::areaMaxWidth(const Node& child, const Insets& m, double height)
    {
        const double value = child.maxWidth(child.getContentBias() == Bias::VERTICAL ? height : -1);
        return value >= MAX_VALUE ? MAX_VALUE : horizontal(m) + std::max(value, child.minWidth(-1));
    }
    double Region::areaMaxHeight(const Node& child, const Insets& m, double width)
    {
        const double value = child.maxHeight(child.getContentBias() == Bias::HORIZONTAL ? width : -1);
        return value >= MAX_VALUE ? MAX_VALUE : vertical(m) + std::max(value, child.minHeight(-1));
    }

    void Region::positionInArea(Node& child, double x, double y, double width, double height, double baseline, const Insets& m, HPos hpos, VPos vpos, bool snap)
    {
        const Bounds& b = child.getLayoutBounds();
        const double w = std::max(0.0, b.getWidth()), h = std::max(0.0, b.getHeight());
        const double freeX = width - horizontal(m) - w, freeY = height - vertical(m) - h;
        double px = x + m.getLeft() + (hpos == HPos::CENTER ? freeX / 2 : hpos == HPos::RIGHT ? freeX : 0);
        double py = y + m.getTop();
        if (vpos == VPos::CENTER)
            py += freeY / 2;
        else if (vpos == VPos::BOTTOM)
            py += freeY;
        else if (vpos == VPos::BASELINE)
        {
            const double offset = child.getBaselineOffset();
            py = y + baseline - (offset == BASELINE_OFFSET_SAME_AS_HEIGHT ? h : offset);
        }
        if (snap)
        {
            px = std::floor(px + 0.5);
            py = std::floor(py + 0.5);
        }
        child.relocate(px, py);
    }

    void Region::layoutInArea(Node& child, double x, double y, double width, double height, double baseline, const Insets& m, bool fillWidth, bool fillHeight, HPos hpos, VPos vpos, bool snap)
    {
        if (child.isResizable())
        {
            const double innerW = std::max(0.0, width - horizontal(m)), innerH = std::max(0.0, height - vertical(m));
            const auto up = [snap](double v) { return snap ? std::ceil(v - 1e-6) : v; };
            double w = 0, h = 0;
            if (child.getContentBias() == Bias::VERTICAL)
            {
                h = limited(fillHeight ? innerH : std::min(innerH, up(child.prefHeight(-1))), child.minHeight(-1), child.maxHeight(-1));
                w = limited(fillWidth ? innerW : std::min(innerW, up(child.prefWidth(h))), child.minWidth(h), child.maxWidth(h));
            }
            else
            {
                w = limited(fillWidth ? innerW : std::min(innerW, up(child.prefWidth(-1))), child.minWidth(-1), child.maxWidth(-1));
                const double given = child.getContentBias() == Bias::HORIZONTAL ? w : -1;
                h = limited(fillHeight ? innerH : std::min(innerH, up(child.prefHeight(given))), child.minHeight(given), child.maxHeight(given));
            }
            child.resize(up(w), up(h));
        }
        positionInArea(child, x, y, width, height, baseline, m, hpos, vpos, snap);
    }

    // ---- Appearance ---------------------------------------------------------------------------

    Node::Bounds Region::computeContentBounds() const
    {
        double top = 0, right = 0, bottom = 0, left = 0;
        const auto extend = [&](const Insets& i) {
            top = std::max(top, -i.getTop());
            right = std::max(right, -i.getRight());
            bottom = std::max(bottom, -i.getBottom());
            left = std::max(left, -i.getLeft());
        };
        for (const auto& fill : getBackground().getFills())
            extend(fill.insets);
        for (const auto& stroke : getBorder().getStrokes())
            extend(stroke.insets);
        return Bounds(-left, -top, getWidth() + left + right, getHeight() + top + bottom).united(childBounds());
    }

    bool Region::contains(double x, double y) const
    {
        const Bounds area(0, 0, getWidth(), getHeight());
        if (!area.contains(x, y))
            return false;
        if (isPickOnBounds())
            return true;
        for (const auto& fill : getBackground().getFills())
        {
            detail::Path2D path;
            const auto& i = fill.insets;
            path.addRoundRect({i.getLeft(), i.getTop(), getWidth() - horizontal(i), getHeight() - vertical(i)}, fill.radii.getTopLeft(), fill.radii.getTopLeft());
            if (path.contains(x, y))
                return true;
        }
        return !getBackground().getImages().empty();
    }

    detail::Path2D Region::clipOutline() const
    {
        detail::Path2D path;
        const auto& fills = getBackground().getFills();
        const double r = fills.empty() ? 0 : fills.front().radii.getTopLeft();
        path.addRoundRect({0, 0, getWidth(), getHeight()}, r, r);
        return path;
    }

    std::optional<double> Region::shadowCorner() const
    {
        // Of the outermost visible fill, if it has the size of the region and hides all that is below.
        if (getShape() || !getBorder().getStrokes().empty())
            return std::nullopt;
        for (const auto& fill : getBackground().getFills())
            if (fill.fill.isVisible())
            {
                const auto* color = fill.fill.asColor();
                const double corner = fill.radii.getTopLeft();
                if (color == nullptr || color->getOpacity() < 1 || fill.insets != Insets() || fill.radii != CornerRadii(corner))
                    return std::nullopt;
                return corner;
            }
        return std::nullopt;
    }

    bool Region::paintsOverlapping() const
    {
        const auto own = std::ranges::count_if(getBackground().getFills(), [](const auto& fill) { return fill.fill.isVisible(); }) + std::ssize(getBackground().getImages()) +
                         std::ssize(getBorder().getStrokes());
        const bool children = std::ranges::any_of(childNodes(), [](const NodePtr& child) { return child->isVisible(); });
        return own > 1 || (own == 1 && children) || Parent::paintsOverlapping();
    }

    namespace
    {
        void paintImage(detail::Painter& painter, const BackgroundImage& b, double width, double height)
        {
            if (!b.image || b.image->isError() || width <= 0 || height <= 0)
                return;
            const double iw = b.image->getWidth(), ih = b.image->getHeight();
            double w = iw, h = ih;
            if (b.size.contain || b.size.cover)
            {
                const double sx = width / iw, sy = height / ih, s = b.size.contain ? std::min(sx, sy) : std::max(sx, sy);
                w = iw * s;
                h = ih * s;
            }
            else
            {
                const bool autoW = b.size.width < 0, autoH = b.size.height < 0;
                if (!autoW)
                    w = b.size.widthAsPercentage ? b.size.width * width : b.size.width;
                if (!autoH)
                    h = b.size.heightAsPercentage ? b.size.height * height : b.size.height;
                if (autoW && !autoH)
                    w = iw * h / ih;
                if (autoH && !autoW)
                    h = ih * w / iw;
            }
            if (w <= 0 || h <= 0)
                return;
            const auto places = [](double area, double size, double position, bool percent, BackgroundRepeat repeat, double& adjusted) {
                std::vector<double> result;
                adjusted = size;
                const double start = percent ? (area - size) * position : position;
                if (repeat == BackgroundRepeat::NO_REPEAT)
                    return std::vector<double>{start};
                double step = size, first = start - std::ceil(start / size) * size;
                if (repeat == BackgroundRepeat::ROUND)
                {
                    adjusted = step = area / std::max(1.0, std::round(area / size));
                    first = 0;
                }
                else if (repeat == BackgroundRepeat::SPACE)
                {
                    const double count = std::floor(area / size);
                    if (count < 2)
                        return std::vector<double>{start};
                    step = size + (area - count * size) / (count - 1);
                    first = 0;
                }
                for (double at = first; at < area - 1e-6 && result.size() < 4096; at += step)
                    if (repeat != BackgroundRepeat::SPACE || at + size <= area + 1e-6)
                        result.push_back(at);
                return result;
            };
            double tileW = w, tileH = h;
            const auto xs = places(width, w, b.position.x, b.position.xAsPercentage, b.repeatX, tileW);
            const auto ys = places(height, h, b.position.y, b.position.yAsPercentage, b.repeatY, tileH);
            const detail::Painter::Scope scope(painter);
            painter.clip(geometry::Bounds(0, 0, width, height));
            for (const double y : ys)
                for (const double x : xs)
                    painter.drawImage(b.image->texture(), {0, 0, iw, ih}, {x, y, tileW, tileH});
        }
    }

    void Region::paintBackground(detail::Painter& painter) const
    {
        const double w = getWidth(), h = getHeight();
        if (w <= 0 || h <= 0)
            return;
        for (const auto& fill : getBackground().getFills())
        {
            const auto& i = fill.insets;
            const Bounds area = Bounds::ofCorners(i.getLeft(), i.getTop(), w - i.getRight(), h - i.getBottom());
            if (area.getWidth() <= 0 || area.getHeight() <= 0)
                continue;
            if (outline_.empty())
            {
                painter.fillRoundRect(area, fill.radii.corners(w, h), fill.fill);
                continue;
            }
            const Bounds o = outline_.bounds();
            if (o.getWidth() <= 0 && o.getHeight() <= 0)
                continue;
            painter.fill(placedOutline(area), fill.fill);
        }
        for (const auto& image : getBackground().getImages())
            paintImage(painter, image, w, h);
        for (const auto& stroke : getBorder().getStrokes())
        {
            if (stroke.style == BorderStrokeStyle::NONE)
                continue;
            const auto& i = stroke.insets;
            const Bounds area = Bounds::ofCorners(i.getLeft(), i.getTop(), w - i.getRight(), h - i.getBottom());
            const auto corners = stroke.radii.corners(w, h);
            const auto& p = stroke.paints;
            if (!outline_.empty()) // one color and width all around
            {
                detail::StrokeStyle line;
                line.width = stroke.widths.getTop();
                painter.stroke(placedOutline(area), line, p[0], area);
                continue;
            }
            const bool same = p[0] == p[1] && p[1] == p[2] && p[2] == p[3];
            const auto& widths = stroke.widths;
            if (stroke.style == BorderStrokeStyle::SOLID && same)
            {
                painter.fillFrame(area, corners, widths.insets(), p[0]);
                continue;
            }
            if (stroke.style == BorderStrokeStyle::SOLID)
            {
                // Each side is the frame clipped to a trapezoid, so that sides meet at the corners.
                const double x0 = area.getMinX(), y0 = area.getMinY(), x1 = area.getMaxX(), y1 = area.getMaxY(), m = std::min(area.getWidth(), area.getHeight()) / 2;
                const Node::Point2D trapezoids[4][4] = {{{x0, y0}, {x1, y0}, {x1 - m, y0 + m}, {x0 + m, y0 + m}},
                                                        {{x1, y0}, {x1, y1}, {x1 - m, y1 - m}, {x1 - m, y0 + m}},
                                                        {{x1, y1}, {x0, y1}, {x0 + m, y1 - m}, {x1 - m, y1 - m}},
                                                        {{x0, y1}, {x0, y0}, {x0 + m, y0 + m}, {x0 + m, y1 - m}}};
                const double sizes[] = {widths.getTop(), widths.getRight(), widths.getBottom(), widths.getLeft()};
                for (std::size_t side = 0; side < 4; ++side)
                {
                    if (!p[side].isVisible() || sizes[side] <= 0)
                        continue;
                    const detail::Painter::Scope scope(painter);
                    detail::Path2D clip;
                    clip.moveTo(trapezoids[side][0].getX(), trapezoids[side][0].getY());
                    for (std::size_t k = 1; k < 4; ++k)
                        clip.lineTo(trapezoids[side][k].getX(), trapezoids[side][k].getY());
                    painter.clip(clip);
                    painter.fillFrame(area, corners, widths.insets(), p[side]);
                }
                continue;
            }
            detail::StrokeStyle line;
            line.width = std::max({widths.getTop(), widths.getRight(), widths.getBottom(), widths.getLeft()});
            const bool dotted = stroke.style == BorderStrokeStyle::DOTTED;
            line.cap = dotted ? shape::StrokeLineCap::ROUND : shape::StrokeLineCap::BUTT;
            line.dashes = dotted ? std::vector<double>{0.01, 2 * line.width} : std::vector<double>{2 * line.width, 1.4 * line.width};
            detail::Path2D path;
            path.addRoundRect(area.expanded(-line.width / 2), std::max(0.0, corners.rx[0] - line.width / 2), std::max(0.0, corners.ry[0] - line.width / 2));
            painter.stroke(path, line, p[0], area);
        }
    }

    void Region::paint(detail::Painter& painter) const
    {
        paintBackground(painter);
        paintChildren(painter);
    }
}
