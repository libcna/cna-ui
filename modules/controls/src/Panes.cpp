// SPDX-License-Identifier: MIT
// SplitPane, TitledPane, Accordion and ToolBar.
#include <limits>
#include <algorithm>
#include <cmath>

#include "CNAUI/detail/Orientation.hpp"
#include "CNAUI/detail/UiThread.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/control/Accordion.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/control/Skin.hpp"
#include "CNAUI/scene/control/SplitPane.hpp"
#include "CNAUI/scene/control/ToolBar.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/stage/Popup.hpp"
#include "CNAUI/scene/control/skin/AccordionSkin.hpp"
#include "CNAUI/scene/control/skin/LabeledSkin.hpp"
#include "CNAUI/scene/control/skin/SplitPaneSkin.hpp"
#include "CNAUI/scene/control/skin/TitledPaneSkin.hpp"
#include "CNAUI/scene/control/skin/ToolBarSkin.hpp"

namespace cnaui::scene::control
{
    using geometry::Orientation;
    using geometry::Side;
    using input::KeyCode;
    using input::KeyEvent;
    using input::MouseButton;
    using input::MouseEvent;

    namespace
    {
        constexpr double MAX_VALUE = layout::Region::MAX_VALUE;
        css::PseudoClass pseudo(const char* name) { return css::PseudoClass::getPseudoClass(name); }
        void showOrientation(Node& node, Orientation orientation)
        {
            node.pseudoClassStateChanged(pseudo("vertical"), orientation == Orientation::VERTICAL);
            node.pseudoClassStateChanged(pseudo("horizontal"), orientation == Orientation::HORIZONTAL);
        }
        std::shared_ptr<layout::StackPane> part(const char* styleClass)
        {
            auto result = std::make_shared<layout::StackPane>();
            result->getStyleClass().setAll(styleClass);
            return result;
        }
        /// Shows only what fits.
        class ClippedPane final : public layout::StackPane
        {
        public:
            ClippedPane() : clip_(std::make_shared<layout::Region>()) { setClip(clip_); }

        protected:
            void layoutChildren() override
            {
                clip_->resize(getWidth(), getHeight());
                StackPane::layoutChildren();
            }

        private:
            std::shared_ptr<layout::Region> clip_;
        };

        // ---- SplitPane ------------------------------------------------------------------------

        constexpr const char* RESIZABLE = "resizable-with-parent";

        class SplitSkin final : public SkinBase<SplitPane>
        {
        public:
            explicit SplitSkin(SplitPane& pane) : SkinBase(pane)
            {
                // The bars are built for the dividers, so a change of either rebuilds: whichever of the pane's and the
                // skin's listeners of the items runs first, the last rebuild sees the dividers as they are.
                keep(pane.getItems().subscribe([this] { rebuild(); }));
                // getDividers() cannot be changed from outside, as in JavaFX; listening does not change it.
                keep(const_cast<collections::ObservableList<std::shared_ptr<SplitPane::Divider>>&>(pane.getDividers()).subscribe([this] { rebuild(); }));
                registerChangeListener(pane.orientationProperty(), [this] {
                    sizes_.clear();
                    for (const auto& bar : bars_)
                        orient(*bar);
                    control().requestLayout();
                });
                rebuild();
            }
            [[nodiscard]] double computePrefWidth(double h, double t, double r, double b, double l) const override { return l + r + (vertical() ? widest(&Node::prefWidth) : total(&Node::prefWidth, inside(h, t + b))); }
            [[nodiscard]] double computePrefHeight(double w, double t, double r, double b, double l) const override { return t + b + (vertical() ? total(&Node::prefHeight, inside(w, l + r)) : widest(&Node::prefHeight)); }
            [[nodiscard]] double computeMinWidth(double, double, double r, double, double l) const override { return l + r + (vertical() ? widest(&Node::minWidth) : total(&Node::minWidth, -1)); }
            [[nodiscard]] double computeMinHeight(double, double t, double, double b, double) const override { return t + b + (vertical() ? total(&Node::minHeight, -1) : widest(&Node::minHeight)); }
            [[nodiscard]] double computeMaxWidth(double, double, double, double, double) const override { return MAX_VALUE; }
            [[nodiscard]] double computeMaxHeight(double, double, double, double, double) const override { return MAX_VALUE; }

            void layoutChildren(double x, double y, double w, double h) override
            {
                const double length = vertical() ? h : w, across = vertical() ? w : h;
                if (parts_.empty() || length <= 0)
                    return;
                thickness_ = barSize();
                if (sizes_.size() != parts_.size())
                    fromPositions(length, true);
                else
                {
                    if (length != length_)
                        distribute(length - length_);
                    length_ = length;
                    if (std::ranges::find(moved_, true) != moved_.end())
                        fromPositions(length, false);
                }
                length_ = length;
                std::ranges::fill(moved_, false);
                const double origin = vertical() ? y : x;
                double at = origin;
                std::vector<double> barStarts;
                for (std::size_t i = 0; i < parts_.size(); ++i)
                {
                    const double from = std::round(at), to = std::round(at + sizes_[i]);
                    place(*parts_[i], from, to - from, x, y, across);
                    at += sizes_[i];
                    if (i < bars_.size())
                    {
                        barStarts.push_back(std::round(at) - origin);
                        place(*bars_[i], std::round(at), thickness_, x, y, across);
                        at += thickness_;
                    }
                }
                // As measured in JavaFX 21 (SplitRemoveLab): a divider keeps the middle of the bar where it was placed,
                // at a whole pixel.
                storing_ = true;
                const std::size_t dividers = std::min(barStarts.size(), static_cast<std::size_t>(getSkinnable().getDividers().size()));
                for (std::size_t i = 0; i < dividers; ++i)
                    if (auto& divider = *getSkinnable().getDividers().get(static_cast<int>(i)); !divider.positionProperty().isBound())
                        divider.setPosition((barStarts[i] + thickness_ / 2) / length);
                storing_ = false;
            }

