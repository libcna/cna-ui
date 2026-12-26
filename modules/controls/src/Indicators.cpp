// SPDX-License-Identifier: MIT
// Separator, ProgressIndicator, ProgressBar and Slider.
#include <algorithm>
#include <cmath>
#include <format>

#include "CNAUI/detail/AccessibleValues.hpp"
#include "CNAUI/detail/Orientation.hpp"
#include "CNAUI/detail/UiThread.hpp"
#include "CNAUI/detail/text/TextLayout.hpp"
#include "CNAUI/scene/chart/NumberAxis.hpp"
#include "CNAUI/scene/control/ProgressBar.hpp"
#include "CNAUI/scene/control/Separator.hpp"
#include "CNAUI/scene/control/Skin.hpp"
#include "CNAUI/scene/control/Slider.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/shape/Arc.hpp"
#include "CNAUI/scene/shape/Circle.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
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
            registerChangeListener(indicator.indeterminateSegmentCount_, [this] { segmentsChanged(); });
            registerChangeListener(indicator.spinEnabled_, [this] { progressChanged(); });
        }

    protected:
        virtual void progressChanged() = 0;
        virtual void segmentsChanged() {}
        /// What style sheets tell the spinner, kept private in the control as in JavaFX's skin.
        [[nodiscard]] int segmentCount() const { return std::max(0, getSkinnable().indeterminateSegmentCount_.get()); }
        [[nodiscard]] bool spinEnabled() const { return getSkinnable().spinEnabled_.get(); }
        /// What style sheets tell the bar of a progress bar, kept private in the control as in JavaFX's skin.
        [[nodiscard]] static double barLength(const ProgressBar& bar) { return bar.indeterminateBarLength_.get(); }
        [[nodiscard]] static bool barEscape(const ProgressBar& bar) { return bar.indeterminateBarEscape_.get(); }
        [[nodiscard]] static bool barFlip(const ProgressBar& bar) { return bar.indeterminateBarFlip_.get(); }
        [[nodiscard]] static double barTime(const ProgressBar& bar) { return bar.indeterminateBarAnimationTime_.get(); }
        void update()
        {
            const auto& c = getSkinnable();
            const bool run = c.isIndeterminate() && c.getScene() != nullptr && c.isVisible();
            if (run && !running_)
                timer_ = detail::UiThread::instance().addTimer([this, start = -1LL](long long now) mutable {
                    start = start < 0 ? now : start;
                    elapsed_ = static_cast<double>(now - start) / 1e9;
                    phase_ = std::fmod(static_cast<double>(now) / 1e9, PERIOD) / PERIOD;
                    progressChanged();
                });
            else if (!run)
                timer_ = {};
            running_ = run;
            progressChanged();
        }
        [[nodiscard]] double shown() const { return std::clamp(getSkinnable().getProgress(), 0.0, 1.0); }
        /// Seconds since the animation started.
        [[nodiscard]] double elapsed() const { return elapsed_; }
        double phase_ = 0;

    private:
        static constexpr double PERIOD = 1.6;
        bool running_ = false;
        double elapsed_ = 0;
        util::ScopedSubscription timer_;
    };

    namespace
    {
        /// The parts of JavaFX 21 (tools/javafx-probes/IndicatorPartsLab, IndicatorSizeLab, IndicatorTickLab and
        /// IndicatorSpinLab), in CNAUI's colours. While the progress is known a `determinate-indicator` holds a circle
        /// `indicator`, a pie `progress` on it, the `percentage` text below it and a `tick` on the pie when done; while it
        /// is unknown a `spinner` holds an unnamed ring of twelve dots `segment segmentN` that turns and lights its dots up
        /// one after another.
        class IndicatorSkin final : public ProgressSkin
        {
        public:
            explicit IndicatorSkin(ProgressIndicator& indicator)
                : ProgressSkin(indicator), determinate_(std::make_shared<layout::Pane>()), circle_(part("indicator")), pie_(part("progress")), tick_(part("tick")),
                  text_(std::make_shared<text::Text>()), spinner_(std::make_shared<layout::Pane>()), ring_(std::make_shared<layout::Pane>())
            {
                determinate_->getStyleClass().setAll("determinate-indicator");
                circle_->setShape(std::make_shared<shape::Circle>(0, 0, 1));
                pie_->setScaleShape(false);
                pie_->setCenterShape(false);
                text_->getStyleClass().setAll("text", "percentage");
                text_->setTextOrigin(VPos::TOP);
                for (const NodePtr& node : std::initializer_list<NodePtr>{circle_, pie_, text_, tick_})
                {
                    node->setManaged(false); // placed by the skin
                    node->setMouseTransparent(true);
                }
                determinate_->getChildren().setAll(circle_, pie_, text_, tick_);
                spinner_->getStyleClass().setAll("spinner");
                ring_->setManaged(false);
                ring_->setSnapToPixel(false);
                spinner_->getChildren().setAll(ring_);
                makeSegments();
                update();
            }
            // As high as the circle, the text and 2 between them; the circle is as large as the paddings of the circle, the
            // pie and the tick together, the text is as wide as "Done". Unknown progress: as large as the dots unturned,
            // whatever the font; JavaFX tells the size of the turned ring, which changes as it turns.
            [[nodiscard]] double computePrefWidth(double, double, double right, double, double left) const override
            {
                return left + (getSkinnable().isIndeterminate() ? ringSize().first : std::max(2 * preferredRadius(), TextLayout::measure("Done", text_->getFont()))) + right;
            }
            [[nodiscard]] double computePrefHeight(double, double top, double, double bottom, double) const override
            {
                return top + (getSkinnable().isIndeterminate() ? ringSize().second : 2 * preferredRadius() + 2 + textHeight()) + bottom;
            }
            [[nodiscard]] double computeMinWidth(double, double, double, double, double) const override { return 0; }
            [[nodiscard]] double computeMinHeight(double, double, double, double, double) const override { return 0; }
            // its own preferred size, also when the program has set another, as in JavaFX
            [[nodiscard]] double computeMaxWidth(double h, double t, double r, double b, double l) const override { return computePrefWidth(h, t, r, b, l); }
            [[nodiscard]] double computeMaxHeight(double w, double t, double r, double b, double l) const override { return computePrefHeight(w, t, r, b, l); }
            void layoutChildren(double x, double y, double w, double h) override
            {
                if (getSkinnable().isIndeterminate())
                {
                    spinner_->resizeRelocate(x, y, w, h);
                    const auto [rw, rh] = ringSize();
                    const double scale = std::max(0.0, std::min(w / rw, h / rh));
                    ring_->resizeRelocate((w - rw * scale) / 2, (h - rh * scale) / 2, rw * scale, rh * scale);
                    for (std::size_t i = 0; i < segments_.size(); ++i)
                    {
                        const auto dot = this->dot(static_cast<int>(i));
                        segments_[i]->resizeRelocate(dot.getMinX() * scale, dot.getMinY() * scale, dot.getWidth() * scale, dot.getHeight() * scale);
                    }
                    return;
                }
                determinate_->resizeRelocate(x, y, w, h);
                const auto& c = control();
                const double r = std::max(0.0, std::floor(std::min(w, h - textHeight() - 2) / 2)), cx = c.snapPosition(w / 2), cy = r;
                circle_->resizeRelocate(cx - r, 0, 2 * r, 2 * r);
                radius_ = r - c.snapSpace(circle_->getPadding().getLeft());
                pie_->setVisible(radius_ > 0);
                if (radius_ > 0)
                    pie_->resizeRelocate(cx - radius_, cy - radius_, 2 * radius_, 2 * radius_);
                placePie();
                // the tick fills the square in the pie within its padding
                const double half = std::max(0.0, std::ceil((radius_ - c.snapSpace(pie_->getPadding().getLeft())) / std::sqrt(2.0)));
                tick_->resizeRelocate(cx - half, cy - half, 2 * half, 2 * half);
                const double textWidth = text_->getLayoutBounds().getWidth();
                text_->setVisible(w >= textWidth); // when there is room for it, as in JavaFX
                text_->relocate(std::round(cx - textWidth / 2), 2 * r + 2);
            }

        protected:
            void segmentsChanged() override { makeSegments(); }
            void progressChanged() override
            {
                const bool known = !getSkinnable().isIndeterminate();
                const auto& shownPart = known ? determinate_ : spinner_;
                if (getChildren().size() != 1 || getChildren().get(0) != shownPart)
                {
                    getChildren().setAll(shownPart);
                    control().requestLayout();
                }
                if (!known)
                    return turn();
                const std::string text = shown() >= 1 ? "Done" : std::format("{}%", static_cast<int>(std::round(shown() * 100))); // as JavaFX writes it
                if (text != text_->getText())
                {
                    text_->setText(text);
                    control().requestLayout();
                }
                tick_->setVisible(shown() >= 1);
                placePie();
            }

        private:
            /// The ring of twelve places at its own size, before it is scaled to the room: the dots are 22.5 from its centre,
            /// one every 30 degrees counterclockwise, the first 30 degrees above the right. As in JavaFX
            /// (IndicatorSegmentsLab), fewer segments take the first places and leave the others empty; more have no place.
            static constexpr int PLACES = 12;
            static constexpr double RING_WIDTH = 51.9646, RING_RADIUS = 22.5, RING_CENTER_Y = 26.5, DOT_HEIGHT = 7;
            [[nodiscard]] static geometry::Bounds dot(int index)
            {
                if (index >= PLACES)
                    return {0, 0, 0, 0};
                constexpr double pi = 3.14159265358979323846, dotWidth = RING_WIDTH - 2 * RING_RADIUS;
                const double angle = (index + 1) * pi / 6, cx = RING_WIDTH / 2 + RING_RADIUS * std::cos(angle), cy = RING_CENTER_Y - RING_RADIUS * std::sin(angle);
                return {cx - dotWidth / 2, cy - DOT_HEIGHT / 2, dotWidth, DOT_HEIGHT};
            }
            /// From the corner to the farthest dot.
            [[nodiscard]] std::pair<double, double> ringSize() const
            {
                double w = 0, h = 0;
                for (std::size_t i = 0; i < segments_.size(); ++i)
                {
                    const auto b = dot(static_cast<int>(i));
                    w = std::max(w, b.getMaxX());
                    h = std::max(h, b.getMaxY());
                }
                return {w, h};
            }
            void makeSegments()
            {
                const int count = segmentCount();
                segments_.clear();
                std::vector<NodePtr> dots;
                for (int i = 0; i < count; ++i)
                {
                    auto segment = std::make_shared<layout::Region>();
                    segment->getStyleClass().setAll("segment", std::format("segment{}", i));
                    segment->setShape(std::make_shared<shape::Circle>(0, 0, 1));
                    segment->setManaged(false);
                    segment->setSnapToPixel(false);
                    dots.push_back(segment);
                    segments_.push_back(std::move(segment));
                }
                ring_->getChildren().setAll(std::move(dots));
                turn();
                control().requestLayout();
            }
            /// The ring turns once counterclockwise in 3.9 seconds while the brightest dot moves on clockwise every tenth of
            /// a second; the dots behind it are dimmer by 0.8 / (segments - 1) each. Without spinning nothing moves and all
            /// dots are bright.
            void turn()
            {
                const int count = static_cast<int>(segments_.size());
                if (!spinEnabled() || count == 0)
                {
                    ring_->setRotate(0);
                    for (const auto& segment : segments_)
                        segment->setOpacity(1);
                    return;
                }
                const double seconds = elapsed();
                ring_->setRotate(360 - std::fmod(seconds * 360 / 3.9, 360));
                const int head = ((-static_cast<int>(std::floor(seconds / 0.1))) % count + count) % count;
                for (int i = 0; i < count; ++i)
                    segments_[static_cast<std::size_t>(i)]->setOpacity(count == 1 ? 1 : 1 - ((i - head + count) % count) * 0.8 / (count - 1));
            }
            void placePie()
            {
                if (radius_ <= 0)
                    return;
                auto arc = std::make_shared<shape::Arc>(radius_, radius_, radius_, radius_, 90, -360 * shown());
                arc->setType(shape::ArcType::ROUND);
                pie_->setShape(std::move(arc));
            }
            [[nodiscard]] double preferredRadius() const
            {
                const auto& c = control();
                return c.snapSpace(circle_->getPadding().getLeft()) + c.snapSpace(pie_->getPadding().getLeft()) + c.snapSpace(tick_->getPadding().getLeft());
            }
            [[nodiscard]] double textHeight() const { return TextLayout::controlLine(text_->getFont()).height; }
            std::shared_ptr<layout::Pane> determinate_;
            std::shared_ptr<layout::StackPane> circle_, pie_, tick_;
            std::shared_ptr<text::Text> text_;
            std::shared_ptr<layout::Pane> spinner_, ring_;
            std::vector<std::shared_ptr<layout::Region>> segments_;
            double radius_ = 0; ///< of the pie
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
            /// As JavaFX 21 moves the bar of an unknown progress (tools/javafx-probes/BarAnimationLab): a bar as long as
            /// -fx-indeterminate-bar-length goes from beyond the start of the track to beyond its end, or within the track
            /// without -fx-indeterminate-bar-escape, in -fx-indeterminate-bar-animation-time, starting slowly for the first 40%
            /// of the time; with -fx-indeterminate-bar-flip it comes back the same way, mirrored, else it starts again. It is
            /// moved by its translation, mirrored by its scale and cut off at the track.
            void place()
            {
                const double w = area_.getWidth(), h = area_.getHeight();
                if (!getSkinnable().isIndeterminate())
                {
                    const double width = w * shown();
                    bar_->setVisible(width >= 1);
                    bar_->setTranslateX(0);
                    bar_->setScaleX(1);
                    bar_->setClip(nullptr);
                    bar_->resizeRelocate(area_.getMinX(), area_.getMinY(), width, h);
                    return;
                }
                const auto& bar = static_cast<const ProgressBar&>(getSkinnable());
                const double length = barLength(bar), from = barEscape(bar) ? -length : 0, to = barEscape(bar) ? w : w - length;
                const double cycle = elapsed() / std::max(1e-3, barTime(bar)), u = cycle - std::floor(cycle);
                const bool back = barFlip(bar) && static_cast<long long>(std::floor(cycle)) % 2 == 1;
                const auto ease = [](double t) { return t < 0.4 ? 1.5625 * t * t : 1.25 * t - 0.25; };
                const double at = from + (to - from) * ease(back ? 1 - u : u);
                bar_->setVisible(true);
                bar_->resizeRelocate(area_.getMinX(), area_.getMinY(), length, h);
                bar_->setTranslateX(at);
                bar_->setScaleX(back ? 1 : -1);
                // the track in the bar's own coordinates, which its scale mirrors
                clip_->setX(back ? -at : length + at - w);
                clip_->setY(0);
                clip_->setWidth(w);
                clip_->setHeight(h);
                bar_->setClip(clip_);
            }
            std::shared_ptr<layout::StackPane> track_, bar_;
            std::shared_ptr<shape::Rectangle> clip_ = std::make_shared<shape::Rectangle>();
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
          indeterminate_(this, "indeterminate", true), progressColor_(this, this, "progressColor", "-fx-progress-color", paint::Color::DODGERBLUE),
          // the first values of JavaFX 21's skin (IndicatorSegmentsLab); the style sheet asks for 12 turning dots, as JavaFX's does
          indeterminateSegmentCount_(this, this, "indeterminateSegmentCount", "-fx-indeterminate-segment-count", 8), spinEnabled_(this, this, "spinEnabled", "-fx-spin-enabled", false)
    {
        getStyleClass().setAll("progress-indicator");
        setAccessibleRole(AccessibleRole::PROGRESS_INDICATOR);
        pseudoClassStateChanged(css::PseudoClass::getPseudoClass("indeterminate"), true);
        setProgress(progress);
    }
    skin::ProgressIndicatorSkin::ProgressIndicatorSkin(ProgressIndicator& control) : PublicSkin(control, [&control] { return std::make_shared<control::IndicatorSkin>(control); }) {}
    SkinPtr ProgressIndicator::createDefaultSkin() { return std::make_shared<skin::ProgressIndicatorSkin>(*this); }
    ProgressBar::ProgressBar(double progress)
        // the first values of JavaFX 21's skin (BarAnimationLab)
        : ProgressIndicator(progress), indeterminateBarLength_(this, this, "indeterminateBarLength", "-fx-indeterminate-bar-length", 60.0),
          indeterminateBarEscape_(this, this, "indeterminateBarEscape", "-fx-indeterminate-bar-escape", true),
          indeterminateBarFlip_(this, this, "indeterminateBarFlip", "-fx-indeterminate-bar-flip", true),
          indeterminateBarAnimationTime_(this, this, "indeterminateBarAnimationTime", "-fx-indeterminate-bar-animation-time", 2.0)
    {
        getStyleClass().setAll("progress-bar");
    }
    skin::ProgressBarSkin::ProgressBarSkin(ProgressBar& control) : PublicSkin(control, [&control] { return std::make_shared<control::BarSkin>(control); }) {}
    SkinPtr ProgressBar::createDefaultSkin() { return std::make_shared<skin::ProgressBarSkin>(*this); }

    // ---- Slider -------------------------------------------------------------------------------

    namespace
    {
        class SliderSkin final : public SkinBase<Slider>
        {
        public:
            explicit SliderSkin(Slider& slider) : SkinBase(slider), track_(part("track")), thumb_(part("thumb")), axis_(std::make_shared<chart::NumberAxis>())
            {
                axis_->setAutoRanging(false);
                getChildren().setAll(track_, thumb_);
                setUpAxis();
                const auto again = [this, &slider] {
                    setUpAxis();
                    slider.requestLayout();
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
            // JavaFX 21 (tools/javafx-probes/SliderTickLab): a vertical slider may be as narrow as its thumb, ticks or not,
            // while a horizontal one is as high as it asks for.
            [[nodiscard]] double computeMinWidth(double, double, double right, double, double left) const override { return left + (vertical() ? 1 : 3) * thumb_->prefWidth(-1) + right; }
            [[nodiscard]] double computeMinHeight(double, double top, double, double bottom, double) const override { return top + (vertical() ? 3 * thumb_->prefHeight(-1) : across()) + bottom; }
            [[nodiscard]] double computeMaxWidth(double, double, double, double, double) const override { return vertical() ? control().prefWidth(-1) : layout::Region::MAX_VALUE; }
            [[nodiscard]] double computeMaxHeight(double, double, double, double, double) const override { return vertical() ? layout::Region::MAX_VALUE : control().prefHeight(-1); }
            /// As in JavaFX 21 (tools/javafx-probes/SliderTickLab, SliderPlaceLab): the thumb has its size rounded up and
            /// travels the length less its own, from half its size (rounded) on; the track, as broad as it asks for
            /// rounded up, runs half its breadth beyond those ends, and the track and the axis below it, 2 apart, are
            /// in the middle across, where the thumb stands on the middle of the track. Places across and the track's
            /// length are cut to whole units; the thumb along the track is not.
            void layoutChildren(double x, double y, double w, double h) override
            {
                const double tw = std::ceil(thumb_->prefWidth(-1)), th = std::ceil(thumb_->prefHeight(-1));
                thumb_->resize(tw, th);
                const double line = vertical() ? track_->prefWidth(-1) : track_->prefHeight(-1), breadth = std::ceil(line);
                const double axis = axisShown_ ? (vertical() ? axis_->prefWidth(-1) : axis_->prefHeight(-1)) : 0, beside = axisShown_ ? GAP + axis : 0;
                const double middle = vertical() ? x + (w - beside) / 2 : y + (h - beside) / 2;
                const double trackAcross = std::trunc(middle - line / 2);
                thumbAcross_ = std::trunc(middle - (vertical() ? tw : th) / 2);
                start_ = (vertical() ? y : x) + std::round((vertical() ? th : tw) / 2);
                length_ = vertical() ? h - th : w - tw;
                const double trackStart = std::trunc(start_ - line / 2), trackLength = std::trunc(length_ + line);
                if (vertical())
                    track_->resizeRelocate(trackAcross, trackStart, breadth, trackLength);
                else
                    track_->resizeRelocate(trackStart, trackAcross, trackLength, breadth);
                if (axisShown_)
                {
                    if (vertical())
                        axis_->resizeRelocate(trackAcross + breadth + GAP, start_, axis, length_);
                    else
                        axis_->resizeRelocate(start_, trackAcross + breadth + GAP, length_, axis);
                }
                place();
            }

        private:
            static constexpr double GAP = 2;
            [[nodiscard]] bool vertical() const { return getSkinnable().getOrientation() == Orientation::VERTICAL; }
            [[nodiscard]] double along(Point2D p) const { return vertical() ? p.getY() : p.getX(); }
            [[nodiscard]] double across() const
            {
                return (vertical() ? thumb_->prefWidth(-1) : thumb_->prefHeight(-1)) + (axisShown_ ? GAP + (vertical() ? axis_->prefWidth(-1) : axis_->prefHeight(-1)) : 0);
            }
            /// The axis tells what the slider shows, as in JavaFX 21 (SliderTickLab): a minor tick more, as it counts
            /// the major one, and it is a child, the first, only while marks or numbers are shown.
            void setUpAxis()
            {
                const auto& s = getSkinnable();
                axis_->setSide(vertical() ? geometry::Side::RIGHT : geometry::Side::BOTTOM);
                axis_->setLowerBound(s.getMin());
                axis_->setUpperBound(s.getMax());
                axis_->setTickUnit(s.getMajorTickUnit());
                axis_->setMinorTickCount(s.getMinorTickCount() + 1);
                axis_->setTickMarkVisible(s.isShowTickMarks());
                axis_->setMinorTickVisible(s.isShowTickMarks());
                axis_->setTickLabelsVisible(s.isShowTickLabels());
                axis_->setTickLabelFormatter(s.getLabelFormatter());
                const bool shown = s.isShowTickMarks() || s.isShowTickLabels();
                if (shown == axisShown_)
                    return;
                axisShown_ = shown;
                if (shown)
                    getChildren().setAll(axis_, track_, thumb_);
                else
                    getChildren().setAll(track_, thumb_);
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
                const double at = start_ + part * length_ - (vertical() ? thumb_->getHeight() : thumb_->getWidth()) / 2;
                thumb_->relocate(vertical() ? thumbAcross_ : at, vertical() ? at : thumbAcross_);
            }
            std::shared_ptr<layout::StackPane> track_, thumb_;
            std::shared_ptr<chart::NumberAxis> axis_;
            bool axisShown_ = false;
            double start_ = 0, length_ = 0, thumbAcross_ = 0, grab_ = 0;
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
