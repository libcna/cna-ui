// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "CNAUI/beans/property/Properties.hpp"
#include "CNAUI/css/StyleConverter.hpp"

namespace cnaui::css
{
    class CssMetaDataBase;
    template <class S, typename T>
    class CssMetaData;

    /// The declarations that apply to one node, as seen by its properties.
    class StyleLookup
    {
    public:
        virtual ~StyleLookup() = default;
        struct Found
        {
            CssValue value; ///< with looked-up names already replaced
            StyleOrigin origin;
        };
        /// @param inherits whether a value declared for an ancestor applies as well.
        [[nodiscard]] virtual std::optional<Found> find(NameId property, bool inherits) const = 0;
        [[nodiscard]] virtual const Units& units() const = 0;
        /// The font that style sheets give to this node, by itself or inherited from an ancestor.
        [[nodiscard]] virtual std::optional<std::pair<scene::text::Font, StyleOrigin>> font() const = 0;
    };

    /// A property that style sheets can set.
    class StyleableBase
    {
    public:
        /// Takes the value from the style sheets, or falls back when they no longer have one.
        virtual void applyStyle(const StyleLookup& styles) = 0;
        [[nodiscard]] virtual NameId cssName() const = 0;
        [[nodiscard]] StyleOrigin getStyleOrigin() const { return origin_; }

    protected:
        ~StyleableBase() = default;
        StyleOrigin origin_ = StyleOrigin::USER_AGENT;
    };

    /// Something with styleable properties. Properties register themselves on construction and live
    /// as long as the object, because they are its members.
    class Styleable
    {
    public:
        [[nodiscard]] const std::vector<StyleableBase*>& styleableProperties() const { return properties_; }

    protected:
        ~Styleable() = default;

    private:
        template <typename T>
        friend class StyleableProperty;
        std::vector<StyleableBase*> properties_;
    };

    /// A property with an action of its owner that runs after each change, before the listeners.
    template <typename T>
    class OwnedProperty : public beans::property::Property<T>
    {
    public:
        OwnedProperty(const void* bean, std::string_view name, T initial, std::function<void()> onChange = {})
            : beans::property::Property<T>(bean, name, std::move(initial)), onChange_(std::move(onChange))
        {
        }

    protected:
        void invalidated() override
        {
            (void)this->getValue(); // stay valid, so that the next change is noticed too
            if (onChange_)
                onChange_();
        }

    private:
        std::function<void()> onChange_;
    };

    /// A property that only its owner changes. Hand it out as ReadOnlyProperty.
    template <typename T>
    class StoredProperty final : public OwnedProperty<T>
    {
    public:
        using OwnedProperty<T>::OwnedProperty;
        void store(T value) { this->storeValue(std::move(value)); }
    };

    /// Reader for StyleableProperty<Font>: combines -fx-font and its sub-properties.
    [[nodiscard]] inline std::optional<std::pair<scene::text::Font, StyleOrigin>> readFont(const StyleLookup& styles, const scene::text::Font&) { return styles.font(); }

    /// Reads a font of another name, such as -fx-tick-label-font, and its parts (-family, -size, -weight, -style).
    /// Parts that are missing come from the font of the node.
    [[nodiscard]] std::optional<std::pair<scene::text::Font, StyleOrigin>> readFontNamed(const StyleLookup& styles, const std::string& property);

    template <typename T>
    class StyleableProperty : public OwnedProperty<T>, public StyleableBase
    {
    public:
        /// Reads a value made of several declarations; returns nothing when none is present.
        using Reader = std::function<std::optional<std::pair<T, StyleOrigin>>(const StyleLookup&, const T& initial)>;

        StyleableProperty(Styleable* owner, const void* bean, std::string_view name, std::string_view cssName, T initial, std::function<void()> onChange = {},
                          bool inherits = false)
            : OwnedProperty<T>(bean, name, initial, std::move(onChange)), initial_(std::move(initial)), cssName_(nameId(cssName)), inherits_(inherits)
        {
            owner->properties_.push_back(this);
        }
        StyleableProperty(Styleable* owner, const void* bean, std::string_view name, std::string_view cssName, T initial, Reader reader, std::function<void()> onChange)
            : StyleableProperty(owner, bean, name, cssName, std::move(initial), std::move(onChange))
        {
            reader_ = std::move(reader);
        }

