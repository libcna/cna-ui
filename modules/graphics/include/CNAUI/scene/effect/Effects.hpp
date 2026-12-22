// SPDX-License-Identifier: MIT
// All effects. The headers with the names of the classes include this one.
#pragma once

#include "CNAUI/scene/effect/BlendMode.hpp"
#include "CNAUI/scene/effect/Effect.hpp"
#include "CNAUI/scene/image/Image.hpp"
#include "CNAUI/scene/paint/Paint.hpp"

/// @internal A property of an effect.
#define CNAUI_EFFECT_VALUE(Type, Name, field, initial)     \
public:                                                    \
    CNAUI_PROPERTY(Type, Name, field)                      \
private:                                                   \
    ::cnaui::css::OwnedProperty<Type> field##_{this, #field, initial, [this] { changed(); }};
/// @internal An input of an effect.
#define CNAUI_EFFECT_INPUT(Name, field)                    \
public:                                                    \
    CNAUI_PROPERTY(std::shared_ptr<Effect>, Name, field)   \
private:                                                   \
    Input field##_{*this, #field};
/// @internal
#define CNAUI_EFFECT_WORK                                                                  \
public:                                                                                    \
    [[nodiscard]] geometry::Bounds boundsFor(const geometry::Bounds& content) const override; \
    [[nodiscard]] detail::Raster apply(const detail::EffectContext& context, const detail::Raster& source) const override;

namespace cnaui::scene::effect
{
    enum class BlurType { ONE_PASS_BOX, TWO_PASS_BOX, THREE_PASS_BOX, GAUSSIAN };

    /// @internal Blur of a shadow: a radius, or the width and height of the blurred area, 2 * radius + 1.
    class ShadowBase : public Effect
    {
    public:
        [[nodiscard]] beans::property::Property<double>& radiusProperty() { return radius_; }
        [[nodiscard]] double getRadius() const { return radius_.get(); }
        void setRadius(double radius) { radius_.set(radius); }
        [[nodiscard]] beans::property::Property<double>& widthProperty() { return width_; }
        [[nodiscard]] double getWidth() const { return width_.get(); }
        void setWidth(double width) { width_.set(width); }
        [[nodiscard]] beans::property::Property<double>& heightProperty() { return height_; }
        [[nodiscard]] double getHeight() const { return height_.get(); }
        void setHeight(double height) { height_.set(height); }

    protected:
        /// @return how far the blur reaches.
        [[nodiscard]] double spreadX() const;
        [[nodiscard]] double spreadY() const;

    private:
        void sizeChanged();
        css::OwnedProperty<double> radius_{this, "radius", 10.0, [this] {
                                               if (syncing_)
                                                   return;
                                               syncing_ = true;
                                               setWidth(2 * getRadius() + 1);
                                               setHeight(2 * getRadius() + 1);
                                               syncing_ = false;
                                               changed();
                                           }};
        css::OwnedProperty<double> width_{this, "width", 21.0, [this] { sizeChanged(); }}, height_{this, "height", 21.0, [this] { sizeChanged(); }};
        bool syncing_ = false;
        CNAUI_EFFECT_VALUE(BlurType, BlurType, blurType, BlurType::THREE_PASS_BOX)
        CNAUI_EFFECT_VALUE(paint::Color, Color, color, paint::Color::BLACK)
    };

    /// Only the shadow, without the content.
    class Shadow : public ShadowBase
    {
    public:
        Shadow() = default;
        Shadow(double radius, const paint::Color& color)
        {
            setRadius(radius);
            setColor(color);
        }
        Shadow(BlurType blurType, const paint::Color& color, double radius) : Shadow(radius, color) { setBlurType(blurType); }
        [[nodiscard]] double reach() const override { return std::max(spreadX(), spreadY()) + input_.reach(); }
        CNAUI_EFFECT_INPUT(Input, input)
        CNAUI_EFFECT_WORK
    };

