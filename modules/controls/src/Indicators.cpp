// SPDX-License-Identifier: MIT
// Separator, ProgressIndicator, ProgressBar and Slider.
#include <algorithm>
#include <cmath>
#include <format>

#include "CNAUI/detail/AccessibleValues.hpp"
#include "CNAUI/detail/Orientation.hpp"
#include "CNAUI/detail/UiThread.hpp"
#include "CNAUI/detail/text/TextLayout.hpp"
#include "CNAUI/scene/control/ProgressBar.hpp"
#include "CNAUI/scene/control/Separator.hpp"
#include "CNAUI/scene/control/Skin.hpp"
#include "CNAUI/scene/control/Slider.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/shape/Shape.hpp"
#include "CNAUI/scene/text/Text.hpp"
#include "CNAUI/scene/control/skin/SeparatorSkin.hpp"
#include "CNAUI/scene/control/skin/ProgressIndicatorSkin.hpp"
#include "CNAUI/scene/control/skin/ProgressBarSkin.hpp"
#include "CNAUI/scene/control/skin/SliderSkin.hpp"

namespace cnaui::scene::control
{
    using detail::TextLayout;
    using geometry::Bounds;
    using geometry::HPos;
    using geometry::Orientation;
    using geometry::Point2D;
    using geometry::VPos;
    using input::KeyCode;
    using input::KeyEvent;
    using input::MouseEvent;

    namespace
    {
        void showOrientation(Node& node, Orientation orientation)
        {
            node.pseudoClassStateChanged(css::PseudoClass::getPseudoClass("vertical"), orientation == Orientation::VERTICAL);
            node.pseudoClassStateChanged(css::PseudoClass::getPseudoClass("horizontal"), orientation == Orientation::HORIZONTAL);
        }
        std::shared_ptr<layout::StackPane> part(const char* styleClass)
        {
            auto result = std::make_shared<layout::StackPane>();
            result->getStyleClass().setAll(styleClass);
            return result;
        }

        class SeparatorSkin final : public SkinBase<Separator>
        {
        public:
            explicit SeparatorSkin(Separator& separator) : SkinBase(separator), line_(part("line"))
            {
                getChildren().setAll(line_);
                registerChangeListener(separator.orientationProperty(), [&separator] { separator.requestLayout(); });
                registerChangeListener(separator.halignmentProperty(), [&separator] { separator.requestLayout(); });
                registerChangeListener(separator.valignmentProperty(), [&separator] { separator.requestLayout(); });
            }
            [[nodiscard]] double computePrefWidth(double, double, double right, double, double left) const override { return left + right + (vertical() ? line_->prefWidth(-1) : 10); }
            [[nodiscard]] double computePrefHeight(double, double top, double, double bottom, double) const override { return top + bottom + (vertical() ? 10 : line_->prefHeight(-1)); }
            [[nodiscard]] double computeMinWidth(double h, double t, double r, double b, double l) const override { return computePrefWidth(h, t, r, b, l); }
            [[nodiscard]] double computeMinHeight(double w, double t, double r, double b, double l) const override { return computePrefHeight(w, t, r, b, l); }
            [[nodiscard]] double computeMaxWidth(double, double, double, double, double) const override { return vertical() ? control().prefWidth(-1) : layout::Region::MAX_VALUE; }
            [[nodiscard]] double computeMaxHeight(double, double, double, double, double) const override { return vertical() ? layout::Region::MAX_VALUE : control().prefHeight(-1); }
            void layoutChildren(double x, double y, double w, double h) override
            {
                const auto& s = getSkinnable();
                if (vertical())
                {
                    const double lw = line_->prefWidth(-1);
                    line_->resizeRelocate(x + std::round(s.getHalignment() == HPos::LEFT ? 0 : s.getHalignment() == HPos::RIGHT ? w - lw : (w - lw) / 2), y, lw, h);
                }
                else
                {
                    const double lh = line_->prefHeight(-1);
                    line_->resizeRelocate(x, y + std::round(s.getValignment() == VPos::TOP ? 0 : s.getValignment() == VPos::BOTTOM ? h - lh : (h - lh) / 2), w, lh);
                }
            }

