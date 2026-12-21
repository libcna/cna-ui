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
        Spinner() : Spinner(FactoryPtr()) {}
        explicit Spinner(FactoryPtr factory)
            : valueFactory_(this, "valueFactory", nullptr, [this] { watchFactory(); }), value_(this, "value", T()), editable_(this, "editable", false),
              initialDelay_(this, "initialDelay", util::Duration::millis(300)), repeatDelay_(this, "repeatDelay", util::Duration::millis(60))
        {
            this->getStyleClass().setAll("spinner");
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
        [[nodiscard]] beans::property::Property<std::string>& promptTextProperty() { return editor_->promptTextProperty(); }
        [[nodiscard]] const std::string& getPromptText() const { return editor_->getPromptText(); }
        void setPromptText(const std::string& text) { editor_->setPromptText(text); }
        void increment(int steps = 1)
        {
            commitQuietly();
            if (getValueFactory())
                getValueFactory()->increment(steps);
        }
        void decrement(int steps = 1)
        {
            commitQuietly();
            if (getValueFactory())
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
            if (const auto& factory = getValueFactory())
                watch_ = factory->valueProperty().subscribe([this, raw = factory.get()] {
                    value_.store(raw->getValue());
                    showValue();
                });
            value_.store(getValueFactory() ? getValueFactory()->getValue() : T());
            showValue();
        }
        void showValue()
        {
            const auto& factory = getValueFactory();
            editor_->setText(factory && factory->getConverter() ? factory->getConverter()->toString(factory->getValue()) : std::string());
        }
        std::shared_ptr<TextField> editor_ = std::make_shared<TextField>();
        css::OwnedProperty<FactoryPtr> valueFactory_;
        css::StoredProperty<T> value_;
        css::OwnedProperty<bool> editable_;
        css::OwnedProperty<util::Duration> initialDelay_, repeatDelay_;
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
                    if (event.getCode() == KeyCode::UP)
                        spinner.increment();
                    else if (event.getCode() == KeyCode::DOWN)
                        spinner.decrement();
                    else if (event.getCode() == KeyCode::ENTER && spinner.isEditable())
                        spinner.commitQuietly();
                    else
                        return;
                    event.consume();
                }));
                this->registerChangeListener(spinner.getEditor()->focusedProperty(), [&spinner] {
                    if (!spinner.getEditor()->isFocused())
                        spinner.commitQuietly();
                });
            }
            using SkinBase<Spinner<T>>::getSkinnable;
            [[nodiscard]] double computePrefWidth(double, double, double right, double, double left) const override { return left + getSkinnable().getEditor()->prefWidth(-1) + arrowWidth() + right; }
            [[nodiscard]] double computePrefHeight(double, double top, double, double bottom, double) const override { return top + getSkinnable().getEditor()->prefHeight(-1) + bottom; }
            [[nodiscard]] double computeMinWidth(double, double, double right, double, double left) const override { return left + arrowWidth() + 20 + right; }
            [[nodiscard]] double computeMinHeight(double, double, double, double, double) const override { return this->control().prefHeight(-1); }
            [[nodiscard]] double computeMaxWidth(double, double, double, double, double) const override { return this->control().prefWidth(-1); }
            [[nodiscard]] double computeMaxHeight(double, double, double, double, double) const override { return this->control().prefHeight(-1); }
            [[nodiscard]] double computeBaselineOffset(double top, double, double, double) const override { return top + getSkinnable().getEditor()->getBaselineOffset(); }
            void layoutChildren(double x, double y, double w, double h) override
            {
                const double aw = arrowWidth(), half = std::ceil(h / 2);
                getSkinnable().getEditor()->resizeRelocate(x, y, std::max(0.0, w - aw), h);
                up_->resizeRelocate(x + w - aw, y, aw, half);
                down_->resizeRelocate(x + w - aw, y + half, aw, h - half);
            }

        private:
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
            void move(int step) { step > 0 ? getSkinnable().increment() : getSkinnable().decrement(); }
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
