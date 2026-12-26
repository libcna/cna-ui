// SPDX-License-Identifier: MIT
#include "CNAUI/detail/Orientation.hpp"
#include "CNAUI/scene/control/Pagination.hpp"

#include <utility>
#include <algorithm>
#include <cmath>

#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/control/Skin.hpp"
#include "CNAUI/scene/control/ToggleButton.hpp"
#include "CNAUI/scene/control/Tooltip.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/control/skin/PaginationSkin.hpp"

namespace cnaui::scene::control
{
    /// The skin of a Pagination; skin::PaginationSkin shows it. The properties of style sheets that JavaFX 21 keeps private
    /// in its skin are private members of the control here, which this class reads.
    class PaginationView final : public SkinBase<Pagination>
    {
        /// The row of buttons and the page information, as JavaFX 21 places them (tools/javafx-probes/PaginationCssLab): the
        /// information below or above the buttons, or at the side with the buttons in the middle of the whole width; the
        /// buttons alone in the middle when the information is hidden.
        class Navigation final : public layout::Region
        {
        public:
            Navigation(Pagination& control, std::shared_ptr<layout::HBox> box, std::shared_ptr<Label> info) : control_(control), box_(std::move(box)), info_(std::move(info))
            {
                getStyleClass().setAll("pagination-control");
                getChildren().setAll(box_, info_);
            }
            [[nodiscard]] std::string_view getTypeSelector() const override { return "NavigationControl"; }

        protected:
            [[nodiscard]] double computePrefWidth(double) const override
            {
                const double box = snapSize(box_->prefWidth(-1)), info = shownInfo() ? snapSize(info_->prefWidth(-1)) : 0;
                return snappedLeftInset() + (beside() ? box + info : std::max(box, info)) + snappedRightInset();
            }
            [[nodiscard]] double computePrefHeight(double) const override
            {
                // the information counts also while it is hidden, as in JavaFX
                const double box = snapSize(box_->prefHeight(-1)), info = snapSize(info_->prefHeight(-1));
                return snappedTopInset() + (beside() ? std::max(box, info) : box + info) + snappedBottomInset();
            }
            [[nodiscard]] double computeMinHeight(double width) const override { return computePrefHeight(width); } // as in JavaFX
            void layoutChildren() override
            {
                const double x = snappedLeftInset(), y = snappedTopInset(), w = getWidth() - x - snappedRightInset(), h = getHeight() - y - snappedBottomInset();
                const double iw = snapSize(info_->prefWidth(-1)), ih = snapSize(info_->prefHeight(-1));
                if (!shownInfo())
                {
                    const double bh = std::min(h, snapSize(box_->prefHeight(-1)));
                    box_->resizeRelocate(x, snapPosition(y + (h - bh) / 2), w, bh);
                    return;
                }
                switch (side())
                {
                case geometry::Side::TOP:
                    info_->resizeRelocate(snapPosition(x + (w - iw) / 2), y, iw, ih);
                    box_->resizeRelocate(x, y + ih, w, std::max(0.0, h - ih));
                    break;
                case geometry::Side::LEFT:
                case geometry::Side::RIGHT:
                {
                    const double bw = snapSize(box_->prefWidth(-1));
                    box_->resizeRelocate(snapPosition(x + (w - bw) / 2), y, bw, h);
                    info_->resizeRelocate(side() == geometry::Side::LEFT ? x : x + w - iw, snapPosition(y + (h - ih) / 2), iw, ih);
                    break;
                }
                case geometry::Side::BOTTOM:
                    box_->resizeRelocate(x, y, w, std::max(0.0, h - ih));
                    info_->resizeRelocate(snapPosition(x + (w - iw) / 2), y + h - ih, iw, ih);
                    break;
                }
            }

        private:
            [[nodiscard]] bool shownInfo() const { return control_.pageInformationVisible_.get(); }
            [[nodiscard]] geometry::Side side() const { return control_.pageInformationAlignment_.get(); }
            [[nodiscard]] bool beside() const { return shownInfo() && (side() == geometry::Side::LEFT || side() == geometry::Side::RIGHT); }
            Pagination& control_;
            std::shared_ptr<layout::HBox> box_;
            std::shared_ptr<Label> info_;
        };