        private:
            [[nodiscard]] bool vertical() const { return getSkinnable().getOrientation() == Orientation::VERTICAL; }
            std::shared_ptr<layout::StackPane> line_;
        };
    }

    Separator::Separator(Orientation orientation)
        : orientation_(this, this, "orientation", "-fx-orientation", Orientation::HORIZONTAL, [this] { showOrientation(*this, getOrientation()); }),
          halignment_(this, this, "halignment", "-fx-halignment", HPos::CENTER), valignment_(this, this, "valignment", "-fx-valignment", VPos::CENTER)
    {
        getStyleClass().setAll("separator");
        showOrientation(*this, Orientation::HORIZONTAL);
        if (orientation != Orientation::HORIZONTAL)
            setOrientation(orientation);
    }
    skin::SeparatorSkin::SeparatorSkin(Separator& control) : PublicSkin(control, [&control] { return std::make_shared<control::SeparatorSkin>(control); }) {}
    SkinPtr Separator::createDefaultSkin() { return std::make_shared<skin::SeparatorSkin>(*this); }

    // ---- Progress -----------------------------------------------------------------------------

    /// Repeats an animation while the progress is unknown and the control can be seen.
    class ProgressSkin : public SkinBase<ProgressIndicator>
    {
    public:
        explicit ProgressSkin(ProgressIndicator& indicator) : SkinBase(indicator)
        {
            registerChangeListener(indicator.progressProperty(), [this] { update(); });
            registerChangeListener(indicator.sceneProperty(), [this] { update(); });
            registerChangeListener(indicator.visibleProperty(), [this] { update(); });
            registerChangeListener(indicator.progressColor_, [&indicator] { indicator.requestLayout(); });
        }

    protected:
        virtual void progressChanged() = 0;
        void update()
        {
            const auto& c = getSkinnable();
            const bool run = c.isIndeterminate() && c.getScene() != nullptr && c.isVisible();
            if (run && !running_)
                timer_ = detail::UiThread::instance().addTimer([this](long long now) {
                    phase_ = std::fmod(static_cast<double>(now) / 1e9, PERIOD) / PERIOD;
                    progressChanged();
                });
            else if (!run)
                timer_ = {};
            running_ = run;
            progressChanged();
        }
        [[nodiscard]] double shown() const { return std::clamp(getSkinnable().getProgress(), 0.0, 1.0); }
        [[nodiscard]] const paint::Paint& color() const { return getSkinnable().progressColor_.get(); }
        double phase_ = 0;

    private:
        static constexpr double PERIOD = 1.6;
        bool running_ = false;
        util::ScopedSubscription timer_;
    };

    namespace
    {
        class RingSkin final : public ProgressSkin
        {
            class Ring final : public layout::Region
            {
            public:
                explicit Ring(const RingSkin& skin) : skin_(skin) { setMouseTransparent(true); }
                using Region::requestRepaint;

            protected:
                void paint(detail::Painter& painter) const override
                {
                    const double size = std::min(getWidth(), getHeight()), width = std::max(2.0, size / 9), r = (size - width) / 2;
                    if (r <= 0)
                        return;
                    detail::StrokeStyle style;
                    style.width = width;
                    style.cap = shape::StrokeLineCap::ROUND;
                    const Bounds box(0, 0, size, size);
                    const auto arc = [&](double start, double length, const paint::Paint& paint) {
                        detail::Path2D path;
                        path.addArc(size / 2, size / 2, r, r, start, length);
                        painter.stroke(path, style, paint, box);
                    };
                    {
                        detail::Painter::Scope scope(painter);
                        painter.multiplyOpacity(0.2);
                        detail::Path2D whole;
                        whole.addEllipse(size / 2, size / 2, r, r);
                        painter.stroke(whole, style, skin_.color(), box);
                    }
                    if (skin_.getSkinnable().isIndeterminate())
                        arc(90 - skin_.phase_ * 360, -90, skin_.color());
                    else if (skin_.shown() > 0)
                        arc(90, -359.9 * skin_.shown(), skin_.color());
                }

            private:
                const RingSkin& skin_;
            };

