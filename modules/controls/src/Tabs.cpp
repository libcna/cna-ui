// SPDX-License-Identifier: MIT
#include <algorithm>
#include <cmath>
#include <numeric>
#include <utility>

#include "CNAUI/detail/Orientation.hpp"
#include "CNAUI/detail/text/TextLayout.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/control/ContextMenu.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/control/Skin.hpp"
#include "CNAUI/scene/control/TabPane.hpp"
#include "CNAUI/scene/control/ToggleGroup.hpp"
#include "CNAUI/scene/control/Tooltip.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/control/skin/TabPaneSkin.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/css/StyleConverter.hpp"
#include "CNAUI/detail/UiThread.hpp"
#include "CNAUI/stage/Window.hpp"

namespace cnaui::css
{
    CNAUI_STYLE_ENUM(cnaui::detail::TabAnimation, {"none", E::NONE}, {"grow", E::GROW})
}

namespace cnaui::scene::control
{
    using geometry::Side;
    using input::KeyCode;
    using input::KeyEvent;
    using input::MouseButton;
    using input::MouseEvent;

    /// Reaches the properties of a tab pane that its skin reads (private to the control, as in JavaFX's skin).
    struct TabPaneStyle
    {
        [[nodiscard]] static bool opensGrowing(const TabPane& pane) { return pane.openTabAnimation_.get() == cnaui::detail::TabAnimation::GROW; }
        [[nodiscard]] static bool closesGrowing(const TabPane& pane) { return pane.closeTabAnimation_.get() == cnaui::detail::TabAnimation::GROW; }
    };

    namespace
    {
        constexpr double MAX_VALUE = layout::Region::MAX_VALUE;
        css::PseudoClass pseudo(const char* name) { return css::PseudoClass::getPseudoClass(name); }
        std::shared_ptr<layout::StackPane> part(const char* styleClass)
        {
            auto result = std::make_shared<layout::StackPane>();
            result->getStyleClass().setAll(styleClass);
            return result;
        }
        void showSide(Node& node, Side side)
        {
            node.pseudoClassStateChanged(pseudo("top"), side == Side::TOP);
            node.pseudoClassStateChanged(pseudo("right"), side == Side::RIGHT);
            node.pseudoClassStateChanged(pseudo("bottom"), side == Side::BOTTOM);
            node.pseudoClassStateChanged(pseudo("left"), side == Side::LEFT);
        }

        class TabSelectionModel final : public SingleSelectionModel<TabPtr>
        {
        public:
            explicit TabSelectionModel(const TabPane& pane) : pane_(pane) {}

        protected:
            [[nodiscard]] TabPtr getModelItem(int index) const override { return pane_.getTabs().get(index); }
            [[nodiscard]] int getItemCount() const override { return pane_.getTabs().size(); }

        private:
            const TabPane& pane_;
        };