    public:
        explicit PaginationView(Pagination& control)
            : SkinBase(control), page_(std::make_shared<layout::StackPane>()), box_(std::make_shared<layout::HBox>()), info_(std::make_shared<Label>()),
              bar_(std::make_shared<Navigation>(control, box_, info_)), left_(arrow("left-arrow", -1)), right_(arrow("right-arrow", 1))
        {
            page_->getStyleClass().add("page");
            box_->getStyleClass().setAll("control-box");
            info_->getStyleClass().add("page-information");
            getChildren().setAll(page_, bar_);
            registerChangeListener(control.currentPageIndexProperty(), [this] { showPage(); });
            registerChangeListener(control.pageCountProperty(), [this] { showBar(); });
            registerChangeListener(control.maxPageIndicatorCountProperty(), [this] { showBar(); });
            registerChangeListener(control.pageFactoryProperty(), [this] { showPage(); });
            registerChangeListener(control.arrowsVisible_, [this] { showArrows(); });
            registerChangeListener(control.arrowButtonGap_, [this] { showArrows(); });
            registerChangeListener(control.tooltipVisible_, [this] { showBar(); });
            registerChangeListener(control.pageInformationVisible_, [this] {
                info_->setVisible(getSkinnable().pageInformationVisible_.get());
                bar_->requestLayout();
            });
            registerChangeListener(control.pageInformationAlignment_, [this] { bar_->requestLayout(); });
            keep(control.addEventHandler(input::MouseEvent::MOUSE_PRESSED, [&control](input::MouseEvent&) { control.requestFocus(); }));
            keep(control.addEventHandler(input::KeyEvent::KEY_PRESSED, [this](input::KeyEvent& event) {
                const auto code = detail::logicalKey(getSkinnable(), event.getCode());
                if (code == input::KeyCode::LEFT)
                    go(getSkinnable().getCurrentPageIndex() - 1);
                else if (code == input::KeyCode::RIGHT)
                    go(getSkinnable().getCurrentPageIndex() + 1);
                else
                    return;
                event.consume();
            }));
            info_->setVisible(control.pageInformationVisible_.get());
            showArrows();
            showPage();
        }
        [[nodiscard]] double computePrefWidth(double, double, double right, double, double left) const override { return left + std::max(page_->prefWidth(-1), bar_->prefWidth(-1)) + right; }
        [[nodiscard]] double computePrefHeight(double, double top, double, double bottom, double) const override { return top + page_->prefHeight(-1) + bar_->prefHeight(-1) + bottom; }
        // As measured in JavaFX: what the two arrows, the gaps beside them and one number need, 70 with a font of 13, and the
        // page information when it is at a side.
        [[nodiscard]] double computeMinWidth(double, double, double right, double, double left) const override
        {
            const auto& c = getSkinnable();
            const double button = control().snapSize(std::max(left_->minWidth(-1), left_->prefWidth(-1)));
            const bool beside = c.pageInformationVisible_.get() && (c.pageInformationAlignment_.get() == geometry::Side::LEFT || c.pageInformationAlignment_.get() == geometry::Side::RIGHT);
            return left + 3 * button + 2 * control().snapSpace(box_->getSpacing()) + 2 * control().snapSpace(c.arrowButtonGap_.get()) + (beside ? control().snapSize(info_->prefWidth(-1)) : 0) + right;
        }
        void layoutChildren(double x, double y, double w, double h) override
        {
            const double bar = std::min(h, std::ceil(bar_->prefHeight(-1)));
            page_->resizeRelocate(x, y, w, h - bar);
            bar_->resizeRelocate(x, y + h - bar, w, bar);
        }