        private:
            [[nodiscard]] bool vertical() const { return getSkinnable().getOrientation() == Orientation::VERTICAL; }
            [[nodiscard]] static double inside(double size, double insets) { return size < 0 ? -1 : std::max(0.0, size - insets); }
            [[nodiscard]] double barSize() const { return bars_.empty() ? 0 : vertical() ? bars_[0]->prefHeight(-1) : bars_[0]->prefWidth(-1); }
            template <typename Measure>
            [[nodiscard]] double widest(Measure measure) const
            {
                double result = 0;
                for (const auto& part : parts_)
                    result = std::max(result, ((*part).*measure)(-1));
                return result;
            }
            template <typename Measure>
            [[nodiscard]] double total(Measure measure, double across) const
            {
                double result = barSize() * static_cast<double>(bars_.size());
                for (const auto& part : parts_)
                    result += ((*part).*measure)(across);
                return result;
            }
            [[nodiscard]] double low(std::size_t i) const { return vertical() ? parts_[i]->minHeight(-1) : parts_[i]->minWidth(-1); }
            [[nodiscard]] double high(std::size_t i) const
            {
                const auto& item = getSkinnable().getItems().get(static_cast<int>(i));
                return std::max(low(i), vertical() ? item->maxHeight(-1) : item->maxWidth(-1));
            }
            void place(Node& node, double from, double size, double x, double y, double across) const
            {
                vertical() ? node.resizeRelocate(x, from, across, size) : node.resizeRelocate(from, y, size, across);
            }
            void orient(Node& bar) const
            {
                // The divider itself has no pseudo-class of orientation, as in JavaFX 21 (PseudoClassLab); its split pane has one.
                bar.setCursor(vertical() ? Cursor::V_RESIZE : Cursor::H_RESIZE);
                if (const auto* divider = dynamic_cast<const Parent*>(&bar); divider != nullptr && !divider->getChildrenUnmodifiable().isEmpty())
                    divider->getChildrenUnmodifiable().get(0)->getStyleClass().setAll(vertical() ? "vertical-grabber" : "horizontal-grabber");
            }

            void rebuild()
            {
                auto& pane = getSkinnable();
                const auto known = bars_.size();
                parts_.clear();
                watches_.clear();
                std::vector<NodePtr> children;
                for (const auto& item : pane.getItems())
                {
                    auto part = std::make_shared<ClippedPane>();
                    part->getStyleClass().setAll("split-pane-content");
                    part->setMinSize(0, 0);
                    part->getChildren().add(item);
                    part->minWidthProperty().set(layout::Region::USE_COMPUTED_SIZE);
                    part->minHeightProperty().set(layout::Region::USE_COMPUTED_SIZE);
                    parts_.push_back(part);
                    children.push_back(part);
                }
                bars_.resize(std::min(bars_.size(), static_cast<std::size_t>(pane.getDividers().size())));
                while (static_cast<int>(bars_.size()) < pane.getDividers().size())
                    bars_.push_back(bar(static_cast<int>(bars_.size())));
                moved_.assign(bars_.size(), false);
                for (std::size_t i = known; i < moved_.size(); ++i)
                    moved_[i] = true;
                children.insert(children.end(), bars_.begin(), bars_.end());
                getChildren().setAll(children);
                for (int i = 0; i < pane.getDividers().size(); ++i)
                    watches_.emplace_back(pane.getDividers().get(i)->positionProperty().subscribe([this, i] {
                        (void)getSkinnable().getDividers().get(i)->getPosition();
                        if (storing_)
                            return;
                        moved_[static_cast<std::size_t>(i)] = true;
                        control().requestLayout();
                    }));
                sizes_.clear();
                pane.requestLayout();
            }
            std::shared_ptr<layout::StackPane> bar(int index)
            {
                auto result = part("split-pane-divider");
                auto grabber = part("horizontal-grabber"); // orient() gives it the name for its direction
                grabber->setMaxSize(layout::Region::USE_PREF_SIZE, layout::Region::USE_PREF_SIZE);
                result->getChildren().add(grabber);
                orient(*result);
                result->addEventHandler(MouseEvent::MOUSE_PRESSED, [this, index](MouseEvent& event) {
                    grab_ = (vertical() ? event.getSceneY() : event.getSceneX() * detail::directionOf(control())) - getSkinnable().getDividers().get(index)->getPosition() * length_;
                    event.consume();
                });
                result->addEventHandler(MouseEvent::MOUSE_DRAGGED, [this, index](MouseEvent& event) {
                    if (length_ > 0 && event.getButton() == MouseButton::PRIMARY)
                        getSkinnable().setDividerPosition(index, ((vertical() ? event.getSceneY() : event.getSceneX() * detail::directionOf(control())) - grab_) / length_);
                    event.consume();
                });
                return result;
            }