        public:
            explicit RingSkin(ProgressIndicator& indicator) : ProgressSkin(indicator), ring_(std::make_shared<Ring>(*this)), text_(std::make_shared<text::Text>())
            {
                text_->getStyleClass().setAll("text", "percentage");
                text_->setTextOrigin(VPos::TOP);
                getChildren().setAll(ring_, text_);
                update();
            }
            // The sizes of JavaFX 21 (IndicatorLab.java among the probes): an indicator that knows its progress is as wide
            // as the text "Done" and as high as its circle and its text; one that does not is 52.73 by 52.5 whatever its font.
            [[nodiscard]] double computePrefWidth(double, double, double right, double, double left) const override
            {
                return left + (getSkinnable().isIndeterminate() ? 52.73 : TextLayout::measure("Done", text_->getFont())) + right;
            }
            [[nodiscard]] double computePrefHeight(double, double top, double, double bottom, double) const override
            {
                return top + (getSkinnable().isIndeterminate() ? 52.5 : 2 * radius() + textHeight()) + bottom;
            }
            [[nodiscard]] double computeMinWidth(double, double, double, double, double) const override { return 0; }
            [[nodiscard]] double computeMinHeight(double, double, double, double, double) const override { return 0; }
            [[nodiscard]] double computeMaxWidth(double, double, double, double, double) const override { return control().prefWidth(-1); }
            [[nodiscard]] double computeMaxHeight(double, double, double, double, double) const override { return control().prefHeight(-1); }
            void layoutChildren(double x, double y, double w, double h) override
            {
                const double size = std::max(0.0, std::min(w, h - textHeight()));
                ring_->resizeRelocate(x + (w - size) / 2, y + (h - textHeight() - size) / 2, size, size);
                text_->relocate(std::round(x + (w - text_->getLayoutBounds().getWidth()) / 2), std::round(y + h - textHeight() + 2));
            }

        protected:
            void progressChanged() override
            {
                const bool known = !getSkinnable().isIndeterminate();
                text_->setVisible(known);
                const std::string text = !known ? "" : shown() >= 1 ? "Done" : std::format("{}%", static_cast<int>(std::round(shown() * 100))); // as JavaFX writes it
                if (text != text_->getText())
                {
                    text_->setText(text);
                    control().requestLayout();
                }
                ring_->requestRepaint();
            }

        private:
            /// The size of the font of the control, of which the text has 0.917.
            [[nodiscard]] double em() const { return text_->getFont().getSize() / 0.917; }
            [[nodiscard]] double radius() const { return std::round(0.85 * em()); }
            /// The text with 2 above and 2 below it.
            [[nodiscard]] double textHeight() const
            {
                return getSkinnable().isIndeterminate() ? 0 : std::round(TextLayout::lineHeight(text::Font::font(text_->getFont().getFamily(), em()))) + 4;
            }
            std::shared_ptr<Ring> ring_;
            std::shared_ptr<text::Text> text_;
        };

        class BarSkin final : public ProgressSkin
        {
        public:
            explicit BarSkin(ProgressBar& bar) : ProgressSkin(bar), track_(part("track")), bar_(part("bar"))
            {
                getChildren().setAll(track_, bar_);
                update();
            }
            [[nodiscard]] double computePrefWidth(double, double, double right, double, double left) const override { return std::max(100.0, left + right); }
            [[nodiscard]] double computePrefHeight(double, double top, double, double bottom, double) const override { return top + bar_->prefHeight(-1) + bottom; }
            [[nodiscard]] double computeMinWidth(double, double, double, double, double) const override { return 0; }
            [[nodiscard]] double computeMinHeight(double, double, double, double, double) const override { return 0; }
            [[nodiscard]] double computeMaxWidth(double, double, double, double, double) const override { return control().prefWidth(-1); }
            [[nodiscard]] double computeMaxHeight(double, double, double, double, double) const override { return control().prefHeight(-1); }
            void layoutChildren(double x, double y, double w, double h) override
            {
                track_->resizeRelocate(x, y, w, h);
                area_ = {x, y, w, h};
                place();
            }

        protected:
            void progressChanged() override { place(); }