    /// The content above its shadow.
    class DropShadow : public ShadowBase
    {
    public:
        DropShadow() = default;
        DropShadow(double radius, const paint::Color& color) : DropShadow(radius, 0, 0, color) {}
        DropShadow(double radius, double offsetX, double offsetY, const paint::Color& color) : DropShadow(BlurType::THREE_PASS_BOX, color, radius, 0, offsetX, offsetY) {}
        DropShadow(BlurType blurType, const paint::Color& color, double radius, double spread, double offsetX, double offsetY)
        {
            setBlurType(blurType);
            setColor(color);
            setRadius(radius);
            setSpread(spread);
            setOffsetX(offsetX);
            setOffsetY(offsetY);
        }
        [[nodiscard]] double reach() const override;
        CNAUI_EFFECT_INPUT(Input, input)
        CNAUI_EFFECT_VALUE(double, OffsetX, offsetX, 0.0)
        CNAUI_EFFECT_VALUE(double, OffsetY, offsetY, 0.0)
        /// The part of the radius with the full color, from 0 to 1.
        CNAUI_EFFECT_VALUE(double, Spread, spread, 0.0)
        CNAUI_EFFECT_WORK
    };

    /// A shadow of the surroundings on the content.
    class InnerShadow : public ShadowBase
    {
    public:
        InnerShadow() = default;
        InnerShadow(double radius, const paint::Color& color) : InnerShadow(radius, 0, 0, color) {}
        InnerShadow(double radius, double offsetX, double offsetY, const paint::Color& color) : InnerShadow(BlurType::THREE_PASS_BOX, color, radius, 0, offsetX, offsetY) {}
        InnerShadow(BlurType blurType, const paint::Color& color, double radius, double choke, double offsetX, double offsetY)
        {
            setBlurType(blurType);
            setColor(color);
            setRadius(radius);
            setChoke(choke);
            setOffsetX(offsetX);
            setOffsetY(offsetY);
        }
        [[nodiscard]] double reach() const override;
        CNAUI_EFFECT_INPUT(Input, input)
        CNAUI_EFFECT_VALUE(double, OffsetX, offsetX, 0.0)
        CNAUI_EFFECT_VALUE(double, OffsetY, offsetY, 0.0)
        CNAUI_EFFECT_VALUE(double, Choke, choke, 0.0)
        CNAUI_EFFECT_WORK
    };

    class GaussianBlur : public Effect
    {
    public:
        GaussianBlur() = default;
        explicit GaussianBlur(double radius) { setRadius(radius); }
        [[nodiscard]] double reach() const override { return getRadius() + input_.reach(); }
        CNAUI_EFFECT_INPUT(Input, input)
        CNAUI_EFFECT_VALUE(double, Radius, radius, 10.0)
        CNAUI_EFFECT_WORK
    };

    class BoxBlur : public Effect
    {
    public:
        BoxBlur() = default;
        BoxBlur(double width, double height, int iterations)
        {
            setWidth(width);
            setHeight(height);
            setIterations(iterations);
        }
        [[nodiscard]] double reach() const override;
        CNAUI_EFFECT_INPUT(Input, input)
        CNAUI_EFFECT_VALUE(double, Width, width, 5.0)
        CNAUI_EFFECT_VALUE(double, Height, height, 5.0)
        CNAUI_EFFECT_VALUE(int, Iterations, iterations, 1)
        CNAUI_EFFECT_WORK
    };

    class MotionBlur : public Effect
    {
    public:
        MotionBlur() = default;
        MotionBlur(double angle, double radius)
        {
            setAngle(angle);
            setRadius(radius);
        }
        [[nodiscard]] double reach() const override { return getRadius() + input_.reach(); }
        CNAUI_EFFECT_INPUT(Input, input)
        CNAUI_EFFECT_VALUE(double, Angle, angle, 0.0)
        CNAUI_EFFECT_VALUE(double, Radius, radius, 10.0)
        CNAUI_EFFECT_WORK
    };

    /// Lets the bright parts glow.
    class Bloom : public Effect
    {
    public:
        Bloom() = default;
        explicit Bloom(double threshold) { setThreshold(threshold); }
        [[nodiscard]] double reach() const override { return 10 + input_.reach(); }
        CNAUI_EFFECT_INPUT(Input, input)
        CNAUI_EFFECT_VALUE(double, Threshold, threshold, 0.3)
        CNAUI_EFFECT_WORK
    };

    class Glow : public Effect
    {
    public:
        Glow() = default;
        explicit Glow(double level) { setLevel(level); }
        [[nodiscard]] double reach() const override { return 10 + input_.reach(); }
        CNAUI_EFFECT_INPUT(Input, input)
        CNAUI_EFFECT_VALUE(double, Level, level, 0.3)
        CNAUI_EFFECT_WORK
    };

