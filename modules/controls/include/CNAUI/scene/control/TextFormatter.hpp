// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <memory>
#include <string>

#include "CNAUI/beans/property/Properties.hpp"
#include "CNAUI/css/StyleableProperty.hpp"
#include "CNAUI/scene/control/IndexRange.hpp"
#include "CNAUI/util/StringConverter.hpp"
#include "CNAUI/util/converter/DefaultStringConverter.hpp"

namespace cnaui::scene::control
{
    class TextInputControl;

    /// The part of a TextFormatter that does not depend on the type of its value.
    class TextFormatterBase
    {
    public:
        /// A change that is about to happen to a text control. A filter may alter or refuse it.
        class Change
        {
        public:
            Change(TextInputControl& control, int start, int end, std::string text, int anchor, int caret)
                : control_(control), start_(start), end_(end), text_(std::move(text)), anchor_(anchor), caret_(caret)
            {
            }
            [[nodiscard]] TextInputControl& getControl() const { return control_; }
            /// The range of the present text that is replaced by getText().
            [[nodiscard]] int getRangeStart() const { return start_; }
            [[nodiscard]] int getRangeEnd() const { return end_; }
            void setRange(int start, int end);
            [[nodiscard]] const std::string& getText() const { return text_; }
            void setText(std::string text) { text_ = std::move(text); }
            /// Selection after the change.
            [[nodiscard]] int getAnchor() const { return anchor_; }
            [[nodiscard]] int getCaretPosition() const { return caret_; }
            /// @throws std::out_of_range for a place outside of the text as it will be.
            void setAnchor(int anchor);
            void setCaretPosition(int caret);
            void selectRange(int anchor, int caret)
            {
                anchor_ = anchor;
                caret_ = caret;
            }
            [[nodiscard]] IndexRange getSelection() const { return IndexRange::normalize(anchor_, caret_); }
            [[nodiscard]] int getControlCaretPosition() const;
            [[nodiscard]] int getControlAnchor() const;
            [[nodiscard]] const std::string& getControlText() const;
            /// The text as it will be.
            [[nodiscard]] std::string getControlNewText() const;
            [[nodiscard]] bool isAdded() const { return !text_.empty(); }
            [[nodiscard]] bool isDeleted() const { return start_ < end_; }
            [[nodiscard]] bool isReplaced() const { return isAdded() && isDeleted(); }
            [[nodiscard]] bool isContentChange() const { return isAdded() || isDeleted(); }

        private:
            TextInputControl& control_;
            int start_, end_;
            std::string text_;
            int anchor_, caret_;
        };
        /// Returns the change it was given, or nullptr to refuse it.
        using Filter = std::function<Change*(Change&)>;
        /// Takes the text itself as the value.
        static inline const std::shared_ptr<util::StringConverter<std::string>> IDENTITY_STRING_CONVERTER = std::make_shared<util::converter::DefaultStringConverter>();

        virtual ~TextFormatterBase() = default;
        TextFormatterBase(const TextFormatterBase&) = delete;
        TextFormatterBase& operator=(const TextFormatterBase&) = delete;
        [[nodiscard]] const Filter& getFilter() const { return filter_; }

    protected:
        explicit TextFormatterBase(Filter filter) : filter_(std::move(filter)) {}
        [[nodiscard]] virtual bool hasValue() const = 0;
        [[nodiscard]] virtual std::string valueText() const = 0;
        /// Throws when @p text has no value.
        virtual void parse(const std::string& text) = 0;
        std::function<void()> valueChanged_;

    private:
        friend class TextInputControl;
        Filter filter_;
        TextInputControl* control_ = nullptr;
    };

    /// Filters what is typed into one text control and converts between its text and a value.
    template <typename V>
    class TextFormatter final : public TextFormatterBase
    {
    public:
        using ConverterPtr = std::shared_ptr<util::StringConverter<V>>;
        explicit TextFormatter(Filter filter) : TextFormatter(nullptr, V(), std::move(filter)) {}
        explicit TextFormatter(ConverterPtr converter, V defaultValue = V(), Filter filter = nullptr)
            : TextFormatterBase(std::move(filter)), converter_(std::move(converter)), value_(this, "value", std::move(defaultValue), [this] {
                  if (valueChanged_)
                      valueChanged_();
              })
        {
        }
        [[nodiscard]] const ConverterPtr& getValueConverter() const { return converter_; }
        [[nodiscard]] beans::property::Property<V>& valueProperty() { return value_; }
        [[nodiscard]] const V& getValue() const { return value_.get(); }
        void setValue(V value) { value_.set(std::move(value)); }

    protected:
        [[nodiscard]] bool hasValue() const override { return converter_ != nullptr; }
        [[nodiscard]] std::string valueText() const override { return converter_->toString(value_.get()); }
        void parse(const std::string& text) override
        {
            if (!value_.isBound())
                value_.set(converter_->fromString(text));
        }

    private:
        ConverterPtr converter_;
        css::OwnedProperty<V> value_;
    };
}