        private:
            void place()
            {
                const double w = area_.getWidth();
                double from = 0, width = w * shown();
                if (getSkinnable().isIndeterminate())
                {
                    width = w * 0.3;
                    from = (w - width) * (0.5 - 0.5 * std::cos(phase_ * 2 * 3.14159265358979323846));
                }
                bar_->setVisible(width >= 1);
                bar_->resizeRelocate(area_.getMinX() + from, area_.getMinY(), width, area_.getHeight());
            }
            std::shared_ptr<layout::StackPane> track_, bar_;
            Bounds area_;
        };
    }

    ProgressIndicator::ProgressIndicator(double progress)
        : progress_(this, "progress", INDETERMINATE_PROGRESS,
                    [this] {
                        indeterminate_.store(getProgress() < 0);
                        pseudoClassStateChanged(css::PseudoClass::getPseudoClass("indeterminate"), isIndeterminate());
                        pseudoClassStateChanged(css::PseudoClass::getPseudoClass("determinate"), !isIndeterminate());
                    }),
          indeterminate_(this, "indeterminate", true), progressColor_(this, this, "progressColor", "-fx-progress-color", paint::Color::DODGERBLUE)
    {
        getStyleClass().setAll("progress-indicator");
        setAccessibleRole(AccessibleRole::PROGRESS_INDICATOR);
        pseudoClassStateChanged(css::PseudoClass::getPseudoClass("indeterminate"), true);
        setProgress(progress);
    }
    skin::ProgressIndicatorSkin::ProgressIndicatorSkin(ProgressIndicator& control) : PublicSkin(control, [&control] { return std::make_shared<control::RingSkin>(control); }) {}
    SkinPtr ProgressIndicator::createDefaultSkin() { return std::make_shared<skin::ProgressIndicatorSkin>(*this); }
    ProgressBar::ProgressBar(double progress) : ProgressIndicator(progress) { getStyleClass().setAll("progress-bar"); }
    skin::ProgressBarSkin::ProgressBarSkin(ProgressBar& control) : PublicSkin(control, [&control] { return std::make_shared<control::BarSkin>(control); }) {}
    SkinPtr ProgressBar::createDefaultSkin() { return std::make_shared<skin::ProgressBarSkin>(*this); }

    // ---- Slider -------------------------------------------------------------------------------

    namespace
    {
        class SliderSkin final : public SkinBase<Slider>
        {
            /// Marks and numbers along the track.
            class Axis final : public layout::Region
            {
            public:
                explicit Axis(const Slider& slider) : slider_(slider), color_(this, this, "tickLabelFill", "-fx-tick-label-fill", paint::Color::BLACK)
                {
                    getStyleClass().add("axis");
                    setMouseTransparent(true);
                }
                using Region::requestRepaint;
                double inset = 0;
                [[nodiscard]] double depth() const
                {
                    double result = slider_.isShowTickMarks() ? MAJOR + 2 : 0;
                    if (slider_.isShowTickLabels())
                    {
                        double label = TextLayout::lineHeight(font_);
                        if (slider_.getOrientation() == Orientation::VERTICAL)
                            for_each([&](double value, bool major) { label = major ? std::max(label, TextLayout::measure(text(value), font_)) : label; });
                        result += label;
                    }
                    return std::ceil(result);
                }

            protected:
                void paint(detail::Painter& painter) const override
                {
                    const bool vertical = slider_.getOrientation() == Orientation::VERTICAL;
                    const double length = (vertical ? getHeight() : getWidth()) - 2 * inset, range = slider_.getMax() - slider_.getMin();
                    if (range <= 0 || length <= 0)
                        return;
                    double end = -1e9;
                    for_each([&](double value, bool major) {
                        double at = (value - slider_.getMin()) / range * length;
                        at = std::floor(inset + (vertical ? length - at : at));
                        const double size = major ? MAJOR : MINOR;
                        if (slider_.isShowTickMarks())
                            painter.fillRect(vertical ? Bounds(0, at, size, 1) : Bounds(at, 0, 1, size), color_.get());
                        if (!major || !slider_.isShowTickLabels())
                            return;
                        const TextLayout label(text(value), font_);
                        const double from = slider_.isShowTickMarks() ? MAJOR + 2 : 0, extent = vertical ? label.height() : label.width();
                        const double start = at - extent / 2;
                        if (vertical ? start + extent > -end && end != -1e9 : start < end) // no room beside the last one
                            return;
                        const double x = vertical ? from : std::round(start), y = vertical ? std::round(start) : from;
                        const detail::Painter::Scope scope(painter);
                        if (detail::isRightToLeft(*this)) // the axis is mirrored, its numbers are not
                            painter.concat(transform::Matrix(-1, 0, 2 * x + std::ceil(label.width()), 0, 1, 0));
                        label.paint(painter, x, y, color_.get());
                        end = vertical ? -start : start + extent + 2;
                    });
                }

