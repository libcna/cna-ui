// SPDX-License-Identifier: MIT
#pragma once

// javafx.css.StyleablePropertyFactory
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <utility>
#include <vector>

#include "CNAUI/css/CssMetaData.hpp"
#include "CNAUI/css/converter/Converters.hpp"

namespace cnaui::css
{
    /// Makes the styleable properties of a class of the program, and their meta data, with little to write:
    ///
    ///     class Gauge : public Region
    ///     {
    ///         static inline css::StyleablePropertyFactory<Gauge> FACTORY;
    ///         css::StyleableProperty<double> gap = FACTORY.createStyleableNumberProperty(this, "gap", "-gauge-gap", [](Gauge& g) { return &g.gap; }, 3.0);
    ///     };
    ///
    /// The factory belongs to the class, the properties to its objects: a property is a member that is made in place
    /// from what the factory returns. The meta data of a name are made once, by the first object; the initial value
    /// and the other arguments of later calls with that name are those of the first.
    ///
    /// Differences to JavaFX: the styleable is given as a pointer (this); the type of an enumeration is the argument
    /// of the template instead of its Class; an effect is a std::shared_ptr<Effect>; where JavaFX has null (a text,
    /// an enumerator) there is the default value of the type. The list of meta data of the parent class is not
    /// needed, because the properties of a node register themselves; the constructor that takes one puts it in front
    /// of getCssMetaData().
    template <class S>
    class StyleablePropertyFactory
    {
    public:
        /// Finds the property of a styleable: [](Gauge& g) { return &g.gap; }
        template <typename T>
        using Function = std::function<StyleableProperty<T>*(S&)>;
        using Effect = std::shared_ptr<scene::effect::Effect>;

        StyleablePropertyFactory() = default;
        explicit StyleablePropertyFactory(std::vector<const CssMetaDataBase*> parentCssMetaData) : all_(std::move(parentCssMetaData)) {}
        StyleablePropertyFactory(const StyleablePropertyFactory&) = delete;
        StyleablePropertyFactory& operator=(const StyleablePropertyFactory&) = delete;

        /// The meta data of the parent, if given, and then those that this factory has made, in the order of making.
        [[nodiscard]] const std::vector<const CssMetaDataBase*>& getCssMetaData() const { return all_; }

        /// @name Boolean
        /// The initial value is false and the property does not inherit, unless said otherwise. The call without a function needs
        /// meta data of that name made before and throws std::out_of_range otherwise.
        /// @{
        [[nodiscard]] StyleableProperty<bool> createStyleableBooleanProperty(S* styleable, const std::string& propertyName, const std::string& cssProperty, Function<bool> function,
                                                                  bool initialValue = false, bool inherits = false)
        {
            return StyleableProperty<bool>(createBooleanCssMetaData(cssProperty, std::move(function), initialValue, inherits), styleable, propertyName, initialValue);
        }
        [[nodiscard]] StyleableProperty<bool> createStyleableBooleanProperty(S* styleable, const std::string& propertyName, const std::string& cssProperty)
        {
            return StyleableProperty<bool>(existing<bool>(cssProperty), styleable, propertyName);
        }
        const CssMetaData<S, bool>& createBooleanCssMetaData(const std::string& property, Function<bool> function, bool initialValue = false, bool inherits = false)
        {
            return make<bool>(property, converter::BooleanConverter::getInstance(), std::move(function), std::move(initialValue), inherits);
        }
        /// @}

        /// @name Color
        /// The initial value is Color::BLACK and the property does not inherit, unless said otherwise. The call without a function needs
        /// meta data of that name made before and throws std::out_of_range otherwise.
        /// @{
        [[nodiscard]] StyleableProperty<scene::paint::Color> createStyleableColorProperty(S* styleable, const std::string& propertyName, const std::string& cssProperty, Function<scene::paint::Color> function,
                                                                               scene::paint::Color initialValue = scene::paint::Color::BLACK, bool inherits = false)
        {
            return StyleableProperty<scene::paint::Color>(createColorCssMetaData(cssProperty, std::move(function), initialValue, inherits), styleable, propertyName, initialValue);
        }
        [[nodiscard]] StyleableProperty<scene::paint::Color> createStyleableColorProperty(S* styleable, const std::string& propertyName, const std::string& cssProperty)
        {
            return StyleableProperty<scene::paint::Color>(existing<scene::paint::Color>(cssProperty), styleable, propertyName);
        }
        const CssMetaData<S, scene::paint::Color>& createColorCssMetaData(const std::string& property, Function<scene::paint::Color> function, scene::paint::Color initialValue = scene::paint::Color::BLACK, bool inherits = false)
        {
            return make<scene::paint::Color>(property, converter::ColorConverter::getInstance(), std::move(function), std::move(initialValue), inherits);
        }
        /// @}