        /// A property that is read as its meta data say, which a program has made for its own class; include
        /// CNAUI/css/CssMetaData.hpp. These are the constructors of JavaFX's SimpleStyleableXProperty. The bean is
        /// needed, because the property registers with it.
        template <class S>
        StyleableProperty(const CssMetaData<S, T>& cssMetaData, std::type_identity_t<S>* bean, std::string_view name, T initialValue, std::function<void()> onChange = {})
            : StyleableProperty(bean, bean, name, cssMetaData.getProperty(), std::move(initialValue), std::move(onChange), cssMetaData.isInherits())
        {
            meta_ = &cssMetaData;
            reader_ = [this, &cssMetaData, bean](const StyleLookup& styles, const T&) -> std::optional<std::pair<T, StyleOrigin>> {
                if (!cssMetaData.isSettable(*bean))
                    return std::pair(this->getValue(), origin_); // stays as it is
                return cssMetaData.read(styles);
            };
        }
        template <class S>
        StyleableProperty(const CssMetaData<S, T>& cssMetaData, std::type_identity_t<S>* bean, std::string_view name)
            : StyleableProperty(cssMetaData, bean, name, cssMetaData.getInitialValue(bean))
        {
        }

        void setValue(T value) override
        {
            beans::property::Property<T>::setValue(std::move(value));
            origin_ = StyleOrigin::USER;
            saved_.reset();
        }

        /// Sets the value as a style of this origin does. A value that the program has set returns when the style
        /// sheets no longer have one.
        void applyStyle(StyleOrigin origin, T value)
        {
            if (origin > StyleOrigin::USER)
            {
                if (origin_ == StyleOrigin::USER)
                    saved_ = this->getValue();
            }
            else
                saved_.reset();
            this->storeValue(std::move(value));
            origin_ = origin;
        }

        /// The meta data that the property was made with; nullptr for the properties of CNAUI's own classes, which
        /// need none.
        [[nodiscard]] const CssMetaDataBase* getCssMetaData() const { return meta_; }

        /// Changes the initial value, as the constructor of a derived class does. Unlike setValue() this
        /// does not keep style sheets away.
        void setInitial(const T& value)
        {
            initial_ = value;
            if (origin_ != StyleOrigin::USER_AGENT)
                return;
            this->storeValue(value);
        }

        [[nodiscard]] NameId cssName() const override { return cssName_; }

        void applyStyle(const StyleLookup& styles) override
        {
            if (this->isBound())
            {
                // What the program binds is its value: it stays after unbind(), until a style sheet says otherwise.
                origin_ = StyleOrigin::USER;
                saved_.reset();
                return;
            }
            if (reader_)
            {
                if (auto read = reader_(styles, initial_); read && take(std::move(read->first), read->second))
                    return;
            }
            else if (const auto found = styles.find(cssName_, inherits_))
            {
                // Types without a converter are read by a Reader.
                if constexpr (requires { StyleConverter<T>::convert(found->value, styles.units()); })
                    if (auto value = StyleConverter<T>::convert(found->value, styles.units()); value && take(std::move(*value), found->origin))
                        return;
            }
            if (origin_ == StyleOrigin::USER)
                return;
            origin_ = StyleOrigin::USER_AGENT;
            if (saved_) // an author style that hid the program's value is gone
            {
                this->storeValue(*std::exchange(saved_, std::nullopt));
                origin_ = StyleOrigin::USER;
                return;
            }
            this->storeValue(initial_);
        }

    private:
        bool take(T value, StyleOrigin origin)
        {
            if (origin_ == StyleOrigin::USER)
            {
                if (origin == StyleOrigin::USER_AGENT)
                    return true;
                saved_ = this->getValue();
            }
            else if (origin == StyleOrigin::USER_AGENT && saved_)
                return false;
            this->storeValue(std::move(value));
            origin_ = origin;
            return true;
        }

        T initial_;
        NameId cssName_;
        bool inherits_;
        Reader reader_;
        std::optional<T> saved_;
        const CssMetaDataBase* meta_ = nullptr;
    };

    /// @name The names of JavaFX for styleable properties. One template serves all types.
    /// @{
    template <typename T>
    using StyleableObjectProperty = StyleableProperty<T>;
    using StyleableBooleanProperty = StyleableProperty<bool>;
    using StyleableDoubleProperty = StyleableProperty<double>;
    using StyleableFloatProperty = StyleableProperty<float>;
    using StyleableIntegerProperty = StyleableProperty<int>;
    using StyleableLongProperty = StyleableProperty<long long>;
    using StyleableStringProperty = StyleableProperty<std::string>;
    template <typename T>
    using SimpleStyleableObjectProperty = StyleableProperty<T>;
    using SimpleStyleableBooleanProperty = StyleableProperty<bool>;
    using SimpleStyleableDoubleProperty = StyleableProperty<double>;
    using SimpleStyleableFloatProperty = StyleableProperty<float>;
    using SimpleStyleableIntegerProperty = StyleableProperty<int>;
    using SimpleStyleableLongProperty = StyleableProperty<long long>;
    using SimpleStyleableStringProperty = StyleableProperty<std::string>;
    /// @}

    /// setInitial() for a property that is only known as Property.
    template <typename T>
    void setInitial(beans::property::Property<T>& property, const std::type_identity_t<T>& value)
    {
        dynamic_cast<StyleableProperty<T>&>(property).setInitial(value);
    }
}