    /// Changes colors; all values are from -1 to 1.
    class ColorAdjust : public Effect
    {
    public:
        ColorAdjust() = default;
        ColorAdjust(double hue, double saturation, double brightness, double contrast)
        {
            setHue(hue);
            setSaturation(saturation);
            setBrightness(brightness);
            setContrast(contrast);
        }
        [[nodiscard]] double reach() const override { return input_.reach(); }
        CNAUI_EFFECT_INPUT(Input, input)
        CNAUI_EFFECT_VALUE(double, Hue, hue, 0.0)
        CNAUI_EFFECT_VALUE(double, Saturation, saturation, 0.0)
        CNAUI_EFFECT_VALUE(double, Brightness, brightness, 0.0)
        CNAUI_EFFECT_VALUE(double, Contrast, contrast, 0.0)
        CNAUI_EFFECT_WORK
    };

    class SepiaTone : public Effect
    {
    public:
        SepiaTone() = default;
        explicit SepiaTone(double level) { setLevel(level); }
        [[nodiscard]] double reach() const override { return input_.reach(); }
        CNAUI_EFFECT_INPUT(Input, input)
        CNAUI_EFFECT_VALUE(double, Level, level, 1.0)
        CNAUI_EFFECT_WORK
    };

    /// The content and its mirror image below.
    class Reflection : public Effect
    {
    public:
        Reflection() = default;
        Reflection(double topOffset, double fraction, double topOpacity, double bottomOpacity)
        {
            setTopOffset(topOffset);
            setFraction(fraction);
            setTopOpacity(topOpacity);
            setBottomOpacity(bottomOpacity);
        }
        [[nodiscard]] double reach() const override { return EVERYWHERE; }
        CNAUI_EFFECT_INPUT(Input, input)
        CNAUI_EFFECT_VALUE(double, TopOffset, topOffset, 0.0)
        CNAUI_EFFECT_VALUE(double, Fraction, fraction, 0.75)
        CNAUI_EFFECT_VALUE(double, TopOpacity, topOpacity, 0.5)
        CNAUI_EFFECT_VALUE(double, BottomOpacity, bottomOpacity, 0.0)
        CNAUI_EFFECT_WORK
    };

    /// Mixes two inputs. Without an input, the content of the node takes its place.
    class Blend : public Effect
    {
    public:
        Blend() = default;
        explicit Blend(BlendMode mode) { setMode(mode); }
        Blend(BlendMode mode, std::shared_ptr<Effect> bottomInput, std::shared_ptr<Effect> topInput) : Blend(mode)
        {
            setBottomInput(std::move(bottomInput));
            setTopInput(std::move(topInput));
        }
        [[nodiscard]] double reach() const override { return std::max(bottomInput_.reach(), topInput_.reach()); }
        CNAUI_EFFECT_INPUT(BottomInput, bottomInput)
        CNAUI_EFFECT_INPUT(TopInput, topInput)
        CNAUI_EFFECT_VALUE(BlendMode, Mode, mode, BlendMode::SRC_OVER)
        /// Of the top input.
        CNAUI_EFFECT_VALUE(double, Opacity, opacity, 1.0)
        CNAUI_EFFECT_WORK
    };

    /// A filled rectangle in the coordinates of the node, as an input of other effects.
    class ColorInput : public Effect
    {
    public:
        ColorInput() = default;
        ColorInput(double x, double y, double width, double height, paint::Paint paint)
        {
            setX(x);
            setY(y);
            setWidth(width);
            setHeight(height);
            setPaint(std::move(paint));
        }
        CNAUI_EFFECT_VALUE(double, X, x, 0.0)
        CNAUI_EFFECT_VALUE(double, Y, y, 0.0)
        CNAUI_EFFECT_VALUE(double, Width, width, 0.0)
        CNAUI_EFFECT_VALUE(double, Height, height, 0.0)
        CNAUI_EFFECT_VALUE(paint::Paint, Paint, paint, paint::Color::RED)
        CNAUI_EFFECT_WORK
    };

    /// An image at a place in the coordinates of the node, as an input of other effects.
    class ImageInput : public Effect
    {
    public:
        ImageInput() = default;
        explicit ImageInput(std::shared_ptr<image::Image> source, double x = 0, double y = 0)
        {
            setSource(std::move(source));
            setX(x);
            setY(y);
        }
        CNAUI_EFFECT_VALUE(std::shared_ptr<image::Image>, Source, source, nullptr)
        CNAUI_EFFECT_VALUE(double, X, x, 0.0)
        CNAUI_EFFECT_VALUE(double, Y, y, 0.0)
        CNAUI_EFFECT_WORK
    };

