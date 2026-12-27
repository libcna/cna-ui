// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/UiThread.hpp"
#include "CNAUI/scene/control/Skin.hpp"
#include "CNAUI/scene/control/SpinnerValueFactory.hpp"
#include "CNAUI/scene/control/TextField.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/util/Duration.hpp"

namespace cnaui::scene::control
{
    namespace skin
    {
        template <typename T>
        class SpinnerSkin;
    }

    /// A text field with arrows that go through a sequence of values. The editor has the keyboard.
    template <typename T>
    class Spinner : public Control
    {
    public:
        using FactoryPtr = std::shared_ptr<SpinnerValueFactory<T>>;
        /// Style classes for other places of the arrows. Without one they are at the right, one above the other.
        static constexpr const char* STYLE_CLASS_ARROWS_ON_RIGHT_HORIZONTAL = "arrows-on-right-horizontal";
        static constexpr const char* STYLE_CLASS_ARROWS_ON_LEFT_VERTICAL = "arrows-on-left-vertical";
        static constexpr const char* STYLE_CLASS_ARROWS_ON_LEFT_HORIZONTAL = "arrows-on-left-horizontal";
        static constexpr const char* STYLE_CLASS_SPLIT_ARROWS_VERTICAL = "split-arrows-vertical";
        static constexpr const char* STYLE_CLASS_SPLIT_ARROWS_HORIZONTAL = "split-arrows-horizontal";
        Spinner() : Spinner(FactoryPtr()) {}
        explicit Spinner(FactoryPtr factory)
            : valueFactory_(this, "valueFactory", nullptr, [this] { watchFactory(); }), value_(this, "value", T()), editable_(this, "editable", false),
              initialDelay_(this, this, "initialDelay", "-fx-initial-delay", util::Duration::millis(300)),
              repeatDelay_(this, this, "repeatDelay", "-fx-repeat-delay", util::Duration::millis(60))
        {
            this->getStyleClass().setAll("spinner");
            this->setAccessibleRole(AccessibleRole::SPINNER);
            editor_->editableProperty().bind(editable_);
            setValueFactory(std::move(factory));
        }
        Spinner(T min, T max, T initialValue)
            requires(std::is_same_v<T, int> || std::is_same_v<T, double>)
            : Spinner(min, max, initialValue, T(1))
        {
        }
        Spinner(T min, T max, T initialValue, T amountToStepBy)
            requires(std::is_same_v<T, int> || std::is_same_v<T, double>)
            : Spinner(std::make_shared<std::conditional_t<std::is_same_v<T, int>, IntegerSpinnerValueFactory, DoubleSpinnerValueFactory>>(min, max, initialValue, amountToStepBy))
        {
        }
        explicit Spinner(std::shared_ptr<collections::ObservableList<T>> items) : Spinner(FactoryPtr(std::make_shared<ListSpinnerValueFactory<T>>(std::move(items)))) {}

        CNAUI_READ_ONLY_PROPERTY(T, Value, value)
        CNAUI_PROPERTY(FactoryPtr, ValueFactory, valueFactory)
        CNAUI_BOOL_PROPERTY(Editable, editable)
        /// How long an arrow must be held until it repeats, and the time between two steps then.
        CNAUI_PROPERTY(util::Duration, InitialDelay, initialDelay)
        CNAUI_PROPERTY(util::Duration, RepeatDelay, repeatDelay)
        [[nodiscard]] const std::shared_ptr<TextField>& getEditor() const { return editor_; }
        /// TEXT is the accessible text, else what the editor shows; INCREMENT and DECREMENT take a step.
        [[nodiscard]] std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override
        {
            if (attribute == AccessibleAttribute::TEXT)
                return !this->getAccessibleText().empty() ? std::any(this->getAccessibleText()) : editor_->getText().empty() ? std::any() : std::any(editor_->getText());
            return Control::queryAccessibleAttribute(attribute, parameters);
        }
        void executeAccessibleAction(AccessibleAction action, const std::vector<std::any>& parameters = {}) override
        {
            if (action == AccessibleAction::INCREMENT || action == AccessibleAction::DECREMENT)
            {
                if (getValueFactory()) // a user's step without values does nothing, rather than throw out of the event
                    action == AccessibleAction::INCREMENT ? increment() : decrement();
            }
            else
                Control::executeAccessibleAction(action, parameters);
        }
        [[nodiscard]] beans::property::ReadOnlyProperty<std::shared_ptr<TextField>>& editorProperty() { return editorProperty_; }
        [[nodiscard]] beans::property::Property<std::string>& promptTextProperty() { return editor_->promptTextProperty(); }
        [[nodiscard]] const std::string& getPromptText() const { return editor_->getPromptText(); }
        void setPromptText(const std::string& text) { editor_->setPromptText(text); }
        /// Throws std::logic_error (JavaFX's IllegalStateException) without a value factory, as in JavaFX 21
        /// (tools/javafx-probes/SpinnerEditLab).
        void increment(int steps = 1)
        {
            if (!getValueFactory())
                throw std::logic_error("Can't increment Spinner with a null SpinnerValueFactory");
            commitQuietly();
            getValueFactory()->increment(steps);
        }
        void decrement(int steps = 1)
        {
            if (!getValueFactory())
                throw std::logic_error("Can't decrement Spinner with a null SpinnerValueFactory");
            commitQuietly();
            getValueFactory()->decrement(steps);
        }
        /// Takes the text of the editor over as the value; throws std::invalid_argument if the converter cannot read it.
        void commitValue()
        {
            if (isEditable() && getValueFactory() && getValueFactory()->getConverter())
            {
                getValueFactory()->setValue(getValueFactory()->getConverter()->fromString(editor_->getText()));
                showValue(); // the text may have another form, or the value be limited
            }
        }
        void cancelEdit() { showValue(); }
        /// Commits the text; if it means nothing, the value is shown again.
        void commitQuietly()
        {
            try
            {
                commitValue();
            }
            catch (const std::invalid_argument&)
            {
                cancelEdit();
            }
        }
        void requestFocus() override { editor_->requestFocus(); }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Spinner"; }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override { return std::make_shared<skin::SpinnerSkin<T>>(*this); }