        /// Holds parts that its owner places: it has the style class that JavaFX gives such a container and lays out
        /// nothing by itself.
        struct Holder final : layout::Pane
        {
            void layoutChildren() override {}
        };
        /// The row of tabs. At the left or right side the whole row is rotated, so it always lays
        /// out its tabs from left to right.
        class TabRow final : public layout::Region
        {
            struct TabNode final : layout::Region
            {
                TabNode(TabRow& forRow, const TabPtr& forTab) : row(forRow), tab(forTab), label(std::make_shared<Label>()), close(part("tab-close-button"))
                {
                    getStyleClass().setAll(tab->getStyleClass().asVector());
                    setId(tab->getId());
                    setStyle(tab->getStyle());
                    label->getStyleClass().setAll("tab-label"); // alone, as in JavaFX: a rule for .label does not mean tabs
                    label->setMouseTransparent(true);
                    label->textProperty().bind(tab->textProperty());
                    watches.emplace_back(tab->graphicProperty().subscribe([this] { showGraphic(); }));
                    showGraphic();
                    disableProperty().bind(tab->disableProperty());
                    // The parts stand in a container, with the style classes of JavaFX, so that a style sheet written
                    // for it finds them: .tab > .tab-container > .tab-label.
                    container->getStyleClass().setAll("tab-container");
                    focus->getStyleClass().setAll("focus-indicator");
                    focus->setMouseTransparent(true);
                    container->getChildren().setAll(label, close, focus);
                    getChildren().setAll(container);
                    setClip(cut); // the size of the header, which it has while it grows, as in JavaFX
                    const auto update = [this] { requestLayout(); };
                    watches.emplace_back(tab->closableProperty().subscribe([this, update] { (void)tab->isClosable(); update(); }));
                    watches.emplace_back(tab->tooltipProperty().subscribe([this] { Tooltip::install(*this, tab->getTooltip()); }));
                    if (tab->getTooltip())
                        Tooltip::install(*this, tab->getTooltip());
                    addEventHandler(MouseEvent::MOUSE_PRESSED, [this](MouseEvent& event) {
                        auto& pane = row.pane_;
                        pane.requestFocus();
                        held = row.along(event) - getLayoutX();
                        if (event.getButton() == MouseButton::PRIMARY)
                            pane.getSelectionModel()->select(tab);
                        else if (event.getButton() == MouseButton::MIDDLE && closes())
                            row.closeTab(TabPtr(tab));
                    });
                    addEventHandler(input::ContextMenuEvent::CONTEXT_MENU_REQUESTED, [this](input::ContextMenuEvent& event) {
                        if (!tab->getContextMenu())
                            return;
                        tab->getContextMenu()->show(*this, event.getScreenX(), event.getScreenY());
                        event.consume();
                    });
                    addEventHandler(MouseEvent::MOUSE_DRAGGED, [this](MouseEvent& event) {
                        if (row.pane_.getTabDragPolicy() == TabPane::TabDragPolicy::REORDER && event.getButton() == MouseButton::PRIMARY)
                            row.drag(*this, event);
                    });
                    addEventHandler(MouseEvent::MOUSE_RELEASED, [this](MouseEvent&) { row.drop(*this); });
                    close->addEventHandler(MouseEvent::MOUSE_PRESSED, [](MouseEvent& event) { event.consume(); });
                    close->addEventHandler(MouseEvent::MOUSE_RELEASED, [this](MouseEvent& event) {
                        event.consume();
                        if (event.getButton() == MouseButton::PRIMARY && close->isHover())
                            row.closeTab(TabPtr(tab));
                    });
                }
                void showGraphic()
                {
                    holder->getChildren().clear();
                    if (tab->getGraphic())
                        holder->getChildren().add(tab->getGraphic());
                    label->setGraphic(tab->getGraphic() ? holder : nullptr);
                }
                [[nodiscard]] bool closes() const
                {
                    const auto policy = row.pane_.getTabClosingPolicy();
                    return tab->isClosable() && (policy == TabPane::TabClosingPolicy::ALL_TABS || (policy == TabPane::TabClosingPolicy::SELECTED_TAB && tab->isSelected()));
                }
                [[nodiscard]] double computePrefWidth(double) const override
                {
                    const double text = std::clamp(std::ceil(label->prefWidth(-1)), row.pane_.getTabMinWidth(), std::max(row.pane_.getTabMinWidth(), row.pane_.getTabMaxWidth()));
                    return snappedLeftInset() + text + (closes() ? std::ceil(close->prefWidth(-1)) + GAP : 0) + snappedRightInset();
                }
                [[nodiscard]] double computePrefHeight(double) const override
                {
                    // As in JavaFX 21 (tools/javafx-probes/TabGraphicLab) the graphic does not count: a tab is as high
                    // with one as with its text alone, and a higher graphic sticks out of the middle of the label.
                    const double text = tab->getGraphic() ? label->snappedTopInset() + detail::TextLayout::controlLine(label->getFont()).height + label->snappedBottomInset()
                                                          : label->prefHeight(-1);
                    const double height = snappedTopInset() + std::ceil(std::max(text, close->prefHeight(-1))) + snappedBottomInset();
                    return std::clamp(height, row.pane_.getTabMinHeight(), std::max(row.pane_.getTabMinHeight(), row.pane_.getTabMaxHeight()));
                }
                void layoutChildren() override
                {
                    const double h = innerHeight();
                    container->resizeRelocate(snappedLeftInset(), snappedTopInset(), innerWidth(), h);
                    const double cw = closes() ? std::ceil(close->prefWidth(-1)) : 0, w = innerWidth() - (cw > 0 ? cw + GAP : 0);
                    close->setVisible(cw > 0);
                    centered(*label, 0, w, h);
                    centered(*close, w + GAP, cw, h);
                    focus->resizeRelocate(0, 0, innerWidth(), h);
                }
                /// In the middle of its room in the container, no larger than it wants to be.
                void centered(Node& node, double x, double w, double h) const
                {
                    const double nw = std::min(w, snapSize(node.prefWidth(-1))), nh = std::min(h, snapSize(node.prefHeight(-1)));
                    node.resizeRelocate(snapPosition(x + (w - nw) / 2), snapPosition((h - nh) / 2), nw, nh);
                }
                static constexpr double GAP = 8; ///< with the cross of 8 the close button takes 16, as in JavaFX
                TabRow& row;
                TabPtr tab;
                std::shared_ptr<Label> label;
                std::shared_ptr<layout::StackPane> close;
                std::shared_ptr<layout::StackPane> holder = std::make_shared<layout::StackPane>(); ///< of the graphic
                std::shared_ptr<layout::Pane> container = std::make_shared<Holder>();
                std::shared_ptr<layout::Region> focus = std::make_shared<layout::Region>();
                double held = 0; ///< where the pointer holds the tab
                bool dragged = false;
                std::vector<util::ScopedSubscription> watches;
                std::shared_ptr<shape::Rectangle> cut = std::make_shared<shape::Rectangle>();
                double grow = 1;        ///< how much of its width it has while it comes or goes
                int growing = 0;        ///< 1 while it comes, -1 while it goes
                bool closing = false;   ///< its tab has left the pane
                long long since = -1;   ///< when it began to come or go
            };

