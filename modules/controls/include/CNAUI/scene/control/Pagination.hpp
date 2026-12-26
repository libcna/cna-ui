// SPDX-License-Identifier: MIT
#pragma once

#include <limits>

#include "CNAUI/geometry/Side.hpp"
#include "CNAUI/scene/control/Control.hpp"
#include "CNAUI/util/Callback.hpp"

namespace cnaui::scene::control
{
    /// Shows one of many pages and buttons to go to the others.
    class Pagination : public Control
    {
    public:
        /// Style class for dots in place of numbers.
        static constexpr const char* STYLE_CLASS_BULLET = "bullet";
        /// Page count for "nobody knows how many".
        static constexpr int INDETERMINATE = std::numeric_limits<int>::max();
        /// Makes the content of a page. Nothing means that there is no such page.
        using PageFactory = util::Callback<int, NodePtr>;
        explicit Pagination(int pageCount = INDETERMINATE, int currentPageIndex = 0);
        CNAUI_PROPERTY(int, PageCount, pageCount)
        /// Adds ITEM_COUNT, the number of pages.
        [[nodiscard]] std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override
        {
            return attribute == AccessibleAttribute::ITEM_COUNT ? std::any(getPageCount()) : Control::queryAccessibleAttribute(attribute, parameters);
        }
        CNAUI_PROPERTY(int, CurrentPageIndex, currentPageIndex)
        /// How many pages have a button at the same time.
        CNAUI_PROPERTY(int, MaxPageIndicatorCount, maxPageIndicatorCount)
        CNAUI_PROPERTY(PageFactory, PageFactory, pageFactory)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Pagination"; }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;

    private:
        friend class PaginationView;
        css::OwnedProperty<int> pageCount_, currentPageIndex_;
        css::StyleableProperty<int> maxPageIndicatorCount_;
        int validPageCount_ = 1, validIndicatorCount_ = 10; ///< the last numbers that were taken
        css::OwnedProperty<PageFactory> pageFactory_;
        /// What JavaFX 21 keeps private in its skin and style sheets set: -fx-arrows-visible, -fx-page-information-visible,
        /// -fx-page-information-alignment, -fx-tooltip-visible and -fx-arrow-button-gap.
        css::StyleableProperty<bool> arrowsVisible_, pageInformationVisible_;
        css::StyleableProperty<geometry::Side> pageInformationAlignment_;
        css::StyleableProperty<bool> tooltipVisible_;
        css::StyleableProperty<double> arrowButtonGap_;
    };
}
