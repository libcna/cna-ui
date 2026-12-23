// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/chart/Axis.hpp"

namespace cnaui::scene::chart
{
    /// An axis for names, each with the same space.
    class CategoryAxis : public Axis<std::string>
    {
    public:
        [[nodiscard]] std::string_view getTypeSelector() const override { return "CategoryAxis"; }
        CategoryAxis();
        explicit CategoryAxis(const std::vector<std::string>& categories) : CategoryAxis() { categories_.setAll(categories); }
        CNAUI_PROPERTY(double, StartMargin, startMargin)
        CNAUI_PROPERTY(double, EndMargin, endMargin)
        /// Whether there is half a space before the first and after the last category.
        CNAUI_BOOL_PROPERTY(GapStartAndEnd, gapStartAndEnd)
        CNAUI_READ_ONLY_PROPERTY(double, CategorySpacing, categorySpacing)
        /// The names in their order. Those in the data are added until the application changes the list.
        [[nodiscard]] collections::ObservableList<std::string>& getCategories() { return categories_; }
        void setCategories(const std::vector<std::string>& categories) { categories_.setAll(categories); }

        [[nodiscard]] double getDisplayPosition(const std::string& value) const override;
        [[nodiscard]] std::string getValueForDisplay(double displayPosition) const override;
        [[nodiscard]] bool isValueOnAxis(const std::string& value) const override { return categories_.contains(value); }
        [[nodiscard]] double toNumericValue(const std::string& value) const override { return categories_.indexOf(value); }
        [[nodiscard]] std::string toRealValue(double value) const override;
        [[nodiscard]] double getZeroPosition() const override;
        void invalidateRange(const std::vector<std::string>& data) override;
        [[nodiscard]] double numericPosition(double value) const override;
        [[nodiscard]] bool isNumericOnAxis(double value) const override { return value >= 0 && value < categories_.size(); }

    protected:
        [[nodiscard]] std::any autoRange(double length) const override;
        void setRange(const std::any& range, bool animate) override;
        [[nodiscard]] std::any getRange() const override { return {}; }
        [[nodiscard]] std::vector<std::string> calculateTickValues(double length, const std::any& range) const override;
        [[nodiscard]] std::string getTickMarkLabel(const std::string& value) const override { return value; }
        [[nodiscard]] double rotationFor(double length, double labelWidth) const override;
        void layoutChildren() override;

    private:
        [[nodiscard]] double spacingFor(double length) const;
        css::StyleableProperty<double> startMargin_, endMargin_;
        css::StyleableProperty<bool> gapStartAndEnd_;
        css::StoredProperty<double> categorySpacing_;
        collections::ObservableList<std::string> categories_;
        bool own_ = true, updating_ = false; ///< whether the list comes from the data
    };
}