        public:
            explicit TabRow(TabPane& pane)
                : pane_(pane), background_(part("tab-header-background")), strip_(std::make_shared<Holder>()), clip_(std::make_shared<layout::Region>()), more_(part("tab-down-button")), menu_(std::make_shared<ContextMenu>())
            {
                getStyleClass().setAll("tab-header-area");
                strip_->getStyleClass().setAll("headers-region");
                strip_->setClip(clip_);
                more_->getChildren().add(part("arrow"));
                more_->addEventHandler(MouseEvent::MOUSE_PRESSED, [this](MouseEvent&) { openMenu(); });
                // As in JavaFX: .control-buttons-tab > .container > .tab-down-button
                auto inner = part("container");
                inner->getChildren().add(more_);
                buttons_->getChildren().add(inner);
                getChildren().setAll(background_, strip_, buttons_);
                addEventHandler(input::ScrollEvent::SCROLL, [this](input::ScrollEvent& event) {
                    offset_ += event.getDeltaY() != 0 ? event.getDeltaY() : event.getDeltaX() * detail::directionOf(*this);
                    requestLayout();
                    event.consume();
                });
                rebuild();
            }
            /// As in JavaFX 21 (tools/javafx-probes/TabAnimationLab, TabGrowLab), with -fx-open-tab-animation GROW the header of
            /// a tab that comes into a pane on the screen grows steadily to its width in 150 ms, and with -fx-close-tab-animation GROW the header of one
            /// that leaves keeps its place while it shrinks away.
            void rebuild()
            {
                const bool shown = isShownOnScreen();
                std::vector<std::shared_ptr<TabNode>> nodes;
                for (const auto& tab : pane_.getTabs())
                {
                    const auto old = std::ranges::find_if(nodes_, [&](const auto& node) { return node->tab == tab && !node->closing; });
                    if (old != nodes_.end())
                    {
                        nodes.push_back(*old);
                        continue;
                    }
                    auto node = std::make_shared<TabNode>(*this, tab);
                    if (shown && built_ && TabPaneStyle::opensGrowing(pane_))
                    {
                        node->grow = 0;
                        node->growing = 1;
                    }
                    nodes.push_back(std::move(node));
                }
                for (std::size_t i = 0; i < nodes_.size(); ++i)
                {
                    const auto& node = nodes_[i];
                    if (std::ranges::find(nodes, node) != nodes.end() || !(node->closing || (shown && TabPaneStyle::closesGrowing(pane_))))
                        continue;
                    if (!node->closing)
                    {
                        node->closing = true;
                        node->growing = -1;
                        node->since = -1;
                        node->setMouseTransparent(true);
                    }
                    nodes.insert(nodes.begin() + static_cast<std::ptrdiff_t>(std::min(i, nodes.size())), node);
                }
                nodes_ = std::move(nodes);
                strip_->getChildren().setAll(std::vector<NodePtr>(nodes_.begin(), nodes_.end()));
                built_ = true;
                update();
                animate();
            }
            /// The width of a header while it grows or shrinks: whole pixels, rounded up, as in JavaFX (TabGrowLab).
            [[nodiscard]] double grownWidth(const TabNode& node) const
            {
                const double width = node.prefWidth(-1);
                return node.grow >= 1 ? width : snapSize(width * node.grow);
            }
            [[nodiscard]] bool isShownOnScreen() const
            {
                const auto* scene = pane_.getScene();
                return scene != nullptr && scene->getWindow() != nullptr && scene->getWindow()->isShowing();
            }
            void animate()
            {
                if (animating_ || std::ranges::none_of(nodes_, [](const auto& node) { return node->growing != 0; }))
                    return;
                animating_ = true;
                timer_ = cnaui::detail::UiThread::instance().addTimer([this](long long now) {
                    constexpr double DURATION = 0.15; // seconds
                    // steadily both ways, as measured frame by frame (tools/javafx-probes/TabGrowLab)
                    bool moving = false, gone = false;
                    for (const auto& node : nodes_)
                    {
                        if (node->growing == 0)
                            continue;
                        node->since = node->since < 0 ? now : node->since;
                        const double t = std::min(1.0, static_cast<double>(now - node->since) / 1e9 / DURATION);
                        node->grow = node->growing > 0 ? t : 1 - t;
                        if (t < 1)
                            moving = true;
                        else
                        {
                            gone = gone || node->closing;
                            node->growing = 0;
                        }
                    }
                    if (gone)
                    {
                        std::erase_if(nodes_, [](const auto& node) { return node->closing && node->growing == 0; });
                        strip_->getChildren().setAll(std::vector<NodePtr>(nodes_.begin(), nodes_.end()));
                    }
                    requestLayout();
                    if (!moving)
                    {
                        animating_ = false;
                        timer_ = {};
                    }
                });
            }
            void update()
            {
                for (const auto& node : nodes_)
                {
                    node->pseudoClassStateChanged(pseudo("selected"), node->tab->isSelected());
                    showSide(*node, pane_.getSide());
                    const auto side = pane_.getSide();
                    node->holder->setRotate(pane_.isRotateGraphic() ? 0 : side == Side::LEFT ? 90 : side == Side::RIGHT ? -90 : 0);
                    node->requestLayout();
                }
                reveal_ = true;
                requestLayout();
            }