            /// Computes the sizes from the wanted places of the dividers. Dividers that were not
            /// moved stay where they are, and no item becomes smaller than its minimum.
            void fromPositions(double length, bool all)
            {
                const std::size_t n = bars_.size();
                std::vector<double> middle(n), old(n); // old: where the dividers were placed last
                double at = -thickness_ / 2;
                for (std::size_t i = 0; i < n; ++i)
                {
                    at += (all ? 0 : sizes_[i]) + thickness_;
                    old[i] = at;
                    middle[i] = all || moved_[i] ? getSkinnable().getDividers().get(static_cast<int>(i))->getPosition() * length : at;
                }
                const auto after = [&](std::size_t i, bool most) { // the range that divider i - 1 leaves
                    const double start = i == 0 ? 0 : middle[i - 1] + thickness_ / 2;
                    return start + (most ? std::min(high(i), 1e9) : low(i)) + thickness_ / 2;
                };
                const auto before = [&](std::size_t i, bool most) {
                    const double end = i + 1 == n ? length : middle[i + 1] - thickness_ / 2;
                    return end - (most ? std::min(high(i + 1), 1e9) : low(i + 1)) - thickness_ / 2;
                };
                // A divider that was moved stays before the place where the next one was, even if that one moves too,
                // and after the previous one as it is now; as JavaFX 21 does (tools/javafx-probes/SplitTabLab:
                // setDividerPositions(0.7, 0.2) after 0.5, 0.515 gives 0.5, 0.515).
                if (!all)
                    for (std::size_t i = 0; i < n; ++i)
                        if (moved_[i])
                        {
                            const double next = middle[i + 1 < n ? i + 1 : i];
                            if (i + 1 < n)
                                middle[i + 1] = old[i + 1];
                            middle[i] = std::max(std::min(middle[i], before(i, false)), before(i, true));
                            if (i + 1 < n)
                                middle[i + 1] = next;
                            middle[i] = std::min(std::max(middle[i], after(i, false)), after(i, true));
                        }
                // Dividers that overlap push the later ones on (0.5, 0.5 gives 0.5, 0.515), and only then are the last ones
                // drawn back from the end.
                for (std::size_t i = 0; i < n; ++i)
                    middle[i] = std::max(middle[i], after(i, false));
                for (std::size_t i = n; i-- > 0;)
                    middle[i] = std::min(middle[i], before(i, false));
                sizes_.assign(n + 1, 0);
                double start = 0;
                for (std::size_t i = 0; i < n; ++i)
                {
                    sizes_[i] = std::max(0.0, middle[i] - thickness_ / 2 - start);
                    start = middle[i] + thickness_ / 2;
                }
                sizes_[n] = std::max(0.0, length - start);
            }
            /// Gives each resizable item the same part of the change, within its limits.
            void distribute(double change)
            {
                const auto& items = getSkinnable().getItems();
                for (const bool everyone : {false, true})
                    for (int round = 0; round < 20 && std::abs(change) > 1e-6; ++round)
                    {
                        std::vector<std::size_t> open;
                        for (std::size_t i = 0; i < sizes_.size(); ++i)
                            if ((everyone || SplitPane::isResizableWithParent(*items.get(static_cast<int>(i)))) && (change > 0 ? sizes_[i] < high(i) - 1e-6 : sizes_[i] > low(i) + 1e-6))
                                open.push_back(i);
                        if (open.empty())
                            break;
                        const double each = change / static_cast<double>(open.size());
                        for (const std::size_t i : open)
                        {
                            const double size = std::clamp(sizes_[i] + each, low(i), high(i));
                            change -= size - sizes_[i];
                            sizes_[i] = size;
                        }
                    }
                if (change > 0) // everything has its maximum: the last one takes the rest
                    sizes_.back() += change;
            }

            std::vector<std::shared_ptr<ClippedPane>> parts_;
            std::vector<std::shared_ptr<layout::StackPane>> bars_;
            std::vector<double> sizes_;
            std::vector<bool> moved_;
            std::vector<util::ScopedSubscription> watches_;
            double length_ = 0, thickness_ = 0, grab_ = 0;
            bool storing_ = false;
        };
    }

    SplitPane::SplitPane() : orientation_(this, this, "orientation", "-fx-orientation", Orientation::HORIZONTAL, [this] { showOrientation(*this, getOrientation()); })
    {
        getStyleClass().setAll("split-pane");
        showOrientation(*this, Orientation::HORIZONTAL);
        // The dividers follow the items before anyone else hears of them: the skin listens for invalidation, which comes
        // before changes, and builds its bars for the dividers.
        items_.addListener(beans::InvalidationListener([this](const beans::Observable&) {
            const int wanted = std::max(0, items_.size() - 1);
            while (dividers_.size() > wanted)
                dividers_.removeAt(dividers_.size() - 1);
            while (dividers_.size() < wanted)
                dividers_.add(std::make_shared<Divider>());
        }));
        // The last divider goes with an item, and the divider at the place of the item starts again at the middle, as in
        // JavaFX 21 (tools/javafx-probes/SplitRemoveLab2: with dividers at 0.1, 0.3, 0.5, 0.7, removing the second item
        // leaves 0.1, 0.5, 0.515; SplitTabLab: 0.2, 0.6, 0.615, 0.63 without the second gives 0.2, 0.5, 0.615).
        items_.addListener([this](collections::ObservableList<NodePtr>::Change& change) {
            int first = std::numeric_limits<int>::max();
            while (change.next())
                if (change.wasRemoved() && !change.wasAdded())
                    first = std::min(first, change.getFrom());
            if (first < dividers_.size() && !dividers_.get(first)->positionProperty().isBound())
                dividers_.get(first)->setPosition(0.5);
        });
    }
    void SplitPane::setDividerPosition(int divider, double position)
    {
        if (divider >= 0 && divider < dividers_.size())
            dividers_.get(divider)->setPosition(position);
    }
    void SplitPane::setDividerPositions(const std::vector<double>& positions)
    {
        for (std::size_t i = 0; i < positions.size(); ++i)
            setDividerPosition(static_cast<int>(i), positions[i]);
    }
    std::vector<double> SplitPane::getDividerPositions() const
    {
        std::vector<double> result;
        for (const auto& divider : dividers_)
            result.push_back(divider->getPosition());
        return result;
    }
    void SplitPane::setResizableWithParent(Node& node, bool resizable) { node.getProperties()[RESIZABLE] = resizable; }
    bool SplitPane::isResizableWithParent(const Node& node)
    {
        const auto& properties = const_cast<Node&>(node).getProperties();
        const auto it = properties.find(RESIZABLE);
        return it == properties.end() || std::any_cast<bool>(it->second);
    }
    skin::SplitPaneSkin::SplitPaneSkin(SplitPane& control) : PublicSkin(control, [&control] { return std::make_shared<control::SplitSkin>(control); }) {}
    SkinPtr SplitPane::createDefaultSkin() { return std::make_shared<skin::SplitPaneSkin>(*this); }

