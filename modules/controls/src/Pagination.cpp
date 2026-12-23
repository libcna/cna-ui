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
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/control/skin/PaginationSkin.hpp"

namespace cnaui::scene::control
{
    namespace
    {
        class PaginationSkin final : public SkinBase<Pagination>
        {
        public:
            explicit PaginationSkin(Pagination& control)
                : SkinBase(control), page_(std::make_shared<layout::StackPane>()), bar_(std::make_shared<layout::VBox>()), box_(std::make_shared<layout::HBox>()), info_(std::make_shared<Label>()),
                  left_(arrow("left-arrow", -1)), right_(arrow("right-arrow", 1))
            {
                page_->getStyleClass().add("page");
                bar_->getStyleClass().setAll("pagination-control");
                box_->getStyleClass().setAll("control-box");
                info_->getStyleClass().add("page-information");
                bar_->getChildren().addAll(box_, info_);
                getChildren().setAll(page_, bar_);
                registerChangeListener(control.currentPageIndexProperty(), [this] { showPage(); });
                registerChangeListener(control.pageCountProperty(), [this] { showBar(); });
                registerChangeListener(control.maxPageIndicatorCountProperty(), [this] { showBar(); });
                registerChangeListener(control.pageFactoryProperty(), [this] { showPage(); });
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
                showPage();
            }
            [[nodiscard]] double computePrefWidth(double, double, double right, double, double left) const override { return left + std::max(page_->prefWidth(-1), bar_->prefWidth(-1)) + right; }
            [[nodiscard]] double computePrefHeight(double, double top, double, double bottom, double) const override { return top + page_->prefHeight(-1) + bar_->prefHeight(-1) + bottom; }
            // As measured in JavaFX: what the two arrows and one number need, 70 with a font of 13.
            [[nodiscard]] double computeMinWidth(double, double, double right, double, double left) const override
            {
                const double button = control().snapSize(std::max(left_->minWidth(-1), left_->prefWidth(-1)));
                return left + 3 * button + 2 * control().snapSpace(box_->getSpacing()) + right;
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
            std::shared_ptr<layout::VBox> bar_;
            std::shared_ptr<layout::HBox> box_;
            std::shared_ptr<Label> info_;
            std::shared_ptr<Button> left_, right_;
            int shown_ = -1;
        };
    }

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
          pageFactory_(this, "pageFactory", nullptr)
    {
        validPageCount_ = getPageCount();
        getStyleClass().setAll("pagination");
        setAccessibleRole(AccessibleRole::PAGINATION);
        css::setInitial(focusTraversableProperty(), true);
    }
    skin::PaginationSkin::PaginationSkin(Pagination& control) : PublicSkin(control, [&control] { return std::make_shared<control::PaginationSkin>(control); }) {}
    SkinPtr Pagination::createDefaultSkin() { return std::make_shared<skin::PaginationSkin>(*this); }
}