        protected:
            // As measured in JavaFX 21 (TabWidthLab.java among the probes) the row of tabs wants 15 more than its tabs and
            // its insets, however many tabs there are.
            [[nodiscard]] double computePrefWidth(double) const override { return snappedLeftInset() + tabsWidth() + 15 + snappedRightInset(); }
            [[nodiscard]] double computePrefHeight(double) const override
            {
                double height = 0;
                for (const auto& node : nodes_)
                    height = std::max(height, node->prefHeight(-1));
                return snappedTopInset() + height + snappedBottomInset();
            }
            void layoutChildren() override
            {
                background_->resizeRelocate(0, 0, getWidth(), getHeight());
                const double x = snappedLeftInset(), y = snappedTopInset(), h = innerHeight(), wanted = tabsWidth();
                const bool over = wanted > innerWidth();
                const double button = over ? std::ceil(buttons_->prefWidth(-1)) : 0, w = std::max(0.0, innerWidth() - button);
                buttons_->setVisible(over);
                // At the left the row runs upwards, but the first tab belongs to the top.
                const bool mirrored = pane_.getSide() == Side::LEFT;
                buttons_->resizeRelocate(mirrored ? x : x + w, y, button, h);
                strip_->resizeRelocate(mirrored ? x + button : x, y, w, h);
                clip_->resize(w, h);
                double at = 0;
                for (const auto& node : nodes_)
                {
                    const double width = grownWidth(*node);
                    if (reveal_ && node->tab->isSelected())
                        offset_ = std::max(std::min(offset_, w - at - width), -at); // the start matters more than the end
                    at += width;
                }
                reveal_ = false;
                offset_ = std::clamp(offset_, std::min(0.0, w - wanted), 0.0);
                at = offset_;
                for (const auto& node : nodes_)
                {
                    const double width = grownWidth(*node), height = node->prefHeight(-1);
                    node->resizeRelocate(mirrored ? w - at - width : at, pane_.getSide() == Side::BOTTOM ? 0 : h - height, width, height);
                    node->cut->setWidth(width);
                    node->cut->setHeight(height);
                    at += width;
                }
            }