    // ---- TitledPane ---------------------------------------------------------------------------

    namespace
    {
        /// The title of a titled pane. As in JavaFX 21 (tools/javafx-probes/TitledTitleLab), its children are the arrow
        /// button, the graphic and the text themselves, which style sheets reach as `.titled-pane > .title > .text`: the
        /// arrow is at the start, as high as it wants, in the middle; the text follows it, or the middle of the whole title
        /// when it is centred; a pane that cannot collapse has no arrow button.
        class TitleRegion final : public Label
        {
            class Skin final : public skin::LabeledSkin
            {
            public:
                Skin(TitleRegion& title, std::shared_ptr<layout::StackPane> arrow) : LabeledSkin(title), arrow_(std::move(arrow))
                {
                    showArrow(title.arrowShown_);
                }
                void showArrow(bool shown)
                {
                    extraChildren_ = shown ? std::vector<NodePtr>{arrow_} : std::vector<NodePtr>{};
                    updateChildren();
                    getSkinnable().requestLayout();
                }
                [[nodiscard]] double computeMinWidth(double h, double t, double r, double b, double l) const override { return computePrefWidth(h, t, r, b, l); }
                [[nodiscard]] double computePrefWidth(double h, double t, double r, double b, double l) const override { return LabeledSkin::computePrefWidth(h, t, r, b, l) + arrowWidth(); }
                [[nodiscard]] double computeMaxWidth(double, double, double, double, double) const override { return MAX_VALUE; }
                void layoutChildren(double x, double y, double w, double h) override
                {
                    const double aw = arrowWidth();
                    if (aw > 0)
                    {
                        const double ah = getSkinnable().snapSize(arrow_->prefHeight(-1));
                        arrow_->resizeRelocate(x, getSkinnable().snapPosition(y + (h - ah) / 2), aw, ah);
                    }
                    // The text follows the arrow; centred, it is in the middle of the whole title where there is room.
                    const auto hpos = getSkinnable().getAlignment().getHpos();
                    const double content = LabeledSkin::computePrefWidth(-1, 0, 0, 0, 0);
                    if (hpos != geometry::HPos::LEFT && content <= w - 2 * aw)
                        layoutLabelInArea(x, y, w, h);
                    else
                        layoutLabelInArea(x + aw, y, std::max(0.0, w - aw), h);
                }

            private:
                [[nodiscard]] double arrowWidth() const
                {
                    return extraChildren_.empty() ? 0 : getSkinnable().snapSize(arrow_->prefWidth(-1));
                }
                std::shared_ptr<layout::StackPane> arrow_;
            };

        public:
            explicit TitleRegion(std::shared_ptr<layout::StackPane> arrow) : arrow_(std::move(arrow)) { getStyleClass().setAll("title"); }
            [[nodiscard]] std::string_view getTypeSelector() const override { return "TitleRegion"; }
            void showArrow(bool shown)
            {
                arrowShown_ = shown;
                if (auto* skin = dynamic_cast<Skin*>(getSkin().get()))
                    skin->showArrow(shown);
            }

        protected:
            [[nodiscard]] SkinPtr createDefaultSkin() override { return std::make_shared<Skin>(*this, arrow_); }

        private:
            std::shared_ptr<layout::StackPane> arrow_;
            bool arrowShown_ = true;
        };

