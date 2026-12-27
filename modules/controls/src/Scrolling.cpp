// SPDX-License-Identifier: MIT
#include <algorithm>
#include <cmath>

#include "CNAUI/detail/AccessibleValues.hpp"
#include "CNAUI/detail/Orientation.hpp"
#include "CNAUI/detail/UiThread.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/control/ScrollBar.hpp"
#include "CNAUI/scene/control/ScrollPane.hpp"
#include "CNAUI/scene/control/Skin.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/control/skin/ScrollBarSkin.hpp"
#include "CNAUI/scene/control/skin/ScrollPaneSkin.hpp"

namespace cnaui::css
{
    CNAUI_STYLE_ENUM(scene::control::ScrollPane::ScrollBarPolicy, {"never", E::NEVER}, {"always", E::ALWAYS}, {"as-needed", E::AS_NEEDED})
}

namespace cnaui::scene::control
{
    using geometry::Orientation;
    using geometry::Bounds;
    using geometry::Point2D;
    using input::KeyCode;
    using input::KeyEvent;
    using input::MouseButton;
    using input::MouseEvent;
    using input::ScrollEvent;

    // ---- ScrollBar ----------------------------------------------------------------------------

    namespace
    {
        class ScrollBarSkin final : public SkinBase<ScrollBar>
        {
        public:
            explicit ScrollBarSkin(ScrollBar& bar)
                : SkinBase(bar), track_(std::make_shared<layout::StackPane>()), thumb_(std::make_shared<layout::StackPane>()), less_(std::make_shared<layout::StackPane>()),
                  more_(std::make_shared<layout::StackPane>()), back_(std::make_shared<layout::StackPane>())
            {
                track_->getStyleClass().setAll("track");
                thumb_->getStyleClass().setAll("thumb");
                // An arrow at each end, with the style classes of JavaFX: a press moves by a unit, and again while it lasts.
                const auto arrow = [this, &bar](const std::shared_ptr<layout::StackPane>& button, const char* name, bool forward) {
                    button->getStyleClass().setAll(std::string(name) + "-button");
                    auto shape = std::make_shared<layout::Region>();
                    shape->getStyleClass().setAll(std::string(name) + "-arrow");
                    shape->setMaxSize(layout::Region::USE_PREF_SIZE, layout::Region::USE_PREF_SIZE);
                    button->getChildren().add(shape);
                    keep(button->addEventHandler(MouseEvent::MOUSE_PRESSED, [this, forward](MouseEvent& event) {
                        if (event.getButton() == MouseButton::PRIMARY)
                            nudge(forward, std::chrono::milliseconds(350));
                    }));
                    keep(button->addEventHandler(MouseEvent::MOUSE_RELEASED, [this](MouseEvent&) { repeat_ = {}; }));
                    (void)bar;
                };
                arrow(less_, "decrement", false);
                arrow(more_, "increment", true);
                back_->getStyleClass().setAll("track-background"); // behind all of the bar, for style sheets that paint it
                back_->setMouseTransparent(true);
                getChildren().setAll(back_, track_, thumb_, less_, more_);
                for (auto* property : {&bar.minProperty(), &bar.maxProperty(), &bar.valueProperty(), &bar.visibleAmountProperty()})
                    registerChangeListener(*property, [&bar] { bar.requestLayout(); });
                registerChangeListener(bar.orientationProperty(), [&bar] { bar.requestLayout(); });
                consumeMouseEvents(true);
                keep(track_->addEventHandler(MouseEvent::MOUSE_PRESSED, [this](MouseEvent& event) {
                    if (event.getButton() != MouseButton::PRIMARY)
                        return;
                    target_ = (along({event.getX(), event.getY()}) - thumbLength() / 2) / std::max(1.0, trackLength() - thumbLength());
                    step(std::chrono::milliseconds(350));
                }));
                keep(track_->addEventHandler(MouseEvent::MOUSE_RELEASED, [this](MouseEvent&) { repeat_ = {}; }));
                keep(thumb_->addEventHandler(MouseEvent::MOUSE_PRESSED, [this](MouseEvent& event) {
                    grab_ = along(control().sceneToLocal(Point2D(event.getSceneX(), event.getSceneY()), true));
                    grabValue_ = getSkinnable().getValue();
                }));
                keep(thumb_->addEventHandler(MouseEvent::MOUSE_DRAGGED, [this](MouseEvent& event) {
                    auto& b = getSkinnable();
                    const double free = trackLength() - thumbLength();
                    if (!event.isPrimaryButtonDown() || free <= 0)
                        return;
                    const double moved = along(b.sceneToLocal(Point2D(event.getSceneX(), event.getSceneY()), true)) - grab_;
                    b.setValue(std::clamp(grabValue_ + moved / free * (b.getMax() - b.getMin()), b.getMin(), std::max(b.getMin(), b.getMax())));
                }));
                keep(bar.addEventHandler(ScrollEvent::SCROLL, [&bar](ScrollEvent& event) {
                    const double delta = event.getDeltaY() != 0 ? event.getDeltaY() : event.getDeltaX();
                    delta > 0 ? bar.decrement() : bar.increment();
                    event.consume();
                }));
                keep(bar.addEventHandler(KeyEvent::KEY_PRESSED, [&bar, this](KeyEvent& event) {
                    const KeyCode code = detail::logicalKey(bar, event.getCode());
                    if (code == (vertical() ? KeyCode::UP : KeyCode::LEFT))
                        bar.decrement();
                    else if (code == (vertical() ? KeyCode::DOWN : KeyCode::RIGHT))
                        bar.increment();
                    else if (code == KeyCode::HOME)
                        bar.setValue(bar.getMin());
                    else if (code == KeyCode::END)
                        bar.setValue(bar.getMax());
                    else
                        return;
                    event.consume();
                }));
            }
            [[nodiscard]] double computePrefWidth(double, double, double right, double, double left) const override { return left + right + (vertical() ? thickness() : 100); }
            [[nodiscard]] double computePrefHeight(double, double top, double, double bottom, double) const override { return top + bottom + (vertical() ? 100 : thickness()); }
            [[nodiscard]] double computeMinWidth(double, double, double right, double, double left) const override { return left + right + (vertical() ? thickness() : minLength()); }
            [[nodiscard]] double computeMinHeight(double, double top, double, double bottom, double) const override { return top + bottom + (vertical() ? minLength() : thickness()); }
            [[nodiscard]] double computeMaxWidth(double, double, double, double, double) const override { return vertical() ? control().prefWidth(-1) : layout::Region::MAX_VALUE; }
            [[nodiscard]] double computeMaxHeight(double, double, double, double, double) const override { return vertical() ? layout::Region::MAX_VALUE : control().prefHeight(-1); }
            void layoutChildren(double x, double y, double w, double h) override
            {
                back_->resizeRelocate(x, y, w, h);
                // The arrows are as long as the bar is thick, unless the bar is too short for them and a thumb.
                const double whole = vertical() ? h : w, breadth = vertical() ? w : h, end = whole >= 2 * breadth + MIN_THUMB ? breadth : 0;
                less_->setVisible(end > 0);
                more_->setVisible(end > 0);
                if (vertical())
                {
                    less_->resizeRelocate(x, y, w, end);
                    more_->resizeRelocate(x, y + h - end, w, end);
                    track_->resizeRelocate(x, y + end, w, h - 2 * end);
                }
                else
                {
                    less_->resizeRelocate(x, y, end, h);
                    more_->resizeRelocate(x + w - end, y, end, h);
                    track_->resizeRelocate(x + end, y, w - 2 * end, h);
                }
                const auto& b = getSkinnable();
                const double range = b.getMax() - b.getMin(), length = thumbLength();
                const double at = end + (range > 0 ? (trackLength() - length) * std::clamp((b.getValue() - b.getMin()) / range, 0.0, 1.0) : 0);
                if (vertical())
                    thumb_->resizeRelocate(x, y + at, w, length);
                else
                    thumb_->resizeRelocate(x + at, y, length, h);
            }