        private:
            [[nodiscard]] double along(const MouseEvent& event) const { return strip_->sceneToLocal(geometry::Point2D(event.getSceneX(), event.getSceneY()), true).getX(); }
            /// The tab follows the pointer and changes places with the one whose middle it passes.
            void drag(TabNode& node, const MouseEvent& event)
            {
                node.dragged = true;
                node.setViewOrder(-1);
                const double left = along(event) - node.held, right = left + node.getWidth();
                node.setTranslateX(left - node.getLayoutX());
                const int direction = pane_.getSide() == Side::LEFT ? -1 : 1;
                for (const int step : {-1, 1})
                    while (passes(pane_.getTabs().indexOf(node.tab), step, step * direction < 0 ? left : right, step * direction))
                        swapTabs(pane_.getTabs().indexOf(node.tab), step);
                node.setTranslateX(left - node.getLayoutX());
            }
            /// Whether the edge of the tab at @p index is behind the middle of its neighbour.
            [[nodiscard]] bool passes(int index, int step, double edge, int direction) const
            {
                const int other = index + step;
                if (other < 0 || other >= pane_.getTabs().size())
                    return false;
                const auto& tab = pane_.getTabs().get(other);
                const auto found = std::ranges::find_if(nodes_, [&](const auto& node) { return node->tab == tab && !node->closing; });
                if (found == nodes_.end())
                    return false;
                const auto& neighbour = **found;
                const double middle = neighbour.getLayoutX() + neighbour.getWidth() / 2;
                return direction < 0 ? edge < middle : edge > middle;
            }
            void swapTabs(int index, int step)
            {
                std::vector<int> order(static_cast<std::size_t>(pane_.getTabs().size()));
                std::iota(order.begin(), order.end(), 0);
                std::swap(order[static_cast<std::size_t>(index)], order[static_cast<std::size_t>(index + step)]);
                pane_.getTabs().permute(order);
                layout();
            }
            static void drop(TabNode& node)
            {
                if (!std::exchange(node.dragged, false))
                    return;
                node.setTranslateX(0);
                node.setViewOrder(0);
            }
            [[nodiscard]] double tabsWidth() const
            {
                double width = 0;
                for (const auto& node : nodes_)
                    width += grownWidth(*node);
                return width;
            }
            void closeTab(const TabPtr& tab)
            {
                event::Event request(Tab::TAB_CLOSE_REQUEST_EVENT);
                tab->fireEvent(request);
                if (request.isConsumed() || !pane_.getTabs().contains(tab))
                    return;
                const auto keep = pane_.shared_from_this();
                pane_.getTabs().remove(tab);
                tab->fireEvent(event::Event(Tab::CLOSED_EVENT));
            }
            void openMenu()
            {
                std::vector<MenuItemPtr> items;
                auto group = std::make_shared<ToggleGroup>();
                for (const auto& tab : pane_.getTabs())
                {
                    auto item = std::make_shared<RadioMenuItem>(tab->getText());
                    item->setMnemonicParsing(false);
                    item->setToggleGroup(group);
                    item->setSelected(tab->isSelected());
                    item->setDisable(tab->isDisable());
                    item->setOnAction([this, tab] { pane_.getSelectionModel()->select(tab); });
                    items.push_back(std::move(item));
                }
                menu_->getItems().setAll(items);
                menu_->show(*more_, Side::BOTTOM, 0, 0);
            }
            TabPane& pane_;
            std::shared_ptr<layout::StackPane> background_;
            std::shared_ptr<layout::Pane> strip_;
            std::shared_ptr<layout::Region> clip_;
            std::shared_ptr<layout::StackPane> more_;
            std::shared_ptr<layout::StackPane> buttons_ = part("control-buttons-tab");
            std::shared_ptr<ContextMenu> menu_;
            std::vector<std::shared_ptr<TabNode>> nodes_;
            double offset_ = 0;
            bool reveal_ = true;
            bool built_ = false; ///< the tabs that a pane has at first come without growing
            bool animating_ = false;
            util::ScopedSubscription timer_;
        };