            private:
                static constexpr double MAJOR = 6, MINOR = 3;
                template <typename F>
                void for_each(F f) const
                {
                    const double unit = slider_.getMajorTickUnit(), low = slider_.getMin(), high = slider_.getMax();
                    if (unit <= 0 || (high - low) / unit > 1000)
                        return;
                    const int between = std::max(0, slider_.getMinorTickCount());
                    for (int i = 0; low + i * unit <= high + unit * 1e-9; ++i)
                    {
                        f(low + i * unit, true);
                        for (int k = 1; k <= between; ++k)
                            if (const double value = low + (i + static_cast<double>(k) / (between + 1)) * unit; value < high)
                                f(value, false);
                    }
                }
                [[nodiscard]] std::string text(double value) const
                {
                    return slider_.getLabelFormatter() ? slider_.getLabelFormatter()->toString(value) : std::format("{}", std::round(value * 1e6) / 1e6);
                }
                const Slider& slider_;
                css::StyleableProperty<paint::Paint> color_;
                text::Font font_{11};
            };

        public:
            explicit SliderSkin(Slider& slider) : SkinBase(slider), track_(part("track")), thumb_(part("thumb")), axis_(std::make_shared<Axis>(slider))
            {
                getChildren().setAll(track_, axis_, thumb_);
                const auto again = [this, &slider] {
                    slider.requestLayout();
                    axis_->requestRepaint();
                };
                for (auto* property : {&slider.minProperty(), &slider.maxProperty(), &slider.majorTickUnitProperty()})
                    registerChangeListener(*property, again);
                registerChangeListener(slider.valueProperty(), [this] { place(); });
                registerChangeListener(slider.orientationProperty(), again);
                registerChangeListener(slider.minorTickCountProperty(), again);
                registerChangeListener(slider.showTickLabelsProperty(), again);
                registerChangeListener(slider.showTickMarksProperty(), again);
                registerChangeListener(slider.labelFormatterProperty(), again);
                consumeMouseEvents(true);
                keep(slider.addEventHandler(MouseEvent::MOUSE_PRESSED, [this, &slider](MouseEvent& event) {
                    slider.requestFocus();
                    if (event.getButton() != input::MouseButton::PRIMARY)
                        return;
                    const Point2D p(event.getX(), event.getY());
                    const auto thumb = thumb_->getBoundsInParent();
                    slider.setValueChanging(true);
                    grab_ = thumb.contains(p) ? along(p) - along({thumb.getCenterX(), thumb.getCenterY()}) : 0;
                    moveTo(along(p) - grab_);
                }));
                keep(slider.addEventHandler(MouseEvent::MOUSE_DRAGGED, [this, &slider](MouseEvent& event) {
                    if (slider.isValueChanging())
                        moveTo(along({event.getX(), event.getY()}) - grab_);
                }));
                keep(slider.addEventHandler(MouseEvent::MOUSE_RELEASED, [&slider](MouseEvent&) {
                    if (!slider.isValueChanging())
                        return;
                    slider.setValueChanging(false);
                    slider.adjustValue(slider.getValue());
                }));
                keep(slider.addEventHandler(KeyEvent::KEY_PRESSED, [this, &slider](KeyEvent& event) {
                    const KeyCode code = detail::logicalKey(slider, event.getCode());
                    if (code == (vertical() ? KeyCode::DOWN : KeyCode::LEFT))
                        slider.decrement();
                    else if (code == (vertical() ? KeyCode::UP : KeyCode::RIGHT))
                        slider.increment();
                    else if (code == KeyCode::HOME)
                        slider.adjustValue(slider.getMin());
                    else if (code == KeyCode::END)
                        slider.adjustValue(slider.getMax());
                    else
                        return;
                    event.consume();
                }));
            }
            [[nodiscard]] double computePrefWidth(double, double, double right, double, double left) const override { return left + (vertical() ? across() : 140) + right; }
            [[nodiscard]] double computePrefHeight(double, double top, double, double bottom, double) const override { return top + (vertical() ? 140 : across()) + bottom; }
            [[nodiscard]] double computeMinWidth(double, double, double right, double, double left) const override { return left + (vertical() ? across() : 3 * thumb_->prefWidth(-1)) + right; }
            [[nodiscard]] double computeMinHeight(double, double top, double, double bottom, double) const override { return top + (vertical() ? 3 * thumb_->prefHeight(-1) : across()) + bottom; }
            [[nodiscard]] double computeMaxWidth(double, double, double, double, double) const override { return vertical() ? control().prefWidth(-1) : layout::Region::MAX_VALUE; }
            [[nodiscard]] double computeMaxHeight(double, double, double, double, double) const override { return vertical() ? layout::Region::MAX_VALUE : control().prefHeight(-1); }
            void layoutChildren(double x, double y, double w, double h) override
            {
                const double tw = thumb_->prefWidth(-1), th = thumb_->prefHeight(-1);
                thumb_->resize(tw, th);
                const bool ticks = getSkinnable().isShowTickMarks() || getSkinnable().isShowTickLabels();
                axis_->setVisible(ticks);
                const double free = (vertical() ? w : h) - across();
                const double line = vertical() ? track_->prefWidth(-1) : track_->prefHeight(-1);
                if (vertical())
                {
                    middle_ = x + free / 2 + tw / 2;
                    start_ = y + th / 2;
                    length_ = h - th;
                    track_->resizeRelocate(std::round(middle_ - line / 2), y, line, h);
                    axis_->inset = th / 2;
                    axis_->resizeRelocate(std::round(middle_ + tw / 2) + GAP, y, axis_->depth(), h);
                }
                else
                {
                    middle_ = y + free / 2 + th / 2;
                    start_ = x + tw / 2;
                    length_ = w - tw;
                    track_->resizeRelocate(x, std::round(middle_ - line / 2), w, line);
                    axis_->inset = tw / 2;
                    axis_->resizeRelocate(x, std::round(middle_ + th / 2) + GAP, w, axis_->depth());
                }
                place();
            }