        private:
            static constexpr double MIN_THUMB = 20;
            [[nodiscard]] bool vertical() const { return getSkinnable().getOrientation() == Orientation::VERTICAL; }
            /// As measured in JavaFX: 52 for a bar that is 15 thick, which is its two buttons and twice its thickness.
            [[nodiscard]] double minLength() const { return 2 * (thickness() - 4) + 2 * thickness(); }
            [[nodiscard]] double thickness() const { return std::max(vertical() ? track_->prefWidth(-1) : track_->prefHeight(-1), vertical() ? thumb_->prefWidth(-1) : thumb_->prefHeight(-1)); }
            [[nodiscard]] double along(Point2D p) const { return vertical() ? p.getY() : p.getX(); }
            [[nodiscard]] double trackLength() const { return vertical() ? track_->getHeight() : track_->getWidth(); }
            [[nodiscard]] double thumbLength() const
            {
                const auto& b = getSkinnable();
                const double range = b.getMax() - b.getMin(), whole = trackLength();
                return range <= 0 ? whole : std::clamp(whole * b.getVisibleAmount() / range, std::min(MIN_THUMB, whole), whole);
            }
            void step(std::chrono::milliseconds delay)
            {
                getSkinnable().adjustValue(target_);
                repeat_ = detail::UiThread::instance().schedule(delay, [this] { step(std::chrono::milliseconds(60)); });
            }
            void nudge(bool forward, std::chrono::milliseconds delay)
            {
                forward ? getSkinnable().increment() : getSkinnable().decrement();
                repeat_ = detail::UiThread::instance().schedule(delay, [this, forward] { nudge(forward, std::chrono::milliseconds(60)); });
            }
            std::shared_ptr<layout::StackPane> track_, thumb_, less_, more_, back_;
            double grab_ = 0, grabValue_ = 0, target_ = 0;
            util::ScopedSubscription repeat_;
        };
    }