        /// @name Duration
        /// The initial value is Duration::UNKNOWN and the property does not inherit, unless said otherwise. The call without a function needs
        /// meta data of that name made before and throws std::out_of_range otherwise.
        /// @{
        [[nodiscard]] StyleableProperty<util::Duration> createStyleableDurationProperty(S* styleable, const std::string& propertyName, const std::string& cssProperty, Function<util::Duration> function,
                                                                             util::Duration initialValue = util::Duration::UNKNOWN, bool inherits = false)
        {
            return StyleableProperty<util::Duration>(createDurationCssMetaData(cssProperty, std::move(function), initialValue, inherits), styleable, propertyName, initialValue);
        }
        [[nodiscard]] StyleableProperty<util::Duration> createStyleableDurationProperty(S* styleable, const std::string& propertyName, const std::string& cssProperty)
        {
            return StyleableProperty<util::Duration>(existing<util::Duration>(cssProperty), styleable, propertyName);
        }
        const CssMetaData<S, util::Duration>& createDurationCssMetaData(const std::string& property, Function<util::Duration> function, util::Duration initialValue = util::Duration::UNKNOWN, bool inherits = false)
        {
            return make<util::Duration>(property, converter::DurationConverter::getInstance(), std::move(function), std::move(initialValue), inherits);
        }
        /// @}

        /// @name Effect
        /// The initial value is nullptr and the property does not inherit, unless said otherwise. The call without a function needs
        /// meta data of that name made before and throws std::out_of_range otherwise.
        /// @{
        [[nodiscard]] StyleableProperty<Effect> createStyleableEffectProperty(S* styleable, const std::string& propertyName, const std::string& cssProperty, Function<Effect> function,
                                                                   Effect initialValue = nullptr, bool inherits = false)
        {
            return StyleableProperty<Effect>(createEffectCssMetaData(cssProperty, std::move(function), initialValue, inherits), styleable, propertyName, initialValue);
        }
        [[nodiscard]] StyleableProperty<Effect> createStyleableEffectProperty(S* styleable, const std::string& propertyName, const std::string& cssProperty)
        {
            return StyleableProperty<Effect>(existing<Effect>(cssProperty), styleable, propertyName);
        }
        const CssMetaData<S, Effect>& createEffectCssMetaData(const std::string& property, Function<Effect> function, Effect initialValue = nullptr, bool inherits = false)
        {
            return make<Effect>(property, converter::EffectConverter::getInstance(), std::move(function), std::move(initialValue), inherits);
        }
        /// @}

        /// @name Font
        /// The initial value is Font::getDefault() and the property inherits, unless said otherwise. The call without a function needs
        /// meta data of that name made before and throws std::out_of_range otherwise.
        /// @{
        [[nodiscard]] StyleableProperty<scene::text::Font> createStyleableFontProperty(S* styleable, const std::string& propertyName, const std::string& cssProperty, Function<scene::text::Font> function,
                                                                            scene::text::Font initialValue = scene::text::Font::getDefault(), bool inherits = true)
        {
            return StyleableProperty<scene::text::Font>(createFontCssMetaData(cssProperty, std::move(function), initialValue, inherits), styleable, propertyName, initialValue);
        }
        [[nodiscard]] StyleableProperty<scene::text::Font> createStyleableFontProperty(S* styleable, const std::string& propertyName, const std::string& cssProperty)
        {
            return StyleableProperty<scene::text::Font>(existing<scene::text::Font>(cssProperty), styleable, propertyName);
        }
        const CssMetaData<S, scene::text::Font>& createFontCssMetaData(const std::string& property, Function<scene::text::Font> function, scene::text::Font initialValue = scene::text::Font::getDefault(), bool inherits = true)
        {
            return make<scene::text::Font>(property, converter::FontConverter::getInstance(), std::move(function), std::move(initialValue), inherits);
        }
        /// @}