    /// Moves the corners of the content to four points. The mouse still hits the node at its old place.
    class PerspectiveTransform : public Effect
    {
    public:
        PerspectiveTransform() = default;
        PerspectiveTransform(double ulx, double uly, double urx, double ury, double lrx, double lry, double llx, double lly)
        {
            setUlx(ulx);
            setUly(uly);
            setUrx(urx);
            setUry(ury);
            setLrx(lrx);
            setLry(lry);
            setLlx(llx);
            setLly(lly);
        }
        [[nodiscard]] double reach() const override { return EVERYWHERE; }
        CNAUI_EFFECT_INPUT(Input, input)
        CNAUI_EFFECT_VALUE(double, Ulx, ulx, 0.0)
        CNAUI_EFFECT_VALUE(double, Uly, uly, 0.0)
        CNAUI_EFFECT_VALUE(double, Urx, urx, 0.0)
        CNAUI_EFFECT_VALUE(double, Ury, ury, 0.0)
        CNAUI_EFFECT_VALUE(double, Lrx, lrx, 0.0)
        CNAUI_EFFECT_VALUE(double, Lry, lry, 0.0)
        CNAUI_EFFECT_VALUE(double, Llx, llx, 0.0)
        CNAUI_EFFECT_VALUE(double, Lly, lly, 0.0)
        CNAUI_EFFECT_WORK
    };

    /// A grid of numbers, up to four at each place.
    class FloatMap
    {
    public:
        FloatMap() : FloatMap(1, 1) {}
        FloatMap(int width, int height);
        [[nodiscard]] int getWidth() const { return width_; }
        [[nodiscard]] int getHeight() const { return height_; }
        /// Samples inside the new size are kept.
        /// @{
        void setWidth(int width) { resize(width, height_); }
        void setHeight(int height) { resize(width_, height); }
        /// @}
        void setSample(int x, int y, int band, float s);
        void setSamples(int x, int y, float s0) { setSample(x, y, 0, s0); }
        void setSamples(int x, int y, float s0, float s1)
        {
            setSample(x, y, 0, s0);
            setSample(x, y, 1, s1);
        }
        void setSamples(int x, int y, float s0, float s1, float s2)
        {
            setSamples(x, y, s0, s1);
            setSample(x, y, 2, s2);
        }
        void setSamples(int x, int y, float s0, float s1, float s2, float s3)
        {
            setSamples(x, y, s0, s1);
            setSample(x, y, 2, s2);
            setSample(x, y, 3, s3);
        }
        /// CNAUI extension.
        [[nodiscard]] float getSample(int x, int y, int band) const { return samples_[index(x, y, band)]; }

    private:
        void resize(int width, int height);
        [[nodiscard]] std::size_t index(int x, int y, int band) const;
        int width_, height_;
        std::vector<float> samples_;
    };

    /// Takes each pixel from another place, which a map tells in parts of the size of the content.
    /// Changes of the map itself are noticed when it is set again.
    class DisplacementMap : public Effect
    {
    public:
        DisplacementMap() = default;
        explicit DisplacementMap(std::shared_ptr<FloatMap> mapData, double offsetX = 0, double offsetY = 0, double scaleX = 1, double scaleY = 1)
        {
            setMapData(std::move(mapData));
            setOffsetX(offsetX);
            setOffsetY(offsetY);
            setScaleX(scaleX);
            setScaleY(scaleY);
        }
        [[nodiscard]] double reach() const override { return EVERYWHERE; }
        [[nodiscard]] beans::property::Property<bool>& wrapProperty() { return wrap_; }
        [[nodiscard]] bool isWrap() const { return wrap_.get(); }
        void setWrap(bool wrap) { wrap_.set(wrap); }

    private:
        css::OwnedProperty<bool> wrap_{this, "wrap", false, [this] { changed(); }};
        CNAUI_EFFECT_INPUT(Input, input)
        CNAUI_EFFECT_VALUE(std::shared_ptr<FloatMap>, MapData, mapData, std::make_shared<FloatMap>())
        CNAUI_EFFECT_VALUE(double, OffsetX, offsetX, 0.0)
        CNAUI_EFFECT_VALUE(double, OffsetY, offsetY, 0.0)
        CNAUI_EFFECT_VALUE(double, ScaleX, scaleX, 1.0)
        CNAUI_EFFECT_VALUE(double, ScaleY, scaleY, 1.0)
        CNAUI_EFFECT_WORK
    };