    ScrollBar::ScrollBar()
        : min_(this, "min", 0), max_(this, "max", 100), value_(this, "value", 0),
          orientation_(this, "orientation", Orientation::HORIZONTAL,
                       [this] {
                           pseudoClassStateChanged(css::PseudoClass::getPseudoClass("vertical"), getOrientation() == Orientation::VERTICAL);
                           pseudoClassStateChanged(css::PseudoClass::getPseudoClass("horizontal"), getOrientation() == Orientation::HORIZONTAL);
                       }),
          visibleAmount_(this, "visibleAmount", 15), unitIncrement_(this, this, "unitIncrement", "-fx-unit-increment", 1), blockIncrement_(this, this, "blockIncrement", "-fx-block-increment", 10)
    {
        resize(20, 100); // the size of a new scroll bar in JavaFX, whichever way it lies
        getStyleClass().add("scroll-bar");
        setAccessibleRole(AccessibleRole::SCROLL_BAR);
        pseudoClassStateChanged(css::PseudoClass::getPseudoClass("horizontal"), true);
    }
    skin::ScrollBarSkin::ScrollBarSkin(ScrollBar& control) : PublicSkin(control, [&control] { return std::make_shared<control::ScrollBarSkin>(control); }) {}
    SkinPtr ScrollBar::createDefaultSkin() { return std::make_shared<skin::ScrollBarSkin>(*this); }
    void ScrollBar::move(double by) { setValue(std::clamp(getValue() + by, getMin(), std::max(getMin(), getMax()))); }
    void ScrollBar::adjustValue(double position)
    {
        // One block towards the place, also beyond it, as measured in JavaFX; only the ends stop the value.
        const double target = getMin() + (getMax() - getMin()) * std::clamp(position, 0.0, 1.0);
        if (target != getValue())
            move(target > getValue() ? getBlockIncrement() : -getBlockIncrement());
    }