        /// @name Insets
        /// The initial value is Insets() and the property does not inherit, unless said otherwise. The call without a function needs
        /// meta data of that name made before and throws std::out_of_range otherwise.
        /// @{
        [[nodiscard]] StyleableProperty<geometry::Insets> createStyleableInsetsProperty(S* styleable, const std::string& propertyName, const std::string& cssProperty, Function<geometry::Insets> function,
                                                                             geometry::Insets initialValue = geometry::Insets(), bool inherits = false)
        {
            return StyleableProperty<geometry::Insets>(createInsetsCssMetaData(cssProperty, std::move(function), initialValue, inherits), styleable, propertyName, initialValue);
        }
        [[nodiscard]] StyleableProperty<geometry::Insets> createStyleableInsetsProperty(S* styleable, const std::string& propertyName, const std::string& cssProperty)
        {
            return StyleableProperty<geometry::Insets>(existing<geometry::Insets>(cssProperty), styleable, propertyName);
        }
        const CssMetaData<S, geometry::Insets>& createInsetsCssMetaData(const std::string& property, Function<geometry::Insets> function, geometry::Insets initialValue = geometry::Insets(), bool inherits = false)
        {
            return make<geometry::Insets>(property, converter::InsetsConverter::getInstance(), std::move(function), std::move(initialValue), inherits);
        }
        /// @}

        /// @name Paint
        /// The initial value is Color::BLACK and the property does not inherit, unless said otherwise. The call without a function needs
        /// meta data of that name made before and throws std::out_of_range otherwise.
        /// @{
        [[nodiscard]] StyleableProperty<scene::paint::Paint> createStyleablePaintProperty(S* styleable, const std::string& propertyName, const std::string& cssProperty, Function<scene::paint::Paint> function,
                                                                               scene::paint::Paint initialValue = scene::paint::Color::BLACK, bool inherits = false)
        {
            return StyleableProperty<scene::paint::Paint>(createPaintCssMetaData(cssProperty, std::move(function), initialValue, inherits), styleable, propertyName, initialValue);
        }
        [[nodiscard]] StyleableProperty<scene::paint::Paint> createStyleablePaintProperty(S* styleable, const std::string& propertyName, const std::string& cssProperty)
        {
            return StyleableProperty<scene::paint::Paint>(existing<scene::paint::Paint>(cssProperty), styleable, propertyName);
        }
        const CssMetaData<S, scene::paint::Paint>& createPaintCssMetaData(const std::string& property, Function<scene::paint::Paint> function, scene::paint::Paint initialValue = scene::paint::Color::BLACK, bool inherits = false)
        {
            return make<scene::paint::Paint>(property, converter::PaintConverter::getInstance(), std::move(function), std::move(initialValue), inherits);
        }
        /// @}

        /// @name Number
        /// The initial value is 0.0 and the property does not inherit, unless said otherwise. The call without a function needs
        /// meta data of that name made before and throws std::out_of_range otherwise.
        /// @{
        [[nodiscard]] StyleableProperty<double> createStyleableNumberProperty(S* styleable, const std::string& propertyName, const std::string& cssProperty, Function<double> function,
                                                                   double initialValue = 0.0, bool inherits = false)
        {
            return StyleableProperty<double>(createSizeCssMetaData(cssProperty, std::move(function), initialValue, inherits), styleable, propertyName, initialValue);
        }
        [[nodiscard]] StyleableProperty<double> createStyleableNumberProperty(S* styleable, const std::string& propertyName, const std::string& cssProperty)
        {
            return StyleableProperty<double>(existing<double>(cssProperty), styleable, propertyName);
        }
        const CssMetaData<S, double>& createSizeCssMetaData(const std::string& property, Function<double> function, double initialValue = 0.0, bool inherits = false)
        {
            return make<double>(property, converter::SizeConverter::getInstance(), std::move(function), std::move(initialValue), inherits);
        }
        /// @}

        /// @name String
        /// The initial value is std::string() and the property does not inherit, unless said otherwise. The call without a function needs
        /// meta data of that name made before and throws std::out_of_range otherwise.
        /// @{
        [[nodiscard]] StyleableProperty<std::string> createStyleableStringProperty(S* styleable, const std::string& propertyName, const std::string& cssProperty, Function<std::string> function,
                                                                        std::string initialValue = std::string(), bool inherits = false)
        {
            return StyleableProperty<std::string>(createStringCssMetaData(cssProperty, std::move(function), initialValue, inherits), styleable, propertyName, initialValue);
        }
        [[nodiscard]] StyleableProperty<std::string> createStyleableStringProperty(S* styleable, const std::string& propertyName, const std::string& cssProperty)
        {
            return StyleableProperty<std::string>(existing<std::string>(cssProperty), styleable, propertyName);
        }
        const CssMetaData<S, std::string>& createStringCssMetaData(const std::string& property, Function<std::string> function, std::string initialValue = std::string(), bool inherits = false)
        {
            return make<std::string>(property, converter::StringConverter::getInstance(), std::move(function), std::move(initialValue), inherits);
        }
        /// @}