    /// The source of light of a Lighting effect.
    class Light
    {
    public:
        class Distant;
        class Point;
        class Spot;
        virtual ~Light() = default;
        Light(const Light&) = delete;
        Light& operator=(const Light&) = delete;
        /// @internal
        [[nodiscard]] beans::property::ReadOnlyProperty<std::uint64_t>& stampProperty() { return stamp_; }

    protected:
        Light() = default;
        void changed() { stamp_.store(stamp_.get() + 1); }

    private:
        css::StoredProperty<std::uint64_t> stamp_{this, "stamp", 0};
        CNAUI_EFFECT_VALUE(paint::Color, Color, color, paint::Color::WHITE)
    };
    /// Light from far away; the angles are in degrees.
    class Light::Distant : public Light
    {
    public:
        Distant() = default;
        Distant(double azimuth, double elevation, const paint::Color& color)
        {
            setAzimuth(azimuth);
            setElevation(elevation);
            setColor(color);
        }
        CNAUI_EFFECT_VALUE(double, Azimuth, azimuth, 45.0)
        CNAUI_EFFECT_VALUE(double, Elevation, elevation, 45.0)
    };
    /// Light from a point, relative to the top left corner of the content.
    class Light::Point : public Light
    {
    public:
        Point() = default;
        Point(double x, double y, double z, const paint::Color& color)
        {
            setX(x);
            setY(y);
            setZ(z);
            setColor(color);
        }
        CNAUI_EFFECT_VALUE(double, X, x, 0.0)
        CNAUI_EFFECT_VALUE(double, Y, y, 0.0)
        CNAUI_EFFECT_VALUE(double, Z, z, 0.0)
    };
    /// Light from a point in one direction.
    class Light::Spot : public Light::Point
    {
    public:
        Spot() = default;
        Spot(double x, double y, double z, double specularExponent, const paint::Color& color) : Point(x, y, z, color) { setSpecularExponent(specularExponent); }
        CNAUI_EFFECT_VALUE(double, PointsAtX, pointsAtX, 0.0)
        CNAUI_EFFECT_VALUE(double, PointsAtY, pointsAtY, 0.0)
        CNAUI_EFFECT_VALUE(double, PointsAtZ, pointsAtZ, 0.0)
        /// How narrow the light is.
        CNAUI_EFFECT_VALUE(double, SpecularExponent, specularExponent, 1.0)
    };

    /// Lights the content as if its opacity, or that of another effect, was its height.
    class Lighting : public Effect
    {
    public:
        Lighting();
        explicit Lighting(std::shared_ptr<Light> light) : Lighting() { setLight(std::move(light)); }
        [[nodiscard]] double reach() const override { return EVERYWHERE; }
        [[nodiscard]] beans::property::Property<std::shared_ptr<Light>>& lightProperty() { return light_; }
        [[nodiscard]] const std::shared_ptr<Light>& getLight() const { return light_.get(); }
        void setLight(std::shared_ptr<Light> light) { light_.set(std::move(light)); }

    private:
        util::ScopedSubscription watch_;
        css::OwnedProperty<std::shared_ptr<Light>> light_{this, "light", nullptr, [this] {
                                                              watch_ = getLight() ? util::ScopedSubscription(getLight()->stampProperty().addListener([this](const beans::Observable&) { changed(); }))
                                                                                  : util::ScopedSubscription();
                                                              changed();
                                                          }};
        CNAUI_EFFECT_INPUT(BumpInput, bumpInput)
        CNAUI_EFFECT_INPUT(ContentInput, contentInput)
        CNAUI_EFFECT_VALUE(double, DiffuseConstant, diffuseConstant, 1.0)
        CNAUI_EFFECT_VALUE(double, SpecularConstant, specularConstant, 0.3)
        CNAUI_EFFECT_VALUE(double, SpecularExponent, specularExponent, 20.0)
        CNAUI_EFFECT_VALUE(double, SurfaceScale, surfaceScale, 1.5)
        CNAUI_EFFECT_WORK
    };
}

#undef CNAUI_EFFECT_VALUE
#undef CNAUI_EFFECT_INPUT
#undef CNAUI_EFFECT_WORK