        class TabPaneSkin final : public SkinBase<TabPane>
        {
            struct Page
            {
                TabPtr tab;
                std::shared_ptr<layout::StackPane> area;
                util::ScopedSubscription content;
            };

        public:
            explicit TabPaneSkin(TabPane& pane) : SkinBase(pane), row_(std::make_shared<TabRow>(pane))
            {
                keep(pane.getTabs().subscribe([this] { rebuild(); }));
                registerChangeListener(pane.sideProperty(), [this] { update(); });
                registerChangeListener(pane.tabClosingPolicyProperty(), [this] { update(); });
                registerChangeListener(pane.rotateGraphicProperty(), [this] { update(); });
                for (auto* property : {&pane.tabMinWidthProperty(), &pane.tabMaxWidthProperty(), &pane.tabMinHeightProperty(), &pane.tabMaxHeightProperty()})
                    registerChangeListener(*property, [this] { update(); });
                consumeMouseEvents(false);
                keep(pane.addEventHandler(KeyEvent::KEY_PRESSED, [this, &pane](KeyEvent& event) {
                    const auto& m = event.modifiers();
                    const auto code = detail::logicalKey(pane, event.getCode());
                    int step = 0;
                    if (m.control && (code == KeyCode::TAB || code == KeyCode::PAGE_DOWN || code == KeyCode::PAGE_UP))
                        step = code == KeyCode::PAGE_UP || (code == KeyCode::TAB && m.shift) ? -1 : 1;
                    else if (pane.isFocused() && !m.control && !m.alt && !m.meta)
                    {
                        if (code == KeyCode::RIGHT || code == KeyCode::DOWN)
                            step = 1;
                        else if (code == KeyCode::LEFT || code == KeyCode::UP)
                            step = -1;
                        else if (code == KeyCode::HOME || code == KeyCode::END)
                        {
                            move(code == KeyCode::HOME ? -1 : pane.getTabs().size(), code == KeyCode::HOME ? 1 : -1);
                            return event.consume();
                        }
                    }
                    if (step == 0)
                        return;
                    move(pane.getSelectionModel()->getSelectedIndex(), step);
                    event.consume();
                }));
                rebuild();
            }
            [[nodiscard]] double computePrefWidth(double, double, double r, double, double l) const override
            {
                double width = 0;
                for (const auto& page : pages_)
                    width = std::max(width, page.area->prefWidth(-1));
                return l + r + (vertical() ? width + rowHeight() : std::max(width, row_->prefWidth(-1)));
            }
            [[nodiscard]] double computePrefHeight(double, double t, double, double b, double) const override
            {
                double height = 0;
                for (const auto& page : pages_)
                    height = std::max(height, page.area->prefHeight(-1));
                return t + b + (vertical() ? std::max(height, row_->prefWidth(-1)) : height + rowHeight());
            }
            [[nodiscard]] double computeMinWidth(double, double, double, double, double) const override { return 0; }
            [[nodiscard]] double computeMinHeight(double, double, double, double, double) const override { return 0; }
            [[nodiscard]] double computeMaxWidth(double, double, double, double, double) const override { return MAX_VALUE; }
            [[nodiscard]] double computeMaxHeight(double, double, double, double, double) const override { return MAX_VALUE; }
            void layoutChildren(double x, double y, double w, double h) override
            {
                const Side side = getSkinnable().getSide();
                const double rh = std::min(rowHeight(), vertical() ? w : h);
                const double length = vertical() ? h : w;
                row_->resize(length, rh);
                row_->setRotate(side == Side::LEFT ? -90 : side == Side::RIGHT ? 90 : 0);
                // A node turns around its middle.
                const double cx = side == Side::LEFT ? x + rh / 2 : side == Side::RIGHT ? x + w - rh / 2 : x + w / 2;
                const double cy = side == Side::TOP ? y + rh / 2 : side == Side::BOTTOM ? y + h - rh / 2 : y + h / 2;
                row_->relocate(cx - length / 2, cy - rh / 2);
                const double px = x + (side == Side::LEFT ? rh : 0), py = y + (side == Side::TOP ? rh : 0);
                for (const auto& page : pages_)
                    page.area->resizeRelocate(px, py, vertical() ? w - rh : w, vertical() ? h : h - rh);
            }
            void update()
            {
                for (const auto& page : pages_)
                    page.area->setVisible(page.tab->isSelected());
                row_->update();
                control().requestLayout();
            }