        class TitledSkin final : public SkinBase<TitledPane>
        {
        public:
            explicit TitledSkin(TitledPane& pane)
                : SkinBase(pane), arrow_(part("arrow-button")), title_(std::make_shared<TitleRegion>(arrow_)), content_(std::make_shared<ClippedPane>()), expansion_(pane.isExpanded() ? 1 : 0)
            {
                auto arrow = part("arrow");
                arrow->setMaxSize(layout::Region::USE_PREF_SIZE, layout::Region::USE_PREF_SIZE);
                arrow_->getChildren().add(arrow);
                // The ids of JavaFX 21's parts, which style sheets may name (tools/javafx-probes/SkinTreeLab).
                arrow_->setId("arrowRegion");
                arrow->setId("arrow");
                title_->textProperty().bind(pane.textProperty());
                title_->graphicProperty().bind(pane.graphicProperty());
                title_->fontProperty().bind(pane.fontProperty());
                title_->textFillProperty().bind(pane.textFillProperty());
                title_->mnemonicParsingProperty().bind(pane.mnemonicParsingProperty());
                title_->contentDisplayProperty().bind(pane.contentDisplayProperty());
                title_->graphicTextGapProperty().bind(pane.graphicTextGapProperty());
                title_->alignmentProperty().bind(pane.alignmentProperty());
                title_->textOverrunProperty().bind(pane.textOverrunProperty());
                title_->ellipsisStringProperty().bind(pane.ellipsisStringProperty());
                title_->underlineProperty().bind(pane.underlineProperty());
                content_->getStyleClass().setAll("content");
                getChildren().setAll(content_, title_);
                registerChangeListener(pane.contentProperty(), [this] { contentChanged(); });
                registerChangeListener(pane.expandedProperty(), [this] { animate(); });
                registerChangeListener(pane.collapsibleProperty(), [this] { updateArrow(); });
                keep(title_->addEventHandler(MouseEvent::MOUSE_PRESSED, [&pane](MouseEvent& event) {
                    if (event.getButton() == MouseButton::PRIMARY)
                        pane.requestFocus();
                }));
                keep(title_->addEventHandler(MouseEvent::MOUSE_RELEASED, [this](MouseEvent& event) {
                    if (event.getButton() == MouseButton::PRIMARY && title_->isHover())
                        toggle();
                }));
                keep(pane.addEventHandler(KeyEvent::KEY_PRESSED, [this, &pane](KeyEvent& event) {
                    if (pane.isFocused() && event.getCode() == KeyCode::SPACE) // not Enter, as in JavaFX
                    {
                        toggle();
                        event.consume();
                    }
                }));
                contentChanged();
                updateArrow();
                expansionChanged();
            }
            /// How far the pane is open, from 0 to 1.
            [[nodiscard]] double expansion() const { return expansion_; }
            [[nodiscard]] double titleHeight() const
            {
                const auto insets = control().getInsets();
                return insets.getTop() + control().snapSize(title_->prefHeight(-1)) + insets.getBottom();
            }

            [[nodiscard]] double computePrefWidth(double, double, double r, double, double l) const override { return l + r + std::max(control().snapSize(title_->prefWidth(-1)), content_->prefWidth(-1)); }
            [[nodiscard]] double computeMinWidth(double, double, double r, double, double l) const override { return l + r + std::max(control().snapSize(title_->prefWidth(-1)), content_->minWidth(-1)); } // the title does not shrink, as in JavaFX
            [[nodiscard]] double computePrefHeight(double w, double t, double r, double b, double l) const override
            {
                return t + b + control().snapSize(title_->prefHeight(-1)) + control().snapSize(content_->prefHeight(w < 0 ? -1 : std::max(0.0, w - l - r))) * expansion_;
            }
            [[nodiscard]] double computeMinHeight(double w, double t, double r, double b, double l) const override
            {
                return t + b + control().snapSize(title_->prefHeight(-1)) + control().snapSize(content_->minHeight(w < 0 ? -1 : std::max(0.0, w - l - r))) * expansion_;
            }
            [[nodiscard]] double computeMaxWidth(double, double, double, double, double) const override { return MAX_VALUE; }
            [[nodiscard]] double computeMaxHeight(double w, double, double, double, double) const override { return control().prefHeight(w); }
            [[nodiscard]] double computeBaselineOffset(double top, double, double, double) const override { return top + title_->getBaselineOffset(); }
            void layoutChildren(double x, double y, double w, double h) override
            {
                const double th = std::min(h, control().snapSize(title_->prefHeight(-1)));
                title_->resizeRelocate(x, y, w, th);
                content_->resizeRelocate(x, y + th, w, h - th);
            }

        private:
            void contentChanged()
            {
                content_->getChildren().clear();
                if (getSkinnable().getContent())
                    content_->getChildren().add(getSkinnable().getContent());
            }
            void updateArrow() { title_->showArrow(getSkinnable().isCollapsible()); }
            void toggle()
            {
                if (getSkinnable().isCollapsible())
                    getSkinnable().setExpanded(!getSkinnable().isExpanded());
            }
            void expansionChanged()
            {
                content_->setVisible(expansion_ > 0);
                arrow_->getChildren().get(0)->setRotate(-90 * (1 - expansion_)); // it points down, and to the right when closed
                control().requestLayout();
                if (auto* parent = dynamic_cast<layout::Region*>(control().getParent()))
                    parent->requestLayout();
            }
            void animate()
            {
                const auto& pane = getSkinnable();
                const double to = pane.isExpanded() ? 1 : 0, from = expansion_;
                timer_ = {};
                if (!pane.isAnimated() || pane.getScene() == nullptr || pane.getScene()->getWindow() == nullptr)
                {
                    expansion_ = to;
                    return expansionChanged();
                }
                timer_ = detail::UiThread::instance().addTimer([this, from, to, start = -1LL](long long now) mutable {
                    start = start < 0 ? now : start;
                    constexpr double DURATION = 200e6;
                    const double t = std::min(1.0, static_cast<double>(now - start) / DURATION);
                    expansion_ = t >= 1 ? to : from + (to - from) * t * t * (3 - 2 * t);
                    expansionChanged();
                    if (t >= 1)
                        timer_ = {};
                });
            }
            std::shared_ptr<layout::StackPane> arrow_;
            std::shared_ptr<TitleRegion> title_;
            std::shared_ptr<ClippedPane> content_;
            double expansion_;
            util::ScopedSubscription timer_;
        };
    }