    // ---- ScrollPane ---------------------------------------------------------------------------

    class ScrollPaneSkin final : public SkinBase<ScrollPane>
    {
    public:
        explicit ScrollPaneSkin(ScrollPane& pane)
            : SkinBase(pane), corner_(std::make_shared<layout::StackPane>()), clip_(std::make_shared<layout::Region>()),
              hbar_(std::make_shared<ScrollBar>()), vbar_(std::make_shared<ScrollBar>())
        {
            viewport_->getStyleClass().setAll("viewport");
            corner_->getStyleClass().setAll("corner");
            viewport_->setClip(clip_);
            vbar_->setOrientation(Orientation::VERTICAL);
            for (const auto& bar : {hbar_, vbar_})
                bar->setFocusTraversable(false);
            getChildren().setAll(viewport_, corner_, hbar_, vbar_);
            hbar_->valueProperty().bindBidirectional(pane.hvalueProperty());
            vbar_->valueProperty().bindBidirectional(pane.vvalueProperty());
            hbar_->minProperty().bind(pane.hminProperty());
            hbar_->maxProperty().bind(pane.hmaxProperty());
            vbar_->minProperty().bind(pane.vminProperty());
            vbar_->maxProperty().bind(pane.vmaxProperty());
            registerChangeListener(pane.contentProperty(), [this] { updateContent(); });
            for (auto* property : {&pane.hvalueProperty(), &pane.vvalueProperty()})
                registerChangeListener(*property, [this] {
                    keepInRange();
                    place();
                });
            for (auto* property : {&pane.hminProperty(), &pane.hmaxProperty(), &pane.vminProperty(), &pane.vmaxProperty()})
                registerChangeListener(*property, [this] { keepInRange(); });
            for (auto* property : {&pane.prefViewportWidthProperty(), &pane.prefViewportHeightProperty(), &pane.minViewportWidthProperty(), &pane.minViewportHeightProperty()})
                registerChangeListener(*property, [&pane] { pane.requestLayout(); });
            for (auto* property : {&pane.fitToWidthProperty(), &pane.fitToHeightProperty()})
                registerChangeListener(*property, [&pane] { pane.requestLayout(); });
            for (auto* property : {&pane.hbarPolicyProperty(), &pane.vbarPolicyProperty()})
                registerChangeListener(*property, [&pane] { pane.requestLayout(); });
            registerChangeListener(pane.sceneProperty(), [this] { watchFocus(); });
            watchFocus();
            // A pane that is a part of another control, as in a text area, leaves the mouse to that control.
            consumeMouseEvents(!pane.getProperties().contains("cnaui.part-of-a-control"));
            keep(pane.addEventHandler(ScrollEvent::SCROLL, [this](ScrollEvent& event) {
                const bool sideways = freeHeight() <= 0 && event.getDeltaX() == 0; // the scene has seen to Shift
                const double dx = sideways ? event.getDeltaY() : event.getDeltaX() * detail::directionOf(control()), dy = sideways ? 0 : event.getDeltaY();
                if (scrollBy(-dx, -dy))
                    event.consume(); // at its end an outer pane may go on
            }));
            keep(pane.addEventHandler(MouseEvent::MOUSE_PRESSED, [this](MouseEvent& event) { last_ = {event.getSceneX(), event.getSceneY()}; }));
            keep(pane.addEventHandler(MouseEvent::MOUSE_DRAGGED, [this, &pane](MouseEvent& event) {
                const Point2D now(event.getSceneX(), event.getSceneY());
                if (pane.isPannable() && event.isPrimaryButtonDown())
                    (void)scrollBy((last_.getX() - now.getX()) * detail::directionOf(pane), last_.getY() - now.getY());
                last_ = now;
            }));
            keep(pane.addEventHandler(KeyEvent::KEY_PRESSED, [this, &pane](KeyEvent& event) {
                if (!pane.isFocused())
                    return;
                // The steps of the bars, in units of the content. As measured in JavaFX, an arrow key is the arrow of a
                // bar, and Home and End go to the corner in both directions. Page Up, Page Down and the space bar move
                // like a click on the track; in JavaFX they move no further than an arrow key.
                const double range = std::max(1e-9, pane.getVmax() - pane.getVmin()), across = std::max(1e-9, pane.getHmax() - pane.getHmin());
                const double lineY = vbar_->getUnitIncrement() / range * freeHeight(), page = vbar_->getBlockIncrement() / range * freeHeight();
                const double lineX = hbar_->getUnitIncrement() / across * freeWidth();
                double dx = 0, dy = 0;
                switch (detail::logicalKey(pane, event.getCode()))
                {
                case KeyCode::LEFT: dx = -lineX; break;
                case KeyCode::RIGHT: dx = lineX; break;
                case KeyCode::UP: dy = -lineY; break;
                case KeyCode::DOWN: dy = lineY; break;
                case KeyCode::PAGE_UP: dy = -page; break;
                case KeyCode::PAGE_DOWN:
                case KeyCode::SPACE: dy = page; break;
                case KeyCode::HOME:
                    dx = -freeWidth();
                    dy = -freeHeight();
                    break;
                case KeyCode::END:
                    dx = freeWidth();
                    dy = freeHeight();
                    break;
                default: return;
                }
                (void)scrollBy(dx, dy);
                event.consume();
            }));
            updateContent();
        }
        void dispose() override
        {
            viewport_->getChildren().clear();
            SkinBase::dispose();
        }