        private:
            [[nodiscard]] bool vertical() const { return getSkinnable().getSide() == Side::LEFT || getSkinnable().getSide() == Side::RIGHT; }
            [[nodiscard]] double rowHeight() const { return pages_.empty() ? 0 : control().snapSize(row_->prefHeight(-1)); }
            void move(int from, int step)
            {
                auto& pane = getSkinnable();
                const int count = pane.getTabs().size();
                for (int i = 0, at = from; i < count; ++i)
                {
                    at = ((at + step) % count + count) % count;
                    if (!pane.getTabs().get(at)->isDisable())
                        return pane.getSelectionModel()->select(at);
                }
            }
            void rebuild()
            {
                std::vector<Page> pages;
                for (const auto& tab : getSkinnable().getTabs())
                {
                    if (const auto old = std::ranges::find_if(pages_, [&](const Page& page) { return page.tab == tab; }); old != pages_.end())
                    {
                        pages.push_back(std::move(*old));
                        old->tab = nullptr;
                        continue;
                    }
                    auto area = part("tab-content-area");
                    const auto fill = [raw = area.get(), t = tab.get()] {
                        raw->getChildren().clear();
                        if (t->getContent())
                            raw->getChildren().add(t->getContent());
                    };
                    fill();
                    pages.push_back({tab, area, util::ScopedSubscription(tab->contentProperty().subscribe(fill))});
                }
                for (const auto& page : pages_)
                    if (page.tab)
                        page.area->getChildren().clear(); // the content may go to another place
                pages_ = std::move(pages);
                std::vector<NodePtr> children;
                for (const auto& page : pages_)
                    children.push_back(page.area);
                children.push_back(row_);
                getChildren().setAll(children);
                row_->rebuild();
                update();
            }
            std::shared_ptr<TabRow> row_;
            std::vector<Page> pages_;
        };
    }

    // ---- Tab ----------------------------------------------------------------------------------

    Tab::Tab(const std::string& text, NodePtr content)
        : text_(this, "text", text), graphic_(this, "graphic", nullptr), content_(this, "content", std::move(content)), id_(this, "id", ""), style_(this, "style", ""), tooltip_(this, "tooltip", nullptr),
          contextMenu_(this, "contextMenu", nullptr), closable_(this, "closable", true), disable_(this, "disable", false, [this] { updateDisabled(); }), userData_(this, "userData", std::any()), selected_(this, "selected", false), disabled_(this, "disabled", false),
          tabPane_(this, "tabPane", nullptr), styleClass_{"tab"}
    {
        watchPane_ = tabPane_.subscribe([this](TabPane*) { updateDisabled(); });
    }
    void Tab::updateDisabled() { disabled_.store(isDisable() || (getTabPane() != nullptr && getTabPane()->isDisabled())); }
    void Tab::buildEventDispatchChain(event::EventDispatchChain& chain) { chain.prepend(*this, weak_from_this().lock()); }

    // ---- TabPane ------------------------------------------------------------------------------

