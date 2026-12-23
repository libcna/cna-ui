// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/ComboBoxBase.hpp"
#include "CNAUI/scene/control/DateCell.hpp"
#include "CNAUI/scene/control/TextField.hpp"
#include "CNAUI/util/Callback.hpp"
#include "CNAUI/util/StringConverter.hpp"

namespace cnaui::scene::control
{
    /// Lets the user enter a date or choose it in a calendar. Dates are std::chrono::year_month_day
    /// in place of java.time.LocalDate; one that is not ok(), such as LocalDate{}, is no date.
    class DatePicker : public ComboBoxBase<std::chrono::year_month_day>
    {
    public:
        using LocalDate = std::chrono::year_month_day;
        using DayCellFactory = util::Callback<DatePicker&, std::shared_ptr<DateCell>>;
        explicit DatePicker(LocalDate value = LocalDate{});
        CNAUI_PROPERTY(DayCellFactory, DayCellFactory, dayCellFactory)
        /// Adds DATE, a LocalDate, if there is one.
        [[nodiscard]] std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override
        {
            if (attribute == AccessibleAttribute::DATE)
                return getValue().ok() ? std::any(getValue()) : std::any();
            return ComboBoxBase::queryAccessibleAttribute(attribute, parameters);
        }
        /// Whether the calendar shows the numbers of the weeks (ISO 8601).
        CNAUI_BOOL_PROPERTY(ShowWeekNumbers, showWeekNumbers)
        CNAUI_PROPERTY(std::shared_ptr<util::StringConverter<LocalDate>>, Converter, converter)
        [[nodiscard]] const std::shared_ptr<TextField>& getEditor() const { return editor_; }
        [[nodiscard]] beans::property::ReadOnlyProperty<std::shared_ptr<TextField>>& editorProperty() { return editorProperty_; }
        /// Takes the text of the editor over as the value; throws std::invalid_argument if it is not a date.
        void commitValue();
        void cancelEdit() { showInEditor(); }
        void requestFocus() override { isEditable() ? editor_->requestFocus() : ComboBoxBase::requestFocus(); }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "DatePicker"; }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;
        void valueChanged() override { showInEditor(); }

    private:
        void showInEditor();
        std::shared_ptr<TextField> editor_ = std::make_shared<TextField>();
        css::StoredProperty<std::shared_ptr<TextField>> editorProperty_{this, "editor", editor_};
        css::OwnedProperty<DayCellFactory> dayCellFactory_;
        css::StyleableProperty<bool> showWeekNumbers_;
        css::OwnedProperty<std::shared_ptr<util::StringConverter<LocalDate>>> converter_;
    };
}
