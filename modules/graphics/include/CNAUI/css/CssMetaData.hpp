// SPDX-License-Identifier: MIT
#pragma once

// javafx.css.CssMetaData
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "CNAUI/css/StyleableProperty.hpp"

namespace cnaui::css
{
    /// What the meta data of all properties have in common, whatever their types are; the type of a list of them.
    class CssMetaDataBase
    {
    public:
        virtual ~CssMetaDataBase() = default;
        CssMetaDataBase(const CssMetaDataBase&) = delete;
        CssMetaDataBase& operator=(const CssMetaDataBase&) = delete;
        /// The name in style sheets, such as -fx-spacing.
        [[nodiscard]] const std::string& getProperty() const { return property_; }
        /// Whether a value declared for an ancestor applies as well.
        [[nodiscard]] bool isInherits() const { return inherits_; }
        [[nodiscard]] const std::vector<const CssMetaDataBase*>& getSubProperties() const { return subProperties_; }
        /// The property and whether it inherits.
        [[nodiscard]] std::string toString() const { return "CssMetaData {property: " + property_ + ", inherits: " + (inherits_ ? "true" : "false") + "}"; }

    protected:
        CssMetaDataBase(std::string property, bool inherits, std::vector<const CssMetaDataBase*> subProperties)
            : property_(std::move(property)), inherits_(inherits), subProperties_(std::move(subProperties))
        {
        }

    private:
        std::string property_;
        bool inherits_;
        std::vector<const CssMetaDataBase*> subProperties_;
    };

    /// Describes a property of the class @p S that style sheets can set: its name there, how its value is read and
    /// its initial value. A program keeps one object for all nodes, as a static member, and gives it to the
    /// properties: css::SimpleStyleableDoubleProperty gap{GAP, this, "gap"}.
    ///
    /// JavaFX finds the styleable properties of a node through the lists of these objects. In CNAUI a property
    /// registers itself with its node, so that no class has to list them; the meta data only says how one is read.
    ///
    /// Where JavaFX has an anonymous subclass with isSettable() and getStyleableProperty(), derive a class, or give
    /// the function that finds the property to the constructor.
    template <class S, typename T>
    class CssMetaData : public CssMetaDataBase
    {
    public:
        /// Finds the property of a styleable, as getStyleableProperty() does.
        using Function = std::function<StyleableProperty<T>*(S&)>;

        /// @param converter one of css::converter, or anything with convert(const CssValue&, const Units&) that
        /// returns an optional value convertible to T.
        template <class Converter>
        CssMetaData(std::string property, const Converter& converter, T initialValue = T(), bool inherits = false, std::vector<const CssMetaDataBase*> subProperties = {})
            : CssMetaDataBase(std::move(property), inherits, std::move(subProperties)), initialValue_(std::move(initialValue)), read_(reader(converter))
        {
        }
        template <class Converter>
        CssMetaData(std::string property, const Converter& converter, T initialValue, bool inherits, Function function)
            : CssMetaData(std::move(property), converter, std::move(initialValue), inherits)
        {
            function_ = std::move(function);
        }

        /// Whether style sheets may set the property now. A bound property is never set.
        [[nodiscard]] virtual bool isSettable(const S& styleable) const
        {
            const auto* property = getStyleableProperty(const_cast<S&>(styleable));
            return property == nullptr || !property->isBound();
        }
        [[nodiscard]] virtual StyleableProperty<T>* getStyleableProperty(S& styleable) const { return function_ ? function_(styleable) : nullptr; }
        [[nodiscard]] virtual T getInitialValue(const S* /*styleable*/ = nullptr) const { return initialValue_; }

        /// Gives the property of the styleable a value as a style of this origin does; nothing without a property.
        void set(S& styleable, T value, StyleOrigin origin) const
        {
            if (auto* property = getStyleableProperty(styleable))
                property->applyStyle(origin, std::move(value));
        }

        /// What the style sheets have for this property, for the property itself.
        [[nodiscard]] std::optional<std::pair<T, StyleOrigin>> read(const StyleLookup& styles) const { return read_(*this, styles); }

    private:
        using Read = std::function<std::optional<std::pair<T, StyleOrigin>>(const CssMetaData&, const StyleLookup&)>;
        template <class Converter>
        static Read reader(const Converter& converter)
        {
            // A converter that needs more than one declaration, such as that of fonts, reads by itself.
            if constexpr (requires(const StyleLookup& styles) { converter.read(styles, std::string()); })
                return [converter](const CssMetaData& self, const StyleLookup& styles) -> std::optional<std::pair<T, StyleOrigin>> {
                    auto read = converter.read(styles, self.getProperty());
                    return read ? std::optional(std::pair(T(std::move(read->first)), read->second)) : std::nullopt;
                };
            else
                return [converter, name = NameId(-1)](const CssMetaData& self, const StyleLookup& styles) mutable -> std::optional<std::pair<T, StyleOrigin>> {
                    if (name < 0)
                        name = nameId(self.getProperty());
                    const auto found = styles.find(name, self.isInherits());
                    if (!found)
                        return std::nullopt;
                    auto value = converter.convert(found->value, styles.units());
                    return value ? std::optional(std::pair(static_cast<T>(std::move(*value)), found->origin)) : std::nullopt;
                };
        }
        T initialValue_;
        Read read_;
        Function function_;
    };
}