    private:
        void watchFactory()
        {
            watch_ = {};
            const auto& factory = getValueFactory();
            if (!factory) // the value and the text stay, as in JavaFX 21 (SpinnerEditLab)
                return;
            watch_ = factory->valueProperty().subscribe([this, raw = factory.get()] {
                showValue(); // the editor first, as in JavaFX
                value_.store(raw->getValue());
            });
            value_.store(factory->getValue());
            showValue();
        }
        void showValue()
        {
            if (const auto& factory = getValueFactory())
                editor_->setText(factory->getConverter() ? factory->getConverter()->toString(factory->getValue()) : std::string());
        }
        std::shared_ptr<TextField> editor_ = std::make_shared<TextField>();
        css::StoredProperty<std::shared_ptr<TextField>> editorProperty_{this, "editor", editor_};
        css::OwnedProperty<FactoryPtr> valueFactory_;
        css::StoredProperty<T> value_;
        css::OwnedProperty<bool> editable_;
        css::StyleableProperty<util::Duration> initialDelay_, repeatDelay_;
        util::ScopedSubscription watch_;
    };

    namespace skin
    {
        template <typename T>
        class SpinnerSkin : public SkinBase<Spinner<T>>
        {
        public:
            explicit SpinnerSkin(Spinner<T>& spinner) : SkinBase<Spinner<T>>(spinner), up_(arrow("increment", 1)), down_(arrow("decrement", -1))
            {
                this->getChildren().setAll(spinner.getEditor(), up_, down_);
                this->keep(spinner.addEventFilter(input::KeyEvent::KEY_PRESSED, [&spinner](input::KeyEvent& event) {
                    using input::KeyCode;
                    // Without a value factory JavaFX reports the exception of the step and goes on; CNAUI does not step.
                    if (event.getCode() == KeyCode::UP && spinner.getValueFactory())
                        spinner.increment();
                    else if (event.getCode() == KeyCode::DOWN && spinner.getValueFactory())
                        spinner.decrement();
                    else if (event.getCode() == KeyCode::ENTER && spinner.isEditable())
                        spinner.commitQuietly();
                    else
                        return;
                    event.consume();
                }));
                this->keep(spinner.getStyleClass().subscribe([&spinner] { spinner.requestLayout(); }));
                this->registerChangeListener(spinner.getEditor()->focusedProperty(), [&spinner] {
                    if (!spinner.getEditor()->isFocused())
                        spinner.commitQuietly();
                });
            }
            using SkinBase<Spinner<T>>::getSkinnable;
            [[nodiscard]] double computePrefWidth(double, double, double right, double, double left) const override
            {
                // As measured in JavaFX: a spinner with its arrows at the side is as wide as a text field.
                const bool beside = place() == Place::RIGHT_VERTICAL || place() == Place::LEFT_VERTICAL;
                return left + getSkinnable().getEditor()->prefWidth(-1) + (beside ? 0 : arrowWidth() * columns()) + right;
            }
            [[nodiscard]] double computePrefHeight(double, double top, double, double bottom, double) const override { return top + getSkinnable().getEditor()->prefHeight(-1) + (place() == Place::SPLIT_VERTICAL ? 2 * arrowHeight() : 0) + bottom; }
            [[nodiscard]] double computeMinWidth(double, double, double right, double, double left) const override { return left + getSkinnable().getEditor()->minWidth(-1) + right; } // that of its text field, as in JavaFX: 16
            [[nodiscard]] double computeMinHeight(double, double, double, double, double) const override { return this->control().prefHeight(-1); }
            [[nodiscard]] double computeMaxWidth(double, double, double, double, double) const override { return this->control().prefWidth(-1); }
            [[nodiscard]] double computeMaxHeight(double, double, double, double, double) const override { return this->control().prefHeight(-1); }
            [[nodiscard]] double computeBaselineOffset(double top, double, double, double) const override { return top + (place() == Place::SPLIT_VERTICAL ? arrowHeight() : 0) + getSkinnable().getEditor()->getBaselineOffset(); }
            void layoutChildren(double x, double y, double w, double h) override
            {
                const double aw = arrowWidth(), half = std::ceil(h / 2), rest = std::max(0.0, w - aw * columns());
                const auto show = [&](double left, double upX, double downX) {
                    getSkinnable().getEditor()->resizeRelocate(x + left, y, rest, h);
                    up_->resizeRelocate(x + upX, y, aw, h);
                    down_->resizeRelocate(x + downX, y, aw, h);
                };
                switch (place())
                {
                case Place::RIGHT_VERTICAL:
                case Place::LEFT_VERTICAL:
                {
                    const bool left = place() == Place::LEFT_VERTICAL;
                    getSkinnable().getEditor()->resizeRelocate(left ? x + aw : x, y, rest, h);
                    up_->resizeRelocate(left ? x : x + w - aw, y, aw, half);
                    down_->resizeRelocate(left ? x : x + w - aw, y + half, aw, h - half);
                    break;
                }
                case Place::RIGHT_HORIZONTAL: show(0, w - aw, w - 2 * aw); break;
                case Place::LEFT_HORIZONTAL: show(2 * aw, aw, 0); break;
                case Place::SPLIT_HORIZONTAL: show(aw, w - aw, 0); break;
                case Place::SPLIT_VERTICAL:
                    const double ah = std::min(arrowHeight(), h / 3);
                    up_->resizeRelocate(x, y, w, ah);
                    getSkinnable().getEditor()->resizeRelocate(x, y + ah, w, h - 2 * ah);
                    down_->resizeRelocate(x, y + h - ah, w, ah);
                }
            }