        private:
            static constexpr double GAP = 2;
            [[nodiscard]] bool vertical() const { return getSkinnable().getOrientation() == Orientation::VERTICAL; }
            [[nodiscard]] double along(Point2D p) const { return vertical() ? p.getY() : p.getX(); }
            [[nodiscard]] double across() const
            {
                const bool ticks = getSkinnable().isShowTickMarks() || getSkinnable().isShowTickLabels();
                return (vertical() ? thumb_->prefWidth(-1) : thumb_->prefHeight(-1)) + (ticks ? GAP + axis_->depth() : 0);
            }
            void moveTo(double position)
            {
                auto& s = getSkinnable();
                if (length_ <= 0)
                    return;
                double part = std::clamp((position - start_) / length_, 0.0, 1.0);
                part = vertical() ? 1 - part : part;
                s.setValue(s.getMin() + part * (s.getMax() - s.getMin()));
            }
            void place()
            {
                const auto& s = getSkinnable();
                const double range = s.getMax() - s.getMin();
                double part = range > 0 ? (s.getValue() - s.getMin()) / range : 0;
                part = vertical() ? 1 - part : part;
                const double at = start_ + part * length_, tw = thumb_->getWidth(), th = thumb_->getHeight();
                thumb_->relocate(std::round((vertical() ? middle_ : at) - tw / 2), std::round((vertical() ? at : middle_) - th / 2));
            }
            std::shared_ptr<layout::StackPane> track_, thumb_;
            std::shared_ptr<Axis> axis_;
            double start_ = 0, length_ = 0, middle_ = 0, grab_ = 0;
        };
    }