    private:
        std::shared_ptr<Button> arrow(const char* name, int step)
        {
            auto shape = std::make_shared<layout::Region>();
            shape->getStyleClass().setAll(name);
            shape->setMaxSize(layout::Region::USE_PREF_SIZE, layout::Region::USE_PREF_SIZE);
            auto button = std::make_shared<Button>("", shape);
            button->getStyleClass().add(std::string(name) + "-button");
            button->setFocusTraversable(false);
            button->setOnAction([this, step] { go(getSkinnable().getCurrentPageIndex() + step); });
            return button;
        }
        /// Hidden arrows keep their room, as in JavaFX; the gap lies between them and the numbers.
        void showArrows()
        {
            const auto& control = getSkinnable();
            left_->setVisible(control.arrowsVisible_.get());
            right_->setVisible(control.arrowsVisible_.get());
            const double gap = control.arrowButtonGap_.get();
            layout::HBox::setMargin(*left_, geometry::Insets(0, gap, 0, 0));
            layout::HBox::setMargin(*right_, geometry::Insets(0, 0, 0, gap));
            box_->requestLayout();
        }
        void go(int index)
        {
            if (index >= 0 && index < getSkinnable().getPageCount())
                getSkinnable().setCurrentPageIndex(index);
        }
        void showPage()
        {
            auto& control = getSkinnable();
            const int index = control.getCurrentPageIndex();
            NodePtr content;
            if (control.getPageFactory())
                content = control.getPageFactory()(index);
            if (!content && control.getPageFactory() && index > 0 && index != shown_)
            {
                // The pages end before this one.
                const int last = std::clamp(shown_, 0, index - 1);
                control.setPageCount(index);
                if (control.getCurrentPageIndex() != last)
                    control.setCurrentPageIndex(last);
                return showBar();
            }
            shown_ = index;
            page_->getChildren().clear();
            if (content)
                page_->getChildren().add(content);
            showBar();
        }
        void showBar()
        {
            auto& control = getSkinnable();
            const int index = control.getCurrentPageIndex(), count = control.getPageCount(), group = control.getMaxPageIndicatorCount();
            const int first = index / group * group, last = count - first > group ? first + group : count;
            std::vector<NodePtr> nodes{left_};
            for (int i = first; i < last; ++i)
            {
                auto button = std::make_shared<ToggleButton>(std::to_string(i + 1));
                button->getStyleClass().add("number-button");
                button->setFocusTraversable(false);
                button->setSelected(i == index);
                if (control.tooltipVisible_.get())
                    button->setTooltip(std::make_shared<Tooltip>(std::to_string(i + 1))); // the number, as in JavaFX
                button->setOnAction([this, i, raw = button.get()] {
                    raw->setSelected(true);
                    go(i);
                });
                nodes.push_back(button);
            }
            nodes.push_back(right_);
            box_->getChildren().setAll(std::move(nodes));
            left_->setDisable(index == 0);
            right_->setDisable(index >= count - 1);
            info_->setText(std::to_string(index + 1) + "/" + (count == Pagination::INDETERMINATE ? "..." : std::to_string(count)));
            control.requestLayout();
        }
        std::shared_ptr<layout::StackPane> page_;
        std::shared_ptr<layout::HBox> box_;
        std::shared_ptr<Label> info_;
        std::shared_ptr<Navigation> bar_;
        std::shared_ptr<Button> left_, right_;
        int shown_ = -1;
    };

    Pagination::Pagination(int pageCount, int currentPageIndex)
        : pageCount_(this, "pageCount", std::max(1, pageCount),
                     [this] {
                         // As in JavaFX: a number below one is not taken, and another number of pages starts at the first.
                         if (getPageCount() < 1)
                             return setPageCount(validPageCount_);
                         if (std::exchange(validPageCount_, getPageCount()) != getPageCount())
                             setCurrentPageIndex(0);
                     }),
          currentPageIndex_(this, "currentPageIndex", std::clamp(currentPageIndex, 0, std::max(1, pageCount) - 1),
                            [this] {
                                if (const int index = std::clamp(getCurrentPageIndex(), 0, getPageCount() - 1); index != getCurrentPageIndex())
                                    setCurrentPageIndex(index);
                            }),
          maxPageIndicatorCount_(this, this, "maxPageIndicatorCount", "-fx-max-page-indicator-count", 10,
                                 [this] {
                                     // As in JavaFX: a number below one is not taken; any try starts at the first page.
                                     if (getMaxPageIndicatorCount() < 1)
                                     {
                                         setMaxPageIndicatorCount(validIndicatorCount_); // first, so that nobody sees the wrong number
                                         return setCurrentPageIndex(0);
                                     }
                                     if (std::exchange(validIndicatorCount_, getMaxPageIndicatorCount()) != getMaxPageIndicatorCount())
                                         setCurrentPageIndex(0);
                                 }),
          pageFactory_(this, "pageFactory", nullptr),
          // the first values of JavaFX 21's skin (PaginationCssLab); the style sheet shows the arrows, the information and the
          // tooltips, as JavaFX's does
          arrowsVisible_(this, this, "arrowsVisible", "-fx-arrows-visible", false), pageInformationVisible_(this, this, "pageInformationVisible", "-fx-page-information-visible", false),
          pageInformationAlignment_(this, this, "pageInformationAlignment", "-fx-page-information-alignment", geometry::Side::BOTTOM),
          tooltipVisible_(this, this, "tooltipVisible", "-fx-tooltip-visible", false), arrowButtonGap_(this, this, "arrowButtonGap", "-fx-arrow-button-gap", 4.0)
    {
        validPageCount_ = getPageCount();
        getStyleClass().setAll("pagination");
        setAccessibleRole(AccessibleRole::PAGINATION);
        css::setInitial(focusTraversableProperty(), true);
    }
    skin::PaginationSkin::PaginationSkin(Pagination& control) : PublicSkin(control, [&control] { return std::make_shared<control::PaginationView>(control); }) {}
    SkinPtr Pagination::createDefaultSkin() { return std::make_shared<skin::PaginationSkin>(*this); }
}