        private:
            enum class Place { RIGHT_VERTICAL, LEFT_VERTICAL, RIGHT_HORIZONTAL, LEFT_HORIZONTAL, SPLIT_VERTICAL, SPLIT_HORIZONTAL };
            [[nodiscard]] Place place() const
            {
                const auto& classes = getSkinnable().getStyleClass();
                return classes.contains(Spinner<T>::STYLE_CLASS_ARROWS_ON_LEFT_VERTICAL) ? Place::LEFT_VERTICAL
                    : classes.contains(Spinner<T>::STYLE_CLASS_ARROWS_ON_RIGHT_HORIZONTAL) ? Place::RIGHT_HORIZONTAL
                    : classes.contains(Spinner<T>::STYLE_CLASS_ARROWS_ON_LEFT_HORIZONTAL) ? Place::LEFT_HORIZONTAL
                    : classes.contains(Spinner<T>::STYLE_CLASS_SPLIT_ARROWS_VERTICAL) ? Place::SPLIT_VERTICAL
                    : classes.contains(Spinner<T>::STYLE_CLASS_SPLIT_ARROWS_HORIZONTAL) ? Place::SPLIT_HORIZONTAL : Place::RIGHT_VERTICAL;
            }
            /// How many arrows are beside the text.
            [[nodiscard]] int columns() const
            {
                const auto at = place();
                return at == Place::SPLIT_VERTICAL ? 0 : at == Place::RIGHT_VERTICAL || at == Place::LEFT_VERTICAL ? 1 : 2;
            }
            [[nodiscard]] double arrowHeight() const { return std::ceil(std::max(up_->prefHeight(-1), down_->prefHeight(-1))); }
            [[nodiscard]] double arrowWidth() const { return std::ceil(std::max(up_->prefWidth(-1), down_->prefWidth(-1))); }
            std::shared_ptr<layout::StackPane> arrow(const std::string& name, int step)
            {
                auto shape = std::make_shared<layout::Region>();
                shape->getStyleClass().setAll(name + "-arrow");
                shape->setMaxSize(layout::Region::USE_PREF_SIZE, layout::Region::USE_PREF_SIZE);
                auto button = std::make_shared<layout::StackPane>(shape);
                button->getStyleClass().setAll(name + "-arrow-button");
                button->addEventHandler(input::MouseEvent::MOUSE_PRESSED, [this, step](input::MouseEvent& event) {
                    if (event.getButton() != input::MouseButton::PRIMARY)
                        return;
                    getSkinnable().requestFocus();
                    move(step);
                    repeat(step, getSkinnable().getInitialDelay());
                });
                button->addEventHandler(input::MouseEvent::MOUSE_RELEASED, [this](input::MouseEvent&) { timer_ = {}; });
                return button;
            }
            void move(int step)
            {
                if (getSkinnable().getValueFactory())
                    step > 0 ? getSkinnable().increment() : getSkinnable().decrement();
            }
            void repeat(int step, util::Duration delay)
            {
                timer_ = detail::UiThread::instance().schedule(std::chrono::milliseconds(static_cast<long long>(delay.toMillis())), [this, step] {
                    move(step);
                    repeat(step, getSkinnable().getRepeatDelay());
                });
            }
            std::shared_ptr<layout::StackPane> up_, down_;
            util::ScopedSubscription timer_;
        };
    }
}