        [[nodiscard]] double computePrefWidth(double, double, double right, double, double left) const override
        {
            const auto& p = getSkinnable();
            if (p.getPrefViewportWidth() <= 0 && !content_) // as measured in JavaFX: 100 by 100 with nothing in it
                return 100;
            const double inner = p.getPrefViewportWidth() > 0 ? p.getPrefViewportWidth() : content_->prefWidth(-1);
            return left + inner + right + (p.getVbarPolicy() == ScrollPane::ScrollBarPolicy::ALWAYS ? vbar_->prefWidth(-1) : 0);
        }
        [[nodiscard]] double computePrefHeight(double, double top, double, double bottom, double) const override
        {
            const auto& p = getSkinnable();
            if (p.getPrefViewportHeight() <= 0 && !content_)
                return 100;
            const double inner = p.getPrefViewportHeight() > 0 ? p.getPrefViewportHeight() : content_->prefHeight(-1);
            return top + inner + bottom + (p.getHbarPolicy() == ScrollPane::ScrollBarPolicy::ALWAYS ? hbar_->prefHeight(-1) : 0);
        }
        [[nodiscard]] double computeMinWidth(double, double, double right, double, double left) const override
        {
            const double inner = getSkinnable().getMinViewportWidth();
            return inner > 0 ? left + inner + right : 36; // as measured in JavaFX: 36, whatever the font and the bars
        }
        [[nodiscard]] double computeMinHeight(double, double top, double, double bottom, double) const override
        {
            const double inner = getSkinnable().getMinViewportHeight();
            return inner > 0 ? top + inner + bottom : 36;
        }