    TitledPane::TitledPane(const std::string& title, NodePtr content)
        : Labeled(title), content_(this, "content", std::move(content)), expanded_(this, "expanded", true,
                                                                                   [this] {
                                                                                       pseudoClassStateChanged(pseudo("expanded"), isExpanded());
                                                                                       pseudoClassStateChanged(pseudo("collapsed"), !isExpanded());
                                                                                   }),
          animated_(this, this, "animated", "-fx-animated", true), collapsible_(this, this, "collapsible", "-fx-collapsible", true)
    {
        getStyleClass().setAll("titled-pane");
        setAccessibleRole(AccessibleRole::TITLED_PANE);
        css::setInitial(focusTraversableProperty(), true);
        pseudoClassStateChanged(pseudo("expanded"), true);
    }
    std::optional<Orientation> TitledPane::getContentBias() const { return getContent() ? getContent()->getContentBias() : std::nullopt; }
    skin::TitledPaneSkin::TitledPaneSkin(TitledPane& control) : PublicSkin(control, [&control] { return std::make_shared<control::TitledSkin>(control); }) {}
    SkinPtr TitledPane::createDefaultSkin() { return std::make_shared<skin::TitledPaneSkin>(*this); }

    // ---- Accordion ----------------------------------------------------------------------------

    namespace
    {
        class AccordionSkin final : public SkinBase<Accordion>
        {
        public:
            explicit AccordionSkin(Accordion& accordion) : SkinBase(accordion)
            {
                const auto rebuild = [this, &accordion] {
                    getChildren().setAll(std::vector<NodePtr>(accordion.getPanes().begin(), accordion.getPanes().end()));
                };
                keep(accordion.getPanes().subscribe(rebuild));
                keep(accordion.addEventHandler(KeyEvent::KEY_PRESSED, [&accordion](KeyEvent& event) {
                    const auto& panes = accordion.getPanes();
                    int at = -1;
                    for (int i = 0; i < panes.size(); ++i)
                        at = panes.get(i)->isFocused() ? i : at;
                    if (at < 0)
                        return;
                    const int last = panes.size() - 1;
                    switch (event.getCode())
                    {
                    case KeyCode::UP: at = at == 0 ? last : at - 1; break;
                    case KeyCode::DOWN: at = at == last ? 0 : at + 1; break;
                    case KeyCode::HOME: at = 0; break;
                    case KeyCode::END: at = last; break;
                    default: return;
                    }
                    panes.get(at)->requestFocus();
                    event.consume();
                }));
                rebuild();
            }
            // As in JavaFX 21, the widest pane without the insets of the Accordion: a padded Accordion gives its
            // panes less than they want (its least width and its heights do add the insets).
            [[nodiscard]] double computePrefWidth(double, double, double, double, double) const override
            {
                double width = 0;
                for (const auto& pane : getSkinnable().getPanes())
                    width = std::max(width, pane->prefWidth(-1));
                return width;
            }
            [[nodiscard]] double computeMinWidth(double, double, double r, double, double l) const override
            {
                double width = 0;
                for (const auto& pane : getSkinnable().getPanes())
                    width = std::max(width, pane->minWidth(-1));
                return l + width + r;
            }
            [[nodiscard]] double computePrefHeight(double, double t, double, double b, double) const override
            {
                double height = 0;
                for (const auto& pane : getSkinnable().getPanes())
                    height += control().snapSize(pane->prefHeight(-1));
                return t + height + b;
            }
            [[nodiscard]] double computeMinHeight(double, double t, double, double b, double) const override
            {
                double height = 0;
                for (const auto& pane : getSkinnable().getPanes())
                    height += measure(*pane).first;
                return t + height + b;
            }
            [[nodiscard]] double computeMaxWidth(double, double, double, double, double) const override { return MAX_VALUE; }
            [[nodiscard]] double computeMaxHeight(double, double, double, double, double) const override { return MAX_VALUE; }
            void layoutChildren(double x, double y, double w, double h) override
            {
                double rest = h;
                for (const auto& pane : getSkinnable().getPanes())
                    rest -= measure(*pane).first;
                double at = y;
                for (const auto& pane : getSkinnable().getPanes())
                {
                    const auto [title, open] = measure(*pane);
                    const double height = title + std::max(0.0, rest) * open;
                    pane->resizeRelocate(x, std::round(at), w, std::round(at + height) - std::round(at));
                    at += height;
                }
            }

        private:
            /// Height of the title and how far the pane is open.
            [[nodiscard]] static std::pair<double, double> measure(TitledPane& pane)
            {
                (void)pane.prefHeight(-1); // creates the skin
                if (const auto* skin = detail::skinAs<const TitledSkin>(pane.getSkin()))
                    return {skin->titleHeight(), skin->expansion()};
                return {pane.isExpanded() ? pane.minHeight(-1) : pane.prefHeight(-1), pane.isExpanded() ? 1 : 0};
            }
        };
    }

