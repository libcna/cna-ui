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
    using geometry::Bounds;
    using geometry::HPos;
    using geometry::Insets;
    using geometry::VPos;

    detail::Corners CornerRadii::corners(double width, double height) const
    {
        detail::Corners c;
        for (std::size_t i = 0; i < 4; ++i)
        {
            c.rx[i] = percent_[i] ? radii_[i] * width : radii_[i];
            c.ry[i] = verticalPercent_[i] ? vertical_[i] * height : vertical_[i];
        }
        return c;
    }

    namespace
    {
        std::array<double, 4> sides(const Insets& i) { return {i.getTop(), i.getRight(), i.getBottom(), i.getLeft()}; }
        Insets insetsOf(const std::array<double, 4>& s) { return {s[0], s[1], s[2], s[3]}; }
        void widen(std::array<double, 4>& all, const std::array<double, 4>& one)
        {
            for (std::size_t i = 0; i < 4; ++i)
                all[i] = std::max(all[i], one[i]);
        }
        /// Which part of the width of a line is outside of its insets.
        double outerPart(const BorderStrokeStyle& style)
        {
            return style.getType() == shape::StrokeType::INSIDE ? 0 : style.getType() == shape::StrokeType::OUTSIDE ? 1 : 0.5;
        }
    }

    Insets Background::getOutsets() const
    {
        std::array<double, 4> result{};
        for (const auto& fill : fills_)
            widen(result, sides(Insets(-fill.insets.getTop(), -fill.insets.getRight(), -fill.insets.getBottom(), -fill.insets.getLeft())));
        return insetsOf(result);
    }
    bool Background::isFillPercentageBased() const
    {
        return std::ranges::any_of(fills_, [](const BackgroundFill& fill) { return fill.radii.anyPercent(); });
    }

    detail::StrokeStyle BorderStrokeStyle::line(double width) const
    {
        detail::StrokeStyle result;
        result.width = width;
        result.cap = cap_;
        result.join = join_;
        result.miterLimit = miterLimit_;
        result.dashOffset = -dashOffset_; // moves the dashes forward, unlike that of a shape
        result.dashes = dashes_;
        if (kind_ == Kind::Relative)
            for (double& dash : result.dashes)
                dash = std::max(0.01, dash * width); // a dot needs a direction
        return result;
    }

    Insets Border::getInsets() const
    {
        std::array<double, 4> result{};
        for (const auto& s : strokes_)
        {
            const auto insets = sides(s.insets), widths = sides(s.widths.insets());
            for (std::size_t i = 0; i < 4; ++i)
                if (!s.styles[i].isNone())
                    result[i] = std::max(result[i], insets[i] + widths[i] * (1 - outerPart(s.styles[i])));
        }
        for (const auto& image : images_)
        {
            const auto insets = sides(image.insets), widths = sides(image.widths.insets());
            for (std::size_t i = 0; i < 4; ++i)
                result[i] = std::max(result[i], insets[i] + std::max(0.0, widths[i]));
        }
        return insetsOf(result);
    }
    Insets Border::getOutsets() const
    {
        std::array<double, 4> result{};
        for (const auto& s : strokes_)
        {
            const auto insets = sides(s.insets), widths = sides(s.widths.insets());
            for (std::size_t i = 0; i < 4; ++i)
                if (!s.styles[i].isNone())
                    result[i] = std::max(result[i], widths[i] * outerPart(s.styles[i]) - insets[i]);
        }
        for (const auto& image : images_)
            for (std::size_t i = 0; i < 4; ++i)
                result[i] = std::max(result[i], -sides(image.insets)[i]);
        return insetsOf(result);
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
            // Horizontal radii, and after a slash the vertical ones; each list is filled up as in CSS.
            struct Radius
            {
                double size = 0;
                bool percent = false;
            };
            std::vector<Radius> lists[2];
            int list = 0;
            for (const auto* part : value.parts())
            {
                if (part->kind == CssValue::Kind::Slash)
                {
                    if (++list > 1)
                        return std::nullopt;
                    continue;
                }
                Radius radius;
                const auto size = css::toSize(*part, units, &radius.percent);
                if (!size)
                    return std::nullopt;
                radius.size = *size;
                lists[list].push_back(radius);
            }
            if (list == 0)
                lists[1] = lists[0];
            for (auto& n : lists)
            {
                if (n.empty() || n.size() > 4)
                    return std::nullopt;
                n = {n[0], n.size() > 1 ? n[1] : n[0], n.size() > 2 ? n[2] : n[0], n.size() > 3 ? n[3] : n.size() > 1 ? n[1] : n[0]};
            }
            const auto& h = lists[0];
            const auto& v = lists[1];
            return CornerRadii(h[0].size, v[0].size, v[1].size, h[1].size, h[2].size, v[2].size, v[3].size, h[3].size, h[0].percent, v[0].percent, v[1].percent, h[1].percent, h[2].percent,
                               v[2].percent, v[3].percent, h[3].percent);
        }

        using ImagePtr = std::shared_ptr<image::Image>;
        std::optional<ImagePtr> toImage(const CssValue& v)
        {
            if (v.kind != CssValue::Kind::Url && v.kind != CssValue::Kind::String)
                return std::nullopt;
            static std::map<std::string, std::weak_ptr<image::Image>> loaded;
            auto& entry = loaded[v.text];
            auto image = entry.lock();
            if (!image)
                entry = image = std::make_shared<image::Image>(v.text);
            return image;
        }

        std::optional<BorderWidths> toWidths(const CssValue& value, const css::Units& units)
        {
            std::vector<std::pair<double, bool>> n;
            for (const auto* part : value.parts())
            {
                bool percent = false;
                if (part->isIdentifier("fill"))
                    continue;
                if (part->isIdentifier("auto"))
                    n.emplace_back(BorderWidths::AUTO, false);
                else if (const auto size = css::toSize(*part, units, &percent))
                    n.emplace_back(*size, percent);
                else
                    return std::nullopt;
            }
            if (n.empty() || n.size() > 4)
                return std::nullopt;
            const auto a = n[0], b = n.size() > 1 ? n[1] : a, c = n.size() > 2 ? n[2] : a, d = n.size() > 3 ? n[3] : b;
            return BorderWidths(a.first, b.first, c.first, d.first, a.second, b.second, c.second, d.second);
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
            const auto images = readLayers<ImagePtr>(styles, imageName, origin, toImage);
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
                    const auto parts = v.parts();
                    bool vertical = false; // which one a size without a side belongs to
                    for (std::size_t i = 0; i < parts.size(); ++i)
                    {
                        const auto* part = parts[i];
                        // With more than two parts a size is the distance from the side before it.
                        bool percent = false;
                        const auto distance = parts.size() > 2 && i + 1 < parts.size() ? css::toSize(*parts[i + 1], units, &percent) : std::nullopt;
                        if (part->isIdentifier("left") || part->isIdentifier("right"))
                        {
                            const bool right = part->isIdentifier("right");
                            result.x = distance ? *distance : right ? 1 : 0;
                            result.xAsPercentage = !distance || percent;
                            result.horizontalSide = distance && right ? geometry::Side::RIGHT : geometry::Side::LEFT;
                            i += distance ? 1 : 0;
                            vertical = true;
                        }
                        else if (part->isIdentifier("top") || part->isIdentifier("bottom"))
                        {
                            const bool bottom = part->isIdentifier("bottom");
                            result.y = distance ? *distance : bottom ? 1 : 0;
                            result.yAsPercentage = !distance || percent;
                            result.verticalSide = distance && bottom ? geometry::Side::BOTTOM : geometry::Side::TOP;
                            i += distance ? 1 : 0;
                        }
                        else if (part->isIdentifier("center"))
                            vertical = true;
                        else if (const auto size = css::toSize(*part, units, &percent))
                        {
                            (vertical ? result.y : result.x) = *size;
                            (vertical ? result.yAsPercentage : result.xAsPercentage) = percent;
                            vertical = true;
                        }
                        else
                            return std::nullopt;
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

        /// Up to four styles, such as `solid none` or `segments(4, 2) phase 1 centered line-join round line-cap butt`.
        std::optional<std::array<BorderStrokeStyle, 4>> toStrokeStyles(const CssValue& value, const css::Units& units)
        {
            std::vector<BorderStrokeStyle> n;
            const auto parts = value.parts();
            for (std::size_t i = 0; i < parts.size(); ++i)
            {
                static const std::pair<std::string_view, const BorderStrokeStyle&> names[] = {
                    {"none", BorderStrokeStyle::NONE}, {"hidden", BorderStrokeStyle::NONE}, {"solid", BorderStrokeStyle::SOLID}, {"dashed", BorderStrokeStyle::DASHED}, {"dotted", BorderStrokeStyle::DOTTED}};
                const CssValue& part = *parts[i];
                const auto known = std::ranges::find_if(names, [&](const auto& name) { return part.isIdentifier(name.first); });
                if (known != std::end(names))
                {
                    n.push_back(known->second);
                    continue;
                }
                std::vector<double> dashes;
                if (part.kind == CssValue::Kind::Function && part.text == "segments")
                {
                    for (const auto& argument : part.items)
                        if (const auto size = css::toSize(argument, units))
                            dashes.push_back(*size);
                    n.emplace_back(shape::StrokeType::INSIDE, shape::StrokeLineJoin::MITER, shape::StrokeLineCap::BUTT, 10, 0, dashes);
                    continue;
                }
                if (n.empty())
                    return std::nullopt;
                // Details of the style before.
                auto& s = n.back();
                auto type = s.getType();
                auto join = s.getLineJoin();
                auto cap = s.getLineCap();
                double miter = s.getMiterLimit(), offset = s.getDashOffset();
                const CssValue* next = i + 1 < parts.size() ? parts[i + 1] : nullptr;
                if (const auto placed = css::StyleConverter<shape::StrokeType>::convert(part, units))
                    type = *placed;
                else if (part.isIdentifier("phase") && next != nullptr)
                    offset = css::toSize(*next, units).value_or(0), ++i;
                else if (part.isIdentifier("line-cap") && next != nullptr)
                    cap = css::StyleConverter<shape::StrokeLineCap>::convert(*next, units).value_or(cap), ++i;
                else if (part.isIdentifier("line-join") && next != nullptr)
                {
                    join = css::StyleConverter<shape::StrokeLineJoin>::convert(*next, units).value_or(join), ++i;
                    if (join == shape::StrokeLineJoin::MITER && i + 1 < parts.size())
                        if (const auto limit = css::toSize(*parts[i + 1], units))
                            miter = *limit, ++i;
                }
                else
                    return std::nullopt;
                if (!s.isNone())
                    s = s.with(type, join, cap, miter, offset);
            }
            if (n.empty() || n.size() > 4)
                return std::nullopt;
            const auto &a = n[0], &b = n.size() > 1 ? n[1] : a, &c = n.size() > 2 ? n[2] : a, &d = n.size() > 3 ? n[3] : b;
            return std::array{a, b, c, d};
        }

        std::optional<std::pair<Border, StyleOrigin>> readBorder(const css::StyleLookup& styles, const Border&)
        {
            static const css::NameId colorName = css::nameId("-fx-border-color"), widthName = css::nameId("-fx-border-width"), radiusName = css::nameId("-fx-border-radius"),
                                     insetsName = css::nameId("-fx-border-insets"), styleName = css::nameId("-fx-border-style"), imageName = css::nameId("-fx-border-image-source"),
                                     imageSliceName = css::nameId("-fx-border-image-slice"), imageWidthName = css::nameId("-fx-border-image-width"),
                                     imageInsetsName = css::nameId("-fx-border-image-insets"), imageRepeatName = css::nameId("-fx-border-image-repeat");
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
            const auto images = readLayers<ImagePtr>(styles, imageName, origin, toImage);
            if (!origin)
                return std::nullopt;
            const auto widthsOf = [&](css::NameId name) { return readLayers<BorderWidths>(styles, name, origin, [&](const CssValue& v) { return toWidths(v, units); }); };
            const auto insetsOf = [&](css::NameId name) { return readLayers<Insets>(styles, name, origin, [&](const CssValue& v) { return css::StyleConverter<Insets>::convert(v, units); }); };
            const auto widths = widthsOf(widthName);
            const auto radii = readLayers<CornerRadii>(styles, radiusName, origin, [&](const CssValue& v) { return toRadii(v, units); });
            const auto insets = insetsOf(insetsName);
            using Styles = std::array<BorderStrokeStyle, 4>;
            const auto lines = readLayers<Styles>(styles, styleName, origin, [&](const CssValue& v) { return toStrokeStyles(v, units); });
            const auto& solid = BorderStrokeStyle::SOLID;
            std::vector<BorderStroke> strokes;
            for (std::size_t i = 0; i < paints.size(); ++i)
                strokes.emplace_back(paints[i], layer(lines, i, Styles{solid, solid, solid, solid}), layer(radii, i, CornerRadii()), layer(widths, i, BorderWidths::DEFAULT), layer(insets, i, Insets()));
            std::vector<BorderImage> pictures;
            if (!images.empty())
            {
                using Repeat = std::pair<BorderRepeat, BorderRepeat>;
                const auto repeats = readLayers<Repeat>(styles, imageRepeatName, origin, [](const CssValue& v) -> std::optional<Repeat> {
                    static constexpr std::pair<std::string_view, BorderRepeat> names[] = {{"stretch", BorderRepeat::STRETCH}, {"no-repeat", BorderRepeat::STRETCH}, {"repeat", BorderRepeat::REPEAT},
                                                                                          {"round", BorderRepeat::ROUND}, {"space", BorderRepeat::SPACE}};
                    if (v.isIdentifier("repeat-x"))
                        return Repeat(BorderRepeat::REPEAT, BorderRepeat::STRETCH);
                    if (v.isIdentifier("repeat-y"))
                        return Repeat(BorderRepeat::STRETCH, BorderRepeat::REPEAT);
                    const auto parts = v.parts();
                    const auto x = css::toEnum<BorderRepeat>(*parts.front(), names), y = css::toEnum<BorderRepeat>(*parts.back(), names);
                    return x && y ? std::optional(Repeat(*x, *y)) : std::nullopt;
                });
                using Slice = std::pair<BorderWidths, bool>;
                const auto slices = readLayers<Slice>(styles, imageSliceName, origin, [&](const CssValue& v) -> std::optional<Slice> {
                    const auto parts = v.parts();
                    const auto sizes = toWidths(v, units);
                    return sizes ? std::optional(Slice(*sizes, std::ranges::any_of(parts, [](const CssValue* part) { return part->isIdentifier("fill"); }))) : std::nullopt;
                });
                const auto imageWidths = widthsOf(imageWidthName);
                const auto imageInsets = insetsOf(imageInsetsName);
                for (std::size_t i = 0; i < images.size(); ++i)
                {
                    const auto [x, y] = layer(repeats, i, Repeat(BorderRepeat::STRETCH, BorderRepeat::STRETCH));
                    const auto [slice, fill] = layer(slices, i, Slice(BorderWidths::FULL, false));
                    pictures.emplace_back(images[i], layer(imageWidths, i, BorderWidths::DEFAULT), layer(imageInsets, i, Insets()), slice, fill, x, y);
                }
            }
            return std::pair(Border(std::move(strokes), std::move(pictures)), *origin);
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
          centerShape_(this, this, "centerShape", "-fx-position-shape", true, [this] { requestRepaint(); }), cacheShape_(this, this, "cacheShape", "-fx-cache-shape", true)
    {
        setPickOnBounds(true);
    }

    void Region::sizeChanged()
    {
        if (insets_)
            insets_->store(getInsets());
        requestLayout();
    }
    beans::property::ReadOnlyProperty<Insets>& Region::insetsProperty()
    {
        if (!insets_)
            insets_ = std::make_unique<css::StoredProperty<Insets>>(this, "insets", getInsets());
        return *insets_;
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

    // As measured in JavaFX 21 (SnapLab.java among the probes) a region counts its insets as they are, not rounded to
    // whole pixels; the panes that round them say so themselves.
    double Region::computeMinWidth(double) const { return getInsets().getLeft() + getInsets().getRight(); }
    double Region::computeMinHeight(double) const { return getInsets().getTop() + getInsets().getBottom(); }
    double Region::computePrefWidth(double height) const
    {
        return getInsets().getLeft() + (getChildren().isEmpty() ? 0 : Parent::computePrefWidth(height)) + getInsets().getRight();
    }
    double Region::computePrefHeight(double width) const
    {
        return getInsets().getTop() + (getChildren().isEmpty() ? 0 : Parent::computePrefHeight(width)) + getInsets().getBottom();
    }

    namespace
    {
        double horizontal(const Insets& m) { return m.getLeft() + m.getRight(); }
        double vertical(const Insets& m) { return m.getTop() + m.getBottom(); }
        double limited(double value, double low, double high) { return std::max(low, std::min(value, high)); }
        using Bias = geometry::Orientation;
        /// A size of a child as its parent counts it: rounded up to whole pixels, unless the parent does not snap to
        /// pixels (as measured in JavaFX 21, tools/javafx-probes/SnapLab.java).
        double whole(const Node& child, double size)
        {
            const auto* parent = dynamic_cast<const Region*>(child.getParent());
            return parent != nullptr && !parent->isSnapToPixel() ? size : std::ceil(size - 1e-6);
        }
    }

    double Region::areaMinWidth(const Node& child, const Insets& m, double height, bool fillHeight)
    {
        double h = -1;
        if (height >= 0 && child.isResizable() && child.getContentBias() == Bias::VERTICAL)
            h = limited(fillHeight ? height - vertical(m) : child.prefHeight(-1), child.minHeight(-1), child.maxHeight(-1));
        return horizontal(m) + whole(child, child.minWidth(h));
    }
    double Region::areaMinHeight(const Node& child, const Insets& m, double width, bool fillWidth)
    {
        double w = -1;
        if (child.isResizable() && child.getContentBias() == Bias::HORIZONTAL)
            w = limited(width >= 0 && fillWidth ? width - horizontal(m) : width >= 0 ? std::min(width - horizontal(m), child.prefWidth(-1)) : child.prefWidth(-1), child.minWidth(-1), child.maxWidth(-1));
        return vertical(m) + whole(child, child.minHeight(w));
    }
    double Region::areaPrefWidth(const Node& child, const Insets& m, double height, bool fillHeight)
    {
        double h = -1;
        if (height >= 0 && child.isResizable() && child.getContentBias() == Bias::VERTICAL)
            h = limited(fillHeight ? height - vertical(m) : child.prefHeight(-1), child.minHeight(-1), child.maxHeight(-1));
        return horizontal(m) + whole(child, limited(child.prefWidth(h), child.minWidth(h), child.maxWidth(h)));
    }
    double Region::areaPrefHeight(const Node& child, const Insets& m, double width, bool fillWidth)
    {
        double w = -1;
        if (child.isResizable() && child.getContentBias() == Bias::HORIZONTAL)
            w = limited(width >= 0 && fillWidth ? width - horizontal(m) : width >= 0 ? std::min(width - horizontal(m), child.prefWidth(-1)) : child.prefWidth(-1), child.minWidth(-1), child.maxWidth(-1));
        return vertical(m) + whole(child, limited(child.prefHeight(w), child.minHeight(w), child.maxHeight(w)));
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
        const Insets background = getBackground().getOutsets(), border = getBorder().getOutsets();
        const double top = std::max(background.getTop(), border.getTop()), right = std::max(background.getRight(), border.getRight()), bottom = std::max(background.getBottom(), border.getBottom()),
                     left = std::max(background.getLeft(), border.getLeft());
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
        if (getShape() || !getBorder().isEmpty())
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
                         std::ssize(getBorder().getStrokes()) + std::ssize(getBorder().getImages());
        const bool children = std::ranges::any_of(childNodes(), [](const NodePtr& child) { return child->isVisible(); });
        return own > 1 || (own == 1 && children) || Parent::paintsOverlapping();
    }

    namespace
    {
        /// Where the copies of an image start. @param adjusted their size, which ROUND changes.
        std::vector<double> places(double area, double size, double start, BackgroundRepeat repeat, double& adjusted)
        {
            adjusted = size;
            if (repeat == BackgroundRepeat::NO_REPEAT)
                return {start};
            double step = size, first = start - std::ceil(start / size) * size;
            if (repeat == BackgroundRepeat::ROUND)
            {
                // As many whole tiles as fit, stretched to fill the area; none when not even one fits. JavaFX 21 rounds the count
                // down, not to the nearest (tools/javafx-probes/RoundRepeatLab, BorderRoundLab: 6.84 tiles become 6, 0.93 none).
                const double count = std::floor(area / size + 1e-9);
                if (count < 1)
                    return {};
                adjusted = step = area / count;
                first = 0;
            }
            else if (repeat == BackgroundRepeat::SPACE)
            {
                const double count = std::floor(area / size + 1e-9);
                if (count < 2)
                    return {start};
                step = size + (area - count * size) / (count - 1);
                first = 0;
            }
            std::vector<double> result;
            for (double at = first; at < area - 1e-6 && result.size() < 4096; at += step)
                if (repeat != BackgroundRepeat::SPACE || at + size <= area + 1e-6)
                    result.push_back(at);
            return result;
        }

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
            double tileW = w, tileH = h;
            const auto start = [](double free, double position, bool percent, bool fromEnd) {
                const double distance = percent ? free * position : position;
                return fromEnd ? free - distance : distance;
            };
            const auto& at = b.position;
            const auto xs = places(width, w, start(width - w, at.x, at.xAsPercentage, at.horizontalSide == geometry::Side::RIGHT), b.repeatX, tileW);
            const auto ys = places(height, h, start(height - h, at.y, at.yAsPercentage, at.verticalSide == geometry::Side::BOTTOM), b.repeatY, tileH);
            const detail::Painter::Scope scope(painter);
            painter.clip(geometry::Bounds(0, 0, width, height));
            for (const double y : ys)
                for (const double x : xs)
                    painter.drawImage(b.image->texture(), {0, 0, iw, ih}, {x, y, tileW, tileH});
        }
    }

    namespace
    {
        void paintBorderImage(detail::Painter& painter, const BorderImage& b, double width, double height)
        {
            if (!b.image || b.image->isError())
                return;
            const Bounds area = Bounds::ofCorners(b.insets.getLeft(), b.insets.getTop(), width - b.insets.getRight(), height - b.insets.getBottom());
            const double iw = b.image->getWidth(), ih = b.image->getHeight();
            if (area.getWidth() <= 0 || area.getHeight() <= 0 || iw <= 0 || ih <= 0)
                return;
            auto slices = sides(b.slices.insets(iw, ih)), widths = sides(b.widths.insets(width, height));
            for (std::size_t i = 0; i < 4; ++i)
            {
                slices[i] = std::clamp(slices[i], 0.0, i % 2 == 0 ? ih : iw);
                if (widths[i] < 0)
                    widths[i] = slices[i];
            }
            // Columns and rows of the image and of the border.
            const std::array<double, 4> sx{0, slices[3], iw - slices[1], iw}, sy{0, slices[0], ih - slices[2], ih};
            const std::array<double, 4> tx{area.getMinX(), area.getMinX() + widths[3], area.getMaxX() - widths[1], area.getMaxX()},
                ty{area.getMinY(), area.getMinY() + widths[0], area.getMaxY() - widths[2], area.getMaxY()};
            const auto tiles = [](double size, double tile, BorderRepeat repeat, double& adjusted) -> std::vector<double> {
                if (repeat == BorderRepeat::STRETCH || tile <= 0)
                {
                    adjusted = size;
                    return {0};
                }
                return places(size, tile, (size - tile) / 2, repeat == BorderRepeat::REPEAT ? BackgroundRepeat::REPEAT : repeat == BorderRepeat::SPACE ? BackgroundRepeat::SPACE : BackgroundRepeat::ROUND,
                              adjusted);
            };
            for (std::size_t row = 0; row < 3; ++row)
                for (std::size_t column = 0; column < 3; ++column)
                {
                    const Bounds from = Bounds::ofCorners(sx[column], sy[row], sx[column + 1], sy[row + 1]), to = Bounds::ofCorners(tx[column], ty[row], tx[column + 1], ty[row + 1]);
                    if ((row == 1 && column == 1 && !b.filled) || sx[column + 1] <= sx[column] || sy[row + 1] <= sy[row] || tx[column + 1] <= tx[column] || ty[row + 1] <= ty[row])
                        continue;
                    // The parts on the sides are scaled like the slice next to them.
                    const std::size_t side = row == 2 ? 2 : 0, other = column == 2 ? 1 : 3;
                    const double scaleX = slices[side] > 0 && widths[side] > 0 ? widths[side] / slices[side] : 1, scaleY = slices[other] > 0 && widths[other] > 0 ? widths[other] / slices[other] : 1;
                    double w = to.getWidth(), h = to.getHeight();
                    const auto xs = tiles(w, from.getWidth() * scaleX, column == 1 ? b.repeatX : BorderRepeat::STRETCH, w);
                    const auto ys = tiles(h, from.getHeight() * scaleY, row == 1 ? b.repeatY : BorderRepeat::STRETCH, h);
                    const detail::Painter::Scope scope(painter);
                    painter.clip(to);
                    for (const double y : ys)
                        for (const double x : xs)
                            painter.drawImage(b.image->texture(), from, {to.getMinX() + x, to.getMinY() + y, w, h});
                }
        }

        void paintStroke(detail::Painter& painter, const BorderStroke& stroke, double width, double height)
        {
            auto widths = sides(stroke.widths.insets(width, height)), insets = sides(stroke.insets);
            std::array<double, 4> out{};
            for (std::size_t i = 0; i < 4; ++i)
            {
                if (stroke.styles[i].isNone())
                    widths[i] = 0;
                out[i] = widths[i] * outerPart(stroke.styles[i]);
                insets[i] -= out[i];
            }
            const Bounds area = Bounds::ofCorners(insets[3], insets[0], width - insets[1], height - insets[2]);
            if (area.getWidth() <= 0 || area.getHeight() <= 0)
                return;
            const auto corners = stroke.radii.corners(width, height).grown(out[0], out[1], out[2], out[3]);
            const auto paintSides = [&](std::size_t side, bool all) {
                const auto line = stroke.styles[side].line(widths[side]);
                if (line.dashes.empty())
                {
                    painter.fillFrame(area, corners, insetsOf(widths), stroke.paints[side]);
                    return;
                }
                const Bounds middle = Bounds::ofCorners(area.getMinX() + widths[3] / 2, area.getMinY() + widths[0] / 2, area.getMaxX() - widths[1] / 2, area.getMaxY() - widths[2] / 2);
                detail::Path2D path;
                if (all)
                    path.addRoundRect(middle, std::max(0.0, corners.rx[0] - line.width / 2), std::max(0.0, corners.ry[0] - line.width / 2));
                else
                    // One side with half of the curve at both of its ends.
                    for (const std::size_t corner : {side, (side + 1) % 4})
                    {
                        const double rx = std::max(0.0, corners.rx[corner] - line.width / 2), ry = std::max(0.0, corners.ry[corner] - line.width / 2);
                        const bool right = corner == 1 || corner == 2, bottom = corner >= 2, first = corner == side;
                        const double x = right ? middle.getMaxX() - rx : middle.getMinX() + rx, y = bottom ? middle.getMaxY() - ry : middle.getMinY() + ry;
                        if (rx > 0 && ry > 0)
                            path.addArc(x, y, rx, ry, (first ? 135 : 90) - 90.0 * static_cast<double>(side), -45, first);
                        else
                            first ? path.moveTo(x, y) : path.lineTo(x, y);
                    }
                painter.stroke(path, line, stroke.paints[side], area);
            };
            const bool sameWidth = widths[0] == widths[1] && widths[1] == widths[2] && widths[2] == widths[3];
            if (stroke.isStrokeUniform() && (sameWidth || stroke.styles[0].getDashArray().empty()))
            {
                if (!stroke.styles[0].isNone())
                    paintSides(0, true);
                return;
            }
            // Each side is clipped by the lines from the outer to the inner corners of the border.
            const double w = area.getWidth(), h = area.getHeight();
            const std::array<Node::Point2D, 4> outer{{{area.getMinX(), area.getMinY()}, {area.getMaxX(), area.getMinY()}, {area.getMaxX(), area.getMaxY()}, {area.getMinX(), area.getMaxY()}}};
            const std::array<Node::Point2D, 4> inwards{{{widths[3], widths[0]}, {-widths[1], widths[0]}, {-widths[1], -widths[2]}, {widths[3], -widths[2]}}};
            for (std::size_t side = 0; side < 4; ++side)
            {
                if (!stroke.paints[side].isVisible() || widths[side] <= 0)
                    continue;
                const std::size_t next = (side + 1) % 4;
                const bool flat = side % 2 == 0;
                const double beside = widths[(side + 3) % 4] + widths[next], reach = std::min((flat ? h : w) / 2 / widths[side], beside > 0 ? (flat ? w : h) / beside : 1e9);
                const Node::Point2D corner[] = {outer[side], outer[next], outer[next] + inwards[next] * reach, outer[side] + inwards[side] * reach};
                const detail::Painter::Scope scope(painter);
                detail::Path2D clip;
                clip.moveTo(corner[0].getX(), corner[0].getY());
                for (std::size_t k = 1; k < 4; ++k)
                    clip.lineTo(corner[k].getX(), corner[k].getY());
                painter.clip(clip);
                paintSides(side, false);
            }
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
        // A border image that has loaded takes the place of the strokes, as in JavaFX 21 (BorderImageStrokeLab).
        const bool imageShown = std::ranges::any_of(getBorder().getImages(), [](const BorderImage& image) {
            return image.getImage() != nullptr && !image.getImage()->isError() && image.getImage()->getWidth() > 0;
        });
        for (const auto& stroke : imageShown ? std::vector<BorderStroke>() : getBorder().getStrokes())
        {
            if (outline_.empty())
            {
                paintStroke(painter, stroke, w, h);
                continue;
            }
            if (stroke.styles[0].isNone()) // with a shape there is one color, style and width all around
                continue;
            const auto& i = stroke.insets;
            const Bounds area = Bounds::ofCorners(i.getLeft(), i.getTop(), w - i.getRight(), h - i.getBottom());
            painter.stroke(placedOutline(area), stroke.styles[0].line(stroke.widths.insets(w, h).getTop()), stroke.paints[0], area);
        }
        for (const auto& image : getBorder().getImages())
            paintBorderImage(painter, image, w, h);
    }

    bool Region::paintsItself() const { return !getBackground().isEmpty() || !getBorder().isEmpty(); }
}