        void layoutChildren(double x, double y, double w, double h) override
        {
            using Policy = ScrollPane::ScrollBarPolicy;
            auto& p = getSkinnable();
            const double barWidth = vbar_->prefWidth(-1), barHeight = hbar_->prefHeight(-1);
            bool vertical = p.getVbarPolicy() == Policy::ALWAYS, horizontal = p.getHbarPolicy() == Policy::ALWAYS;
            double vw = w, vh = h, cw = 0, ch = 0;
            for (int pass = 0; pass < 3; ++pass) // one bar can make the other necessary
            {
                vw = std::max(0.0, w - (vertical ? barWidth : 0));
                vh = std::max(0.0, h - (horizontal ? barHeight : 0));
                measure(vw, vh, cw, ch);
                const bool needsV = p.getVbarPolicy() == Policy::AS_NEEDED && ch > vh + 0.5, needsH = p.getHbarPolicy() == Policy::AS_NEEDED && cw > vw + 0.5;
                if ((!needsV || vertical) && (!needsH || horizontal))
                    break;
                vertical = vertical || needsV;
                horizontal = horizontal || needsH;
            }
            contentWidth_ = cw;
            contentHeight_ = ch;
            viewport_->resizeRelocate(x, y, vw, vh);
            clip_->resize(vw, vh);
            if (content_ && content_->isResizable() && content_->isManaged())
                content_->resize(cw, ch);
            const auto show = [](ScrollBar& bar, bool visible, double visibleSize, double size, double low, double high) {
                bar.setVisible(visible);
                const double free = std::max(1.0, size - visibleSize), range = high - low;
                // As measured in JavaFX: an arrow moves by a tenth of the share that is seen, the track by nine tenths.
                const double seen = size > visibleSize ? range * visibleSize / size : range;
                (void)free;
                bar.setVisibleAmount(seen);
                bar.setUnitIncrement(seen / 10);
                bar.setBlockIncrement(seen * 0.9);
            };
            show(*vbar_, vertical, vh, ch, p.getVmin(), p.getVmax());
            show(*hbar_, horizontal, vw, cw, p.getHmin(), p.getHmax());
            vbar_->resizeRelocate(x + vw, y, barWidth, vh);
            hbar_->resizeRelocate(x, y + vh, vw, barHeight);
            corner_->setVisible(vertical && horizontal);
            corner_->resizeRelocate(x + vw, y + vh, barWidth, barHeight);
            // Content that fits in a direction is not scrolled there: the value goes to its least, as in JavaFX 21
            // (tools/javafx-probes/ScrollPaneValueLab).
            if (cw <= vw + 0.5 && p.getHvalue() != p.getHmin())
                p.setHvalue(p.getHmin());
            if (ch <= vh + 0.5 && p.getVvalue() != p.getVmin())
                p.setVvalue(p.getVmin());
            place();
        }

        void reveal(const Bounds& box)
        {
            const double left = -offset_.getX(), top = -offset_.getY();
            const auto by = [](double low, double high, double from, double size) {
                return low < from ? low - from : high > from + size ? std::min(high - from - size, low - from) : 0;
            };
            auto& p = getSkinnable();
            if (const double d = by(box.getMinX(), box.getMaxX(), left, viewport_->getWidth()); d != 0 && freeWidth() > 0)
                p.setHvalue(p.getHmin() + std::clamp((left + d) / freeWidth(), 0.0, 1.0) * (p.getHmax() - p.getHmin()));
            if (const double d = by(box.getMinY(), box.getMaxY(), top, viewport_->getHeight()); d != 0 && freeHeight() > 0)
                p.setVvalue(p.getVmin() + std::clamp((top + d) / freeHeight(), 0.0, 1.0) * (p.getVmax() - p.getVmin()));
        }