    Accordion::Accordion()
        : expandedPane_(this, "expandedPane", nullptr, [this] {
              const auto old = std::exchange(open_, getExpandedPane());
              // A pane that the accordion does not hold changes nothing in it, as in JavaFX 21
              // (tools/javafx-probes/AccordionPagingLab: the pane that was open stays open).
              if (open_ && !panes_.contains(open_))
                  return;
              if (old && old != open_)
                  old->setExpanded(false);
              if (open_)
                  open_->setExpanded(true);
          })
    {
        getStyleClass().setAll("accordion");
        panes_.addListener([this](collections::ObservableList<TitledPanePtr>::Change&) {
            watches_.clear();
            for (const auto& pane : panes_)
                watches_.emplace_back(pane->expandedProperty().subscribe([this, raw = pane.get()] {
                    (void)raw->isExpanded();
                    for (const auto& each : panes_)
                        if (each.get() == raw)
                            return paneChanged(TitledPanePtr(each));
                }));
            for (int i = 0; i < panes_.size(); ++i) // the style class that JavaFX gives the first pane
            {
                auto& classes = panes_.get(i)->getStyleClass();
                if (i == 0 && !classes.contains("first-titled-pane"))
                    classes.add("first-titled-pane");
                else if (i != 0)
                    classes.remove("first-titled-pane");
            }
            // An expanded pane that comes in collapses nothing (JavaFX 21, AccordionPagingLab); one that goes ends the
            // expansion.
            if (getExpandedPane() && !panes_.contains(getExpandedPane()))
                setExpandedPane(nullptr);
        });
    }
    void Accordion::paneChanged(const TitledPanePtr& pane)
    {
        if (pane->isExpanded())
            setExpandedPane(pane);
        else if (getExpandedPane() == pane)
            setExpandedPane(nullptr);
    }
    skin::AccordionSkin::AccordionSkin(Accordion& control) : PublicSkin(control, [&control] { return std::make_shared<control::AccordionSkin>(control); }) {}
    SkinPtr Accordion::createDefaultSkin()
    {
        collapseOthers();
        return std::make_shared<skin::AccordionSkin>(*this);
    }
    void Accordion::collapseOthers()
    {
        for (const auto& pane : std::vector<TitledPanePtr>(panes_.begin(), panes_.end()))
            if (pane != getExpandedPane() && pane->isExpanded())
                pane->setExpanded(false);
    }

    // ---- ToolBar ------------------------------------------------------------------------------

    namespace
    {
        class ToolBarSkin final : public SkinBase<ToolBar>
        {
        public:
            explicit ToolBarSkin(ToolBar& bar) : SkinBase(bar), more_(part("tool-bar-overflow-button")), popup_(std::make_shared<stage::Popup>())
            {
                more_->getChildren().add(part("arrow"));
                more_->setVisible(false);
                popup_->setAutoHide(true);
                keep(more_->addEventHandler(MouseEvent::MOUSE_PRESSED, [this](MouseEvent&) {
                    const auto box = more_->localToScreen(more_->getLayoutBounds());
                    vertical() ? popup_->show(*more_, box.getMaxX(), box.getMinY()) : popup_->show(*more_, box.getMinX(), box.getMaxY());
                    if (detail::isRightToLeft(*more_)) // now its width is known
                        vertical() ? popup_->show(*more_, box.getMinX() - popup_->getWidth(), box.getMinY()) : popup_->show(*more_, box.getMaxX() - popup_->getWidth(), box.getMaxY());
                }));
                keep(bar.addEventHandler(KeyEvent::KEY_PRESSED, [this](KeyEvent& event) { arrow(event); }));
                keep(bar.getItems().subscribe([this] { rebuild(); }));
                registerChangeListener(bar.orientationProperty(), [this] { rebuild(); });
                rebuild();
            }
            void dispose() override
            {
                popup_->hide();
                SkinBase::dispose();
            }
            /// The arrow keys inside the bar, as measured in JavaFX 21 (tools/javafx-probes/ArrowLab): right and down go to the
            /// next item, left and up to the one before. An arrow along the bar stops at its end; one across leaves the bar there,
            /// to the neighbour of the bar in that direction.
            void arrow(KeyEvent& event)
            {
                const KeyCode code = detail::logicalKey(control(), event.getCode());
                if (!code.isArrowKey() || event.isShiftDown() || event.isControlDown() || event.isAltDown() || event.isMetaDown())
                    return;
                auto* scene = getSkinnable().getScene();
                Node* owner = scene != nullptr ? scene->getFocusOwner() : nullptr;
                const auto& items = getSkinnable().getItems();
                const auto reachable = [](const Node& item) { return item.getScene() != nullptr && item.isVisible() && !item.isDisabled() && item.isFocusTraversable(); };
                int at = -1;
                for (int i = 0; i < items.size() && at < 0; ++i)
                    for (Node* n = owner; n != nullptr; n = n->getParent())
                        if (n == items.get(i).get())
                        {
                            at = i;
                            break;
                        }
                if (at < 0)
                    return;
                const bool forward = code == KeyCode::RIGHT || code == KeyCode::DOWN || code == KeyCode::KP_RIGHT || code == KeyCode::KP_DOWN;
                const bool alongBar = vertical() ? (code == KeyCode::UP || code == KeyCode::DOWN || code == KeyCode::KP_UP || code == KeyCode::KP_DOWN)
                                                 : (code == KeyCode::LEFT || code == KeyCode::RIGHT || code == KeyCode::KP_LEFT || code == KeyCode::KP_RIGHT);
                for (int i = at + (forward ? 1 : -1); i >= 0 && i < items.size(); i += forward ? 1 : -1)
                    if (reachable(*items.get(i)))
                    {
                        items.get(i)->requestFocus();
                        event.consume();
                        return;
                    }
                if (alongBar)
                    event.consume();
                // Leaving the bar, JavaFX looks for the neighbour from the bounds of the whole bar, not from the item.
                else if (scene != nullptr)
                {
                    const Direction way = code == KeyCode::UP || code == KeyCode::KP_UP       ? Direction::UP
                                          : code == KeyCode::DOWN || code == KeyCode::KP_DOWN ? Direction::DOWN
                                          : code == KeyCode::LEFT || code == KeyCode::KP_LEFT ? Direction::LEFT
                                                                                              : Direction::RIGHT;
                    if (scene->traverse(way, &getSkinnable()))
                        event.consume();
                }
            }
            [[nodiscard]] double computePrefWidth(double, double, double r, double, double l) const override { return l + r + (vertical() ? across() : along(all())); }
            [[nodiscard]] double computePrefHeight(double, double t, double, double b, double) const override { return t + b + (vertical() ? along(all()) : across()); }
            // As measured in JavaFX 21 a tool bar can become as small as 10 between its insets, whatever it holds.
            [[nodiscard]] double computeMinWidth(double, double, double r, double, double l) const override { return l + r + (vertical() ? across() : 10); }
            [[nodiscard]] double computeMinHeight(double, double t, double, double b, double) const override { return t + b + (vertical() ? 10 : across()); }
            [[nodiscard]] double computeMaxWidth(double, double, double, double, double) const override { return vertical() ? control().prefWidth(-1) : MAX_VALUE; }
            [[nodiscard]] double computeMaxHeight(double, double, double, double, double) const override { return vertical() ? MAX_VALUE : control().prefHeight(-1); }
            void layoutChildren(double x, double y, double w, double h) override
            {
                const double length = vertical() ? h : w;
                std::size_t count = all();
                if (along(count) > length + 0.01)
                    while (count > 0 && along(count) > length - moreSize())
                        --count;
                fill(count);
                const bool over = count < all();
                more_->setVisible(over);
                const double size = over ? moreSize() : 0;
                if (vertical())
                {
                    box_->resizeRelocate(x, y, w, h - size);
                    more_->resizeRelocate(x, y + h - size, w, size);
                }
                else
                {
                    box_->resizeRelocate(x, y, w - size, h);
                    more_->resizeRelocate(x + w - size, y, size, h);
                }
            }