        /// @name Url
        /// The initial value is std::string() and the property does not inherit, unless said otherwise. The call without a function needs
        /// meta data of that name made before and throws std::out_of_range otherwise.
        /// @{
        [[nodiscard]] StyleableProperty<std::string> createStyleableUrlProperty(S* styleable, const std::string& propertyName, const std::string& cssProperty, Function<std::string> function,
                                                                     std::string initialValue = std::string(), bool inherits = false)
        {
            return StyleableProperty<std::string>(createUrlCssMetaData(cssProperty, std::move(function), initialValue, inherits), styleable, propertyName, initialValue);
        }
        [[nodiscard]] StyleableProperty<std::string> createStyleableUrlProperty(S* styleable, const std::string& propertyName, const std::string& cssProperty)
        {
            return StyleableProperty<std::string>(existing<std::string>(cssProperty), styleable, propertyName);
        }
        const CssMetaData<S, std::string>& createUrlCssMetaData(const std::string& property, Function<std::string> function, std::string initialValue = std::string(), bool inherits = false)
        {
            return make<std::string>(property, converter::URLConverter::getInstance(), std::move(function), std::move(initialValue), inherits);
        }
        /// @}

        /// @name Enum
        /// The enumeration is the argument of the template: createStyleableEnumProperty<Pos>(this, "pos", "-gauge-pos", ...).
        /// It needs a css::StyleConverter, see CNAUI_STYLE_ENUM. The initial value is the first enumerator, where JavaFX
        /// has null. JavaFX names the call without a function createStyleableEffectProperty().
        /// @{
        template <typename E>
        [[nodiscard]] StyleableProperty<E> createStyleableEnumProperty(S* styleable, const std::string& propertyName, const std::string& cssProperty, Function<E> function, E initialValue = E(),
                                                                       bool inherits = false)
        {
            return StyleableProperty<E>(createEnumCssMetaData<E>(cssProperty, std::move(function), initialValue, inherits), styleable, propertyName, initialValue);
        }
        template <typename E>
        [[nodiscard]] StyleableProperty<E> createStyleableEnumProperty(S* styleable, const std::string& propertyName, const std::string& cssProperty)
        {
            return StyleableProperty<E>(existing<E>(cssProperty), styleable, propertyName);
        }
        template <typename E>
        const CssMetaData<S, E>& createEnumCssMetaData(const std::string& property, Function<E> function, E initialValue = E(), bool inherits = false)
        {
            return make<E>(property, converter::EnumConverter<E>::getInstance(), std::move(function), std::move(initialValue), inherits);
        }
        /// @}

    private:
        /// @throws std::invalid_argument for an empty name, std::bad_cast when the name belongs to another type.
        template <typename T, class Converter>
        const CssMetaData<S, T>& make(const std::string& property, const Converter& converter, Function<T> function, T initialValue, bool inherits)
        {
            if (property.empty())
                throw std::invalid_argument("A styleable property needs a name for style sheets");
            if (const auto found = own_.find(property); found != own_.end())
                return typed<T>(*found->second);
            auto made = std::make_unique<CssMetaData<S, T>>(property, converter, std::move(initialValue), inherits, std::move(function));
            const auto& result = *made;
            all_.push_back(made.get());
            own_.emplace(property, std::move(made));
            return result;
        }
        template <typename T>
        const CssMetaData<S, T>& existing(const std::string& property) const
        {
            if (property.empty())
                throw std::invalid_argument("A styleable property needs a name for style sheets");
            const auto found = own_.find(property);
            if (found == own_.end())
                throw std::out_of_range("No meta data were made for " + property);
            return typed<T>(*found->second);
        }
        template <typename T>
        static const CssMetaData<S, T>& typed(const CssMetaDataBase& meta)
        {
            const auto* result = dynamic_cast<const CssMetaData<S, T>*>(&meta);
            return result != nullptr ? *result : throw std::bad_cast();
        }
        std::vector<const CssMetaDataBase*> all_;
        std::map<std::string, std::unique_ptr<CssMetaDataBase>> own_;
    };
}