    private:
        static constexpr double LINE = 40;
        [[nodiscard]] double freeWidth() const { return std::max(0.0, contentWidth_ - viewport_->getWidth()); }
        [[nodiscard]] double freeHeight() const { return std::max(0.0, contentHeight_ - viewport_->getHeight()); }
        void measure(double vw, double vh, double& cw, double& ch) const
        {
            cw = ch = 0;
            if (!content_)
                return;
            const auto& p = getSkinnable();
            if (!content_->isResizable())
            {
                const auto b = content_->getBoundsInParent();
                cw = b.getWidth();
                ch = b.getHeight();
                return;
            }
            const auto limited = [](double value, double low, double high) { return std::max(low, std::min(value, high)); };
            if (content_->getContentBias() == Orientation::VERTICAL)
            {
                ch = p.isFitToHeight() ? limited(vh, content_->minHeight(-1), content_->maxHeight(-1)) : content_->prefHeight(-1);
                cw = p.isFitToWidth() ? limited(vw, content_->minWidth(ch), content_->maxWidth(ch)) : content_->prefWidth(ch);
                return;
            }
            const double given = content_->getContentBias() ? 0 : -1;
            cw = p.isFitToWidth() ? limited(vw, content_->minWidth(-1), content_->maxWidth(-1)) : content_->prefWidth(-1);
            const double forWidth = given < 0 ? -1 : cw;
            ch = p.isFitToHeight() ? limited(vh, content_->minHeight(forWidth), content_->maxHeight(forWidth)) : content_->prefHeight(forWidth);
        }
        /// The values stay between their least and greatest, the greatest taken first, as in JavaFX 21 (ScrollPaneValueLab: a
        /// least above the greatest wins).
        void keepInRange()
        {
            auto& p = getSkinnable();
            if (const double h = std::max(p.getHmin(), std::min(p.getHvalue(), p.getHmax())); h != p.getHvalue())
                p.setHvalue(h);
            if (const double v = std::max(p.getVmin(), std::min(p.getVvalue(), p.getVmax())); v != p.getVvalue())
                p.setVvalue(v);
        }
        [[nodiscard]] static double part(double value, double low, double high) { return high > low ? std::clamp((value - low) / (high - low), 0.0, 1.0) : 0; }
        void place()
        {
            auto& p = getSkinnable();
            // The position is rounded as Java rounds it, halves up (-50.5 to -50, as JavaFX 21 places it: ScrollPaneValueLab);
            // + 0.0: no negative zero.
            const auto at = [](double free, double share) { return std::floor(-free * share + 0.5) + 0.0; };
            offset_ = {at(freeWidth(), part(p.getHvalue(), p.getHmin(), p.getHmax())), at(freeHeight(), part(p.getVvalue(), p.getVmin(), p.getVmax()))};
            if (content_)
                content_->relocate(offset_.getX(), offset_.getY());
            p.viewportBounds_.store({offset_.getX(), offset_.getY(), viewport_->getWidth(), viewport_->getHeight()});
        }
        bool scrollBy(double dx, double dy)
        {
            auto& p = getSkinnable();
            const double h = p.getHvalue(), v = p.getVvalue();
            if (const double free = freeWidth(); dx != 0 && free > 0)
                p.setHvalue(std::clamp(h + dx / free * (p.getHmax() - p.getHmin()), p.getHmin(), p.getHmax()));
            if (const double free = freeHeight(); dy != 0 && free > 0)
                p.setVvalue(std::clamp(v + dy / free * (p.getVmax() - p.getVmin()), p.getVmin(), p.getVmax()));
            return p.getHvalue() != h || p.getVvalue() != v;
        }
        void updateContent()
        {
            content_ = getSkinnable().getContent();
            if (content_)
                viewport_->getChildren().setAll(content_);
            else
                viewport_->getChildren().clear();
            contentSize_ = content_ ? util::ScopedSubscription(content_->layoutBoundsProperty().subscribe([this] {
                if (!content_->isResizable())
                    control().requestLayout();
            }))
                                    : util::ScopedSubscription();
            viewport_->setLayoutAction([this] { control().requestLayout(); });
            control().requestLayout();
        }
        void watchFocus()
        {
            focus_ = {};
            if (auto* scene = control().getScene())
                focus_ = scene->focusOwnerProperty().subscribe([this, scene] {
                    Node* owner = scene->getFocusOwner();
                    for (Node* at = owner; at != nullptr && content_ && owner != content_.get(); at = at->getParent())
                        if (at == content_.get())
                        {
                            reveal(content_->sceneToLocal(owner->localToScene(owner->getLayoutBounds())));
                            break;
                        }
                });
        }

        /// Its content is placed by the skin; a changed content only asks for a new layout.
        struct ViewportPane : layout::Pane
        {
            void setLayoutAction(std::function<void()> action) { action_ = std::move(action); }
            void requestLayout() override
            {
                Pane::requestLayout();
                if (action_)
                    action_();
            }
            void layoutChildren() override {}
            std::function<void()> action_;
        };
        std::shared_ptr<ViewportPane> viewport_ = std::make_shared<ViewportPane>();
        std::shared_ptr<layout::StackPane> corner_;
        std::shared_ptr<layout::Region> clip_;
        std::shared_ptr<ScrollBar> hbar_, vbar_;