    TabPane::TabPane()
        : selectionModel_(this, "selectionModel", nullptr,
                          [this] {
                              selection_ = {};
                              if (getSelectionModel())
                                  selection_ = getSelectionModel()->selectedItemProperty().subscribe([this] { selectionChanged(); });
                              selectionChanged();
                          }),
          side_(this, "side", Side::TOP, [this] { showSide(*this, getSide()); }), tabClosingPolicy_(this, "tabClosingPolicy", TabClosingPolicy::SELECTED_TAB),
          tabDragPolicy_(this, "tabDragPolicy", TabDragPolicy::FIXED), rotateGraphic_(this, "rotateGraphic", false),
          tabMinWidth_(this, this, "tabMinWidth", "-fx-tab-min-width", 0), tabMaxWidth_(this, this, "tabMaxWidth", "-fx-tab-max-width", MAX_VALUE),
          tabMinHeight_(this, this, "tabMinHeight", "-fx-tab-min-height", 0), tabMaxHeight_(this, this, "tabMaxHeight", "-fx-tab-max-height", MAX_VALUE),
          // the first values of JavaFX 21's skin (TabAnimationLab)
          openTabAnimation_(this, this, "openTabAnimation", "-fx-open-tab-animation", cnaui::detail::TabAnimation::GROW),
          closeTabAnimation_(this, this, "closeTabAnimation", "-fx-close-tab-animation", cnaui::detail::TabAnimation::GROW)
    {
        getStyleClass().setAll("tab-pane");
        setAccessibleRole(AccessibleRole::TAB_PANE);
        css::setInitial(focusTraversableProperty(), true);
        showSide(*this, Side::TOP);
        setSelectionModel(std::make_shared<TabSelectionModel>(*this));
        disabledProperty().addListener([this](const auto&, bool, bool) {
            for (const auto& tab : tabs_)
                tab->updateDisabled();
        });
        tabs_.addListener([this](collections::ObservableList<TabPtr>::Change& change) {
            while (change.next())
            {
                for (const auto& tab : change.getRemoved())
                    if (!tabs_.contains(tab))
                        tab->tabPane_.store(nullptr);
                for (const auto& tab : change.getAddedSubList())
                    tab->tabPane_.store(this);
            }
            const auto& model = getSelectionModel();
            if (!model)
                return;
            const auto usable = [this](int index) { return index >= 0 && index < tabs_.size() && !tabs_.get(index)->isDisable(); };
            const int was = model->getSelectedIndex(), now = tabs_.indexOf(model->getSelectedItem());
            if (now >= 0)
            {
                if (now != was)
                    model->select(now);
                return;
            }
            // The one before the removed tab, or else any other.
            for (int i = std::min(std::max(was - 1, 0), tabs_.size() - 1); i >= 0; --i)
                if (usable(i))
                    return model->select(i);
            for (int i = 0; i < tabs_.size(); ++i)
                if (usable(i))
                    return model->select(i);
            model->clearSelection();
        });
    }
    TabPane::~TabPane()
    {
        for (const auto& tab : tabs_)
        {
            tab->tabPane_.store(nullptr);
            tab->selected_.store(false);
        }
    }
    void TabPane::selectionChanged()
    {
        const TabPtr next = getSelectionModel() ? getSelectionModel()->getSelectedItem() : nullptr;
        if (next == shownTab_)
            return;
        const TabPtr old = std::exchange(shownTab_, next);
        if (old)
            old->selected_.store(false);
        if (next)
            next->selected_.store(true);
        if (auto* skin = detail::skinAs<TabPaneSkin>(getSkin()))
            skin->update();
        if (old)
            old->fireEvent(event::Event(Tab::SELECTION_CHANGED_EVENT));
        if (next)
            next->fireEvent(event::Event(Tab::SELECTION_CHANGED_EVENT));
    }
    skin::TabPaneSkin::TabPaneSkin(TabPane& control) : PublicSkin(control, [&control] { return std::make_shared<control::TabPaneSkin>(control); }) {}
    SkinPtr TabPane::createDefaultSkin() { return std::make_shared<skin::TabPaneSkin>(*this); }
}