        private:
            [[nodiscard]] bool vertical() const { return getSkinnable().getOrientation() == Orientation::VERTICAL; }
            [[nodiscard]] std::size_t all() const { return static_cast<std::size_t>(getSkinnable().getItems().size()); }
            [[nodiscard]] double spacing() const
            {
                if (const auto* row = dynamic_cast<const layout::HBox*>(box_.get()))
                    return control().snapSpace(row->getSpacing()); // in whole pixels, as the box itself counts it
                return control().snapSpace(static_cast<const layout::VBox&>(*box_).getSpacing());
            }
            [[nodiscard]] double moreSize() const { return control().snapSize(vertical() ? more_->prefHeight(-1) : more_->prefWidth(-1)); }
            /// Length of the first @p count items.
            [[nodiscard]] double along(std::size_t count) const
            {
                double result = 0;
                for (std::size_t i = 0; i < count; ++i)
                {
                    auto& item = *getSkinnable().getItems().get(static_cast<int>(i));
                    if (item.isManaged())
                        result += control().snapSize(vertical() ? item.prefHeight(-1) : item.prefWidth(-1)) + (result > 0 ? spacing() : 0);
                }
                return result;
            }
            [[nodiscard]] double across() const
            {
                double result = 0;
                for (const auto& item : getSkinnable().getItems())
                    result = std::max(result, control().snapSize(vertical() ? item->prefWidth(-1) : item->prefHeight(-1)));
                return result;
            }
            void rebuild()
            {
                popup_->hide();
                popup_->getContent().clear();
                if (vertical())
                {
                    auto box = std::make_shared<layout::VBox>();
                    box->setAlignment(geometry::Pos::TOP_CENTER);
                    box_ = box;
                }
                else
                {
                    auto box = std::make_shared<layout::HBox>();
                    box->setAlignment(geometry::Pos::CENTER_LEFT);
                    box_ = box;
                }
                box_->getStyleClass().setAll("container");
                overflow_ = std::make_shared<layout::VBox>();
                overflow_->getStyleClass().setAll("tool-bar-overflow");
                popup_->getContent().add(overflow_);
                shown_ = static_cast<std::size_t>(-1);
                getChildren().setAll(box_, more_);
                fill(all());
                control().requestLayout();
            }
            void fill(std::size_t count)
            {
                if (count == shown_)
                    return;
                shown_ = count;
                popup_->hide();
                const auto& items = getSkinnable().getItems().asVector();
                const auto middle = items.begin() + static_cast<std::ptrdiff_t>(count);
                overflow_->getChildren().clear();
                box_->getChildren().setAll(std::vector<NodePtr>(items.begin(), middle));
                overflow_->getChildren().setAll(std::vector<NodePtr>(middle, items.end()));
            }
            std::shared_ptr<layout::StackPane> more_;
            std::shared_ptr<stage::Popup> popup_;
            std::shared_ptr<layout::Pane> box_;
            std::shared_ptr<layout::VBox> overflow_;
            std::size_t shown_ = 0;
        };
    }

    ToolBar::ToolBar() : orientation_(this, this, "orientation", "-fx-orientation", Orientation::HORIZONTAL, [this] { showOrientation(*this, getOrientation()); })
    {
        getStyleClass().setAll("tool-bar");
        setAccessibleRole(AccessibleRole::TOOL_BAR);
        showOrientation(*this, Orientation::HORIZONTAL);
    }
    skin::ToolBarSkin::ToolBarSkin(ToolBar& control) : PublicSkin(control, [&control] { return std::make_shared<control::ToolBarSkin>(control); }) {}
    SkinPtr ToolBar::createDefaultSkin() { return std::make_shared<skin::ToolBarSkin>(*this); }

    std::any TitledPane::queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters)
    {
        return attribute == AccessibleAttribute::EXPANDED ? std::any(isExpanded()) : Labeled::queryAccessibleAttribute(attribute, parameters);
    }
    void TitledPane::executeAccessibleAction(AccessibleAction action, const std::vector<std::any>& parameters)
    {
        if (action == AccessibleAction::EXPAND)
            setExpanded(true);
        else if (action == AccessibleAction::COLLAPSE)
            setExpanded(false);
        else
            Labeled::executeAccessibleAction(action, parameters);
    }
}