    Slider::Slider(double min, double max, double value)
        : min_(this, "min", min,
               [this] {
                   if (getMin() > getMax()) // the limits push each other, as in JavaFX
                       setMax(getMin());
                   limit();
               }),
          max_(this, "max", max,
               [this] {
                   if (getMax() < getMin())
                       setMin(getMax());
                   limit();
               }),
          value_(this, "value", value, [this] { limit(); }), valueChanging_(this, "valueChanging", false),
          orientation_(this, this, "orientation", "-fx-orientation", Orientation::HORIZONTAL, [this] { showOrientation(*this, getOrientation()); }),
          showTickLabels_(this, this, "showTickLabels", "-fx-show-tick-labels", false), showTickMarks_(this, this, "showTickMarks", "-fx-show-tick-marks", false),
          majorTickUnit_(this, this, "majorTickUnit", "-fx-major-tick-unit", 25,
                         [this] {
                             if (getMajorTickUnit() <= 0) // as in JavaFX
                                 throw std::invalid_argument("MajorTickUnit cannot be less than or equal to zero.");
                         }), minorTickCount_(this, this, "minorTickCount", "-fx-minor-tick-count", 3),
          snapToTicks_(this, this, "snapToTicks", "-fx-snap-to-ticks", false), blockIncrement_(this, this, "blockIncrement", "-fx-block-increment", 10), labelFormatter_(this, "labelFormatter", nullptr)
    {
        getStyleClass().setAll("slider");
        setAccessibleRole(AccessibleRole::SLIDER);
        css::setInitial(focusTraversableProperty(), true);
        showOrientation(*this, Orientation::HORIZONTAL);
        limit();
    }
    skin::SliderSkin::SliderSkin(Slider& control) : PublicSkin(control, [&control] { return std::make_shared<control::SliderSkin>(control); }) {}
    SkinPtr Slider::createDefaultSkin() { return std::make_shared<skin::SliderSkin>(*this); }
    void Slider::limit()
    {
        if (std::isnan(getValue())) // stays what it is, as in JavaFX; limiting it would never end
            return;
        const double limited = std::clamp(getValue(), getMin(), std::max(getMin(), getMax()));
        if (limited != getValue() && !value_.isBound())
            setValue(limited);
    }
    void Slider::adjustValue(double newValue)
    {
        newValue = std::clamp(newValue, getMin(), std::max(getMin(), getMax()));
        if (isSnapToTicks() && getMajorTickUnit() > 0)
        {
            const double unit = getMajorTickUnit() / (std::max(0, getMinorTickCount()) + 1);
            newValue = std::min(getMax(), getMin() + std::round((newValue - getMin()) / unit) * unit);
        }
        setValue(newValue);
    }

    std::any ProgressIndicator::queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters)
    {
        switch (attribute)
        {
        case AccessibleAttribute::VALUE: return getProgress();
        case AccessibleAttribute::MIN_VALUE: return 0.0;
        case AccessibleAttribute::MAX_VALUE: return 1.0;
        case AccessibleAttribute::INDETERMINATE: return isIndeterminate();
        default: return Control::queryAccessibleAttribute(attribute, parameters);
        }
    }
    std::any ProgressBar::queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters)
    {
        return attribute == AccessibleAttribute::ORIENTATION ? std::any(geometry::Orientation::HORIZONTAL) : ProgressIndicator::queryAccessibleAttribute(attribute, parameters);
    }
    std::any Slider::queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters)
    {
        switch (attribute)
        {
        case AccessibleAttribute::VALUE: return getValue();
        case AccessibleAttribute::MIN_VALUE: return getMin();
        case AccessibleAttribute::MAX_VALUE: return getMax();
        case AccessibleAttribute::ORIENTATION: return getOrientation();
        default: return Control::queryAccessibleAttribute(attribute, parameters);
        }
    }
    void Slider::executeAccessibleAction(AccessibleAction action, const std::vector<std::any>& parameters)
    {
        if (action == AccessibleAction::INCREMENT)
            increment();
        else if (action == AccessibleAction::DECREMENT)
            decrement();
        else if (action == AccessibleAction::SET_VALUE)
        {
            if (const auto value = cnaui::detail::accessibleNumber(parameters))
                setValue(*value);
        }
        else
            Control::executeAccessibleAction(action, parameters);
    }
}