    public:
        [[nodiscard]] ScrollBar& bar(bool vertical) const { return vertical ? *vbar_ : *hbar_; }
        NodePtr content_;
        Point2D offset_, last_;
        double contentWidth_ = 0, contentHeight_ = 0;
        util::ScopedSubscription contentSize_, focus_;
    };

    ScrollPane::ScrollPane(NodePtr content)
        : content_(this, "content", std::move(content)), hbarPolicy_(this, this, "hbarPolicy", "-fx-hbar-policy", ScrollBarPolicy::AS_NEEDED),
          vbarPolicy_(this, this, "vbarPolicy", "-fx-vbar-policy", ScrollBarPolicy::AS_NEEDED), hvalue_(this, "hvalue", 0), vvalue_(this, "vvalue", 0), hmin_(this, "hmin", 0), hmax_(this, "hmax", 1),
          vmin_(this, "vmin", 0), vmax_(this, "vmax", 1), fitToWidth_(this, this, "fitToWidth", "-fx-fit-to-width", false, [this] { pseudoClassStateChanged(css::PseudoClass::getPseudoClass("fitToWidth"), isFitToWidth()); }),
          fitToHeight_(this, this, "fitToHeight", "-fx-fit-to-height", false, [this] { pseudoClassStateChanged(css::PseudoClass::getPseudoClass("fitToHeight"), isFitToHeight()); }),
          pannable_(this, this, "pannable", "-fx-pannable", false, [this] { pseudoClassStateChanged(css::PseudoClass::getPseudoClass("pannable"), isPannable()); }),
          prefViewportWidth_(this, "prefViewportWidth", 0), prefViewportHeight_(this, "prefViewportHeight", 0), minViewportWidth_(this, "minViewportWidth", 0),
          minViewportHeight_(this, "minViewportHeight", 0), viewportBounds_(this, "viewportBounds", Bounds())
    {
        getStyleClass().setAll("scroll-pane");
        setAccessibleRole(AccessibleRole::SCROLL_PANE);
    }
    skin::ScrollPaneSkin::ScrollPaneSkin(ScrollPane& control) : PublicSkin(control, [&control] { return std::make_shared<control::ScrollPaneSkin>(control); }) {}
    ScrollBar& skin::ScrollPaneSkin::getHorizontalScrollBar() const { return static_cast<control::ScrollPaneSkin&>(parts()).bar(false); }
    ScrollBar& skin::ScrollPaneSkin::getVerticalScrollBar() const { return static_cast<control::ScrollPaneSkin&>(parts()).bar(true); }
    SkinPtr ScrollPane::createDefaultSkin() { return std::make_shared<skin::ScrollPaneSkin>(*this); }
    void ScrollPane::reveal(const Bounds& box)
    {
        if (auto* skin = detail::skinAs<ScrollPaneSkin>(getSkin()))
            skin->reveal(box);
    }

    std::any ScrollBar::queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters)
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
    void ScrollBar::executeAccessibleAction(AccessibleAction action, const std::vector<std::any>& parameters)
    {
        const auto to = [this](double value) { setValue(std::clamp(value, getMin(), getMax())); };
        switch (action)
        {
        case AccessibleAction::INCREMENT: return increment();
        case AccessibleAction::DECREMENT: return decrement();
        case AccessibleAction::BLOCK_INCREMENT: return to(getValue() + getBlockIncrement());
        case AccessibleAction::BLOCK_DECREMENT: return to(getValue() - getBlockIncrement());
        case AccessibleAction::SET_VALUE:
            if (const auto value = cnaui::detail::accessibleNumber(parameters))
                setValue(*value);
            return;
        default: return Control::executeAccessibleAction(action, parameters);
        }
    }
}
