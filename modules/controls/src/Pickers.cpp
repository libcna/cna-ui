// SPDX-License-Identifier: MIT
#include <algorithm>
#include <array>
#include <cmath>

#include "CNAUI/detail/Orientation.hpp"
#include "CNAUI/detail/text/TextLayout.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/ColorPicker.hpp"
#include "CNAUI/scene/control/DatePicker.hpp"
#include "CNAUI/scene/control/Dialog.hpp"
#include "CNAUI/scene/control/Hyperlink.hpp"
#include "CNAUI/scene/control/Separator.hpp"
#include "CNAUI/scene/control/Slider.hpp"
#include "CNAUI/scene/control/skin/ComboBoxPopupControl.hpp"
#include "CNAUI/scene/layout/GridPane.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/util/converter/LocalDateStringConverter.hpp"
#include "CNAUI/scene/control/skin/DatePickerSkin.hpp"
#include "CNAUI/scene/control/skin/ColorPickerSkin.hpp"

namespace cnaui::scene::control
{
    using input::KeyCode;
    using input::MouseButton;
    using input::MouseEvent;
    using paint::Color;

    /// Reaches the properties of a colour picker that its skin reads (private to the control, as in JavaFX's skin).
    struct ColorPickerStyle
    {
        static css::StyleableProperty<bool>& labelVisible(ColorPicker& picker) { return picker.colorLabelVisible_; }
        static css::StyleableProperty<double>& rectWidth(ColorPicker& picker) { return picker.colorRectWidth_; }
        static css::StyleableProperty<double>& rectHeight(ColorPicker& picker) { return picker.colorRectHeight_; }
        static css::StyleableProperty<double>& rectX(ColorPicker& picker) { return picker.colorRectX_; }
        static css::StyleableProperty<double>& rectY(ColorPicker& picker) { return picker.colorRectY_; }
    };

    namespace
    {
        // ---- DatePicker -----------------------------------------------------------------------

        using LocalDate = DatePicker::LocalDate;
        using std::chrono::days;
        using std::chrono::months;
        using std::chrono::sys_days;

        LocalDate today() { return LocalDate(std::chrono::floor<days>(std::chrono::system_clock::now())); }
        /// Months later, on the last day of the month if it has no such day.
        LocalDate plusMonths(LocalDate date, int count)
        {
            const LocalDate moved = date + months(count);
            return moved.ok() ? moved : LocalDate(moved.year() / moved.month() / std::chrono::last);
        }
        int weekNumber(sys_days day)
        {
            const sys_days thursday = day + days(4 - static_cast<int>(std::chrono::weekday(day).iso_encoding()));
            return static_cast<int>((thursday - sys_days(LocalDate(thursday).year() / 1 / 1)).count()) / 7 + 1;
        }

        /// A month with buttons to see others.
        class Calendar final : public layout::VBox
        {
        public:
            Calendar(DatePicker& picker, std::function<void(LocalDate)> choose) : picker_(picker), choose_(std::move(choose)), grid_(std::make_shared<layout::GridPane>())
            {
                getStyleClass().setAll("date-picker-popup");
                auto top = std::make_shared<layout::HBox>();
                top->getStyleClass().setAll("month-year-pane");
                auto gap = std::make_shared<layout::Region>();
                layout::HBox::setHgrow(gap, layout::Priority::ALWAYS);
                top->getChildren().addAll(spinner(month_, 1), gap, spinner(year_, 12));
                month_->setPrefWidth(80);
                grid_->getStyleClass().setAll("calendar-grid");
                getChildren().addAll(top, grid_);
            }
            void showDate(LocalDate date)
            {
                marked_ = date.ok() ? date : today();
                rebuild();
            }
            bool keyPressed(const input::KeyEvent& event)
            {
                const auto step = [this](int count) {
                    marked_ = LocalDate(sys_days(marked_) + days(count));
                    rebuild();
                    return true;
                };
                const auto far = [this](int count) {
                    marked_ = plusMonths(marked_, count);
                    rebuild();
                    return true;
                };
                if (event.isAltDown() || event.isMetaDown())
                    return false;
                switch (detail::logicalKey(*this, event.getCode()))
                {
                case KeyCode::LEFT: return step(-1);
                case KeyCode::RIGHT: return step(1);
                case KeyCode::UP: return step(-7);
                case KeyCode::DOWN: return step(7);
                case KeyCode::PAGE_UP: return far(event.isControlDown() ? -12 : -1);
                case KeyCode::PAGE_DOWN: return far(event.isControlDown() ? 12 : 1);
                case KeyCode::HOME:
                    marked_ = today();
                    rebuild();
                    return true;
                case KeyCode::ENTER:
                case KeyCode::SPACE:
                    for (const auto& cell : cells_)
                        if (cell->getItem() == marked_ && !cell->isDisabled())
                            choose_(marked_);
                    return true;
                default: return false;
                }
            }

        private:
            std::shared_ptr<layout::HBox> spinner(const std::shared_ptr<Label>& label, int step)
            {
                auto box = std::make_shared<layout::HBox>();
                box->getStyleClass().setAll("spinner");
                const auto button = [&](const char* name, int by) {
                    auto shape = std::make_shared<layout::Region>();
                    shape->getStyleClass().setAll(std::string(name) + "-arrow");
                    shape->setMaxSize(USE_PREF_SIZE, USE_PREF_SIZE);
                    auto result = std::make_shared<Button>("", shape);
                    result->getStyleClass().add(std::string(name) + "-button");
                    result->setFocusTraversable(false);
                    result->setOnAction([this, by] {
                        marked_ = plusMonths(marked_, by);
                        rebuild();
                    });
                    return result;
                };
                label->getStyleClass().add("spinner-label");
                label->setAlignment(geometry::Pos::CENTER);
                label->setMaxHeight(1e9);
                box->getChildren().addAll(button("left", -step), label, button("right", step));
                return box;
            }
            void rebuild()
            {
                static constexpr std::array names{"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
                static constexpr std::array week{"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
                month_->setText(names[static_cast<unsigned>(marked_.month()) - 1]);
                year_->setText(std::to_string(static_cast<int>(marked_.year())));
                grid_->getChildren().clear();
                cells_.clear();
                const int numbers = picker_.isShowWeekNumbers() ? 1 : 0;
                const auto label = [](const std::string& text, const char* name) {
                    auto result = std::make_shared<Label>(text);
                    result->getStyleClass().add(name);
                    result->setMaxSize(1e9, 1e9);
                    return result;
                };
                for (int i = 0; i < 7; ++i)
                    grid_->add(label(week[static_cast<std::size_t>(i)], "day-name-cell"), i + numbers, 0);
                const sys_days first = marked_.year() / marked_.month() / 1;
                const sys_days start = first - days(static_cast<int>(std::chrono::weekday(first).iso_encoding()) - 1);
                const LocalDate now = today();
                for (int i = 0; i < 42; ++i)
                {
                    const LocalDate date(start + days(i));
                    if (numbers == 1 && i % 7 == 0)
                        grid_->add(label(std::to_string(weekNumber(sys_days(date))), "week-number-cell"), 0, i / 7 + 1);
                    std::shared_ptr<DateCell> cell;
                    if (picker_.getDayCellFactory())
                        cell = picker_.getDayCellFactory()(picker_);
                    if (!cell)
                        cell = std::make_shared<DateCell>();
                    cell->getStyleClass().add("day-cell");
                    if (date.month() != marked_.month())
                        cell->getStyleClass().add(sys_days(date) < first ? "previous-month" : "next-month");
                    if (date == now)
                        cell->getStyleClass().add("today");
                    cell->setMaxSize(1e9, 1e9);
                    cell->showValue(date, false);
                    cell->updateSelected(date == picker_.getValue());
                    cell->showFocused(date == marked_);
                    cell->addEventHandler(MouseEvent::MOUSE_RELEASED, [this, date](MouseEvent& event) {
                        if (event.getButton() != MouseButton::PRIMARY)
                            return;
                        const auto choose = choose_; // the cells may go away
                        choose(date);
                    });
                    cells_.push_back(cell);
                    grid_->add(cell, i % 7 + numbers, i / 7 + 1);
                }
            }
            DatePicker& picker_;
            std::function<void(LocalDate)> choose_;
            std::shared_ptr<Label> month_ = std::make_shared<Label>(), year_ = std::make_shared<Label>();
            std::shared_ptr<layout::GridPane> grid_;
            std::vector<std::shared_ptr<DateCell>> cells_;
            LocalDate marked_ = today();
        };

        /// The calendar that a date picker shows in its button. As measured in JavaFX 21 (DatePickerLab), it is as large
        /// as its padding in whole pixels: 7, 9, 11, 12 and 15 at 9, 13, 14, 16 and 20.
        class CalendarIcon final : public layout::Region
        {
        protected:
            [[nodiscard]] double computePrefWidth(double) const override { return snappedLeftInset() + snappedRightInset(); }
            [[nodiscard]] double computePrefHeight(double) const override { return snappedTopInset() + snappedBottomInset(); }
            [[nodiscard]] double computeMinWidth(double height) const override { return computePrefWidth(height); }
            [[nodiscard]] double computeMinHeight(double width) const override { return computePrefHeight(width); }
        };

        class DatePickerSkin final : public skin::ComboBoxPopupControl<LocalDate>
        {
        public:
            explicit DatePickerSkin(DatePicker& picker) : ComboBoxPopupControl(picker)
            {
                auto icon = std::make_shared<CalendarIcon>();
                icon->getStyleClass().setAll("arrow");
                icon->setMaxSize(layout::Region::USE_PREF_SIZE, layout::Region::USE_PREF_SIZE);
                arrowButton().getChildren().setAll(icon);
                picker.getEditor()->promptTextProperty().bind(picker.promptTextProperty());
                // As in JavaFX 21 (tools/javafx-probes/DatePickerEditableLab), a picker that is not editable keeps
                // its field, which shows the date or the prompt text and takes no typing; a click reaches the picker.
                const auto followEditable = [&picker] {
                    picker.getEditor()->setEditable(picker.isEditable());
                    picker.getEditor()->setMouseTransparent(!picker.isEditable());
                };
                registerChangeListener(picker.editableProperty(), followEditable);
                followEditable();
                calendar_ = std::make_shared<Calendar>(picker, [&picker](LocalDate date) {
                    picker.setValue(date);
                    picker.hide();
                });
                updateDisplayArea();
            }
            [[nodiscard]] std::shared_ptr<layout::Region> getPopupContent() override { return calendar_; }
            [[nodiscard]] NodePtr getDisplayNode() const override { return picker().getEditor(); }
            /// As measured in JavaFX 21 (tools/javafx-probes/DatePickerLab.java): the editor as it is, 170.25 and 27 at 13.
            [[nodiscard]] bool roundsDisplay() const override { return false; }

        protected:
            [[nodiscard]] std::shared_ptr<TextField> editor() const override { return picker().getEditor(); }
            void commitEditor() override
            {
                try
                {
                    picker().commitValue();
                }
                catch (const std::invalid_argument&)
                {
                    picker().cancelEdit();
                }
            }
            bool popupKeyPressed(input::KeyEvent& event) override { return calendar_->keyPressed(event); }
            void preparePopup(bool styled) override
            {
                if (!styled)
                    calendar_->showDate(picker().getValue());
            }

        private:
            [[nodiscard]] DatePicker& picker() const { return static_cast<DatePicker&>(getSkinnable()); }
            std::shared_ptr<Calendar> calendar_;
        };
    }

    DatePicker::DatePicker(LocalDate value)
        : dayCellFactory_(this, "dayCellFactory", nullptr), showWeekNumbers_(this, this, "showWeekNumbers", "-fx-show-week-numbers", false),
          converter_(this, "converter", std::make_shared<util::converter::LocalDateStringConverter>(), [this] { showInEditor(); })
    {
        getStyleClass().add("date-picker");
        editor_->getStyleClass().add("date-picker-display-node"); // the name that JavaFX gives it
        setAccessibleRole(AccessibleRole::DATE_PICKER);
        setEditable(true); // with a field of twelve columns, as in JavaFX
        if (value.ok())
            setValue(value);
    }
    void DatePicker::showInEditor()
    {
        if (getConverter())
            editor_->setText(getConverter()->toString(getValue()));
    }
    void DatePicker::commitValue()
    {
        if (!isEditable() || !getConverter())
            return;
        setValue(getConverter()->fromString(getEditor()->getText()));
        showInEditor();
    }
    skin::DatePickerSkin::DatePickerSkin(DatePicker& control) : PublicSkin(control, [&control] { return std::make_shared<control::DatePickerSkin>(control); }) {}
    std::shared_ptr<layout::Region> skin::DatePickerSkin::getPopupContent() const { return static_cast<control::DatePickerSkin&>(parts()).getPopupContent(); }
    NodePtr skin::DatePickerSkin::getDisplayNode() const { return static_cast<control::DatePickerSkin&>(parts()).getDisplayNode(); }
    std::shared_ptr<TextField> skin::DatePickerSkin::getEditor() const { return static_cast<control::DatePickerSkin&>(parts()).getEditor(); }
    SkinPtr DatePicker::createDefaultSkin() { return std::make_shared<skin::DatePickerSkin>(*this); }

    // ---- ColorPicker --------------------------------------------------------------------------

    namespace
    {
        /// The colours that a colour picker of JavaFX 21 shows by name (tools/javafx-probes/ColorPickerLab.java).
        const std::vector<std::pair<std::string, Color>>& namedColors()
        {
            static const std::vector<std::pair<std::string, Color>> known{
                {"Transparent", Color::TRANSPARENT}, {"Cyan", Color::CYAN}, {"Black", Color::BLACK}, {"Blue", Color::BLUE}, {"Dark Blue", Color::DARKBLUE},
                {"Dark Cyan", Color::DARKCYAN}, {"Dark Gray", Color::DARKGRAY}, {"Dark Green", Color::DARKGREEN}, {"Dark Magenta", Color::DARKMAGENTA},
                {"Dark Red", Color::DARKRED}, {"Magenta", Color::MAGENTA}, {"Gray", Color::GRAY}, {"Green", Color::GREEN}, {"Light Blue", Color::LIGHTBLUE},
                {"Light Cyan", Color::LIGHTCYAN}, {"Light Gray", Color::LIGHTGRAY}, {"Light Green", Color::LIGHTGREEN}, {"Light Yellow", Color::LIGHTYELLOW},
                {"Lime", Color::LIME}, {"Maroon", Color::MAROON}, {"Medium Blue", Color::MEDIUMBLUE}, {"Navy", Color::NAVY}, {"Olive", Color::OLIVE},
                {"Orange", Color::ORANGE}, {"Pink", Color::PINK}, {"Purple", Color::PURPLE}, {"Red", Color::RED}, {"Teal", Color::TEAL}, {"White", Color::WHITE},
                {"Yellow", Color::YELLOW}};
            return known;
        }
        /// The name of the colour, or its red, green and blue: a colour that is not opaque has no name but transparency.
        std::string colorText(const Color& color)
        {
            for (const auto& [name, value] : namedColors())
                if (value == color && (color.isOpaque() || color == Color::TRANSPARENT))
                    return name;
            const auto part = [](double c) { return static_cast<int>(std::lround(c * 255)); };
            return std::format("#{:02x}{:02x}{:02x}", part(color.getRed()), part(color.getGreen()), part(color.getBlue()));
        }

        constexpr int COLUMNS = 12;
        /// A row of greys, then tints and shades of eleven hues and grey.
        std::vector<Color> paletteColors()
        {
            std::vector<Color> result;
            for (int i = 0; i < COLUMNS; ++i)
                result.push_back(Color::gray(1 - i / (COLUMNS - 1.0)));
            struct Tone
            {
                double saturation, brightness;
            };
            for (const auto [saturation, brightness] : {Tone{0.15, 1.0}, Tone{0.3, 1.0}, Tone{0.5, 1.0}, Tone{0.75, 1.0}, Tone{1.0, 1.0}, Tone{1.0, 0.85}, Tone{1.0, 0.7}, Tone{1.0, 0.5}, Tone{1.0, 0.3}})
                for (int i = 0; i < COLUMNS; ++i)
                {
                    const Color c = Color::hsb(i * 30.0, saturation, brightness);
                    const auto whole = [](double part) { return static_cast<int>(std::lround(part * 255)); };
                    result.push_back(Color::rgb(whole(c.getRed()), whole(c.getGreen()), whole(c.getBlue())));
                }
            return result;
        }

        /// Makes a colour with sliders or from its text.
        class CustomColorDialog final : public Dialog<Color>
        {
        public:
            explicit CustomColorDialog(const Color& start) : field_(std::make_shared<TextField>()), after_(sample(start))
            {
                setTitle("Custom Color");
                auto grid = std::make_shared<layout::GridPane>();
                grid->setHgap(10);
                grid->setVgap(8);
                static constexpr std::array names{"Hue", "Saturation", "Brightness", "Opacity"};
                for (int i = 0; i < 4; ++i)
                {
                    auto& slider = sliders_[static_cast<std::size_t>(i)] = std::make_shared<Slider>(0, i == 0 ? 360 : 100, 0);
                    slider->setPrefWidth(220);
                    grid->add(std::make_shared<Label>(names[static_cast<std::size_t>(i)]), 0, i);
                    grid->add(slider, 1, i);
                    slider->valueProperty().subscribe([this](double) { slidersMoved(); });
                }
                grid->add(std::make_shared<Label>("Web"), 0, 4);
                grid->add(field_, 1, 4);
                grid->add(std::make_shared<layout::HBox>(sample(start), after_), 1, 5);
                field_->setOnAction([this] {
                    try
                    {
                        show(Color::web(field_->getText()));
                    }
                    catch (const std::invalid_argument&)
                    {
                        show(color_);
                    }
                });
                getDialogPane()->setContent(grid);
                getDialogPane()->getButtonTypes().addAll(ButtonType::OK, ButtonType::CANCEL);
                setResultConverter([this](const std::optional<ButtonType>& button) { return button == ButtonType::OK ? std::optional(color_) : std::nullopt; });
                show(start);
            }
            using DialogBase::show;

        private:
            static std::shared_ptr<shape::Rectangle> sample(const Color& color) { return std::make_shared<shape::Rectangle>(110, 26, color); }
            void show(const Color& color)
            {
                moving_ = true;
                sliders_[0]->setValue(color.getHue());
                sliders_[1]->setValue(color.getSaturation() * 100);
                sliders_[2]->setValue(color.getBrightness() * 100);
                sliders_[3]->setValue(color.getOpacity() * 100);
                moving_ = false;
                take(color);
            }
            void slidersMoved()
            {
                if (!moving_)
                    take(Color::hsb(sliders_[0]->getValue(), sliders_[1]->getValue() / 100, sliders_[2]->getValue() / 100, sliders_[3]->getValue() / 100));
            }
            void take(const Color& color)
            {
                color_ = color;
                after_->setFill(color);
                const auto part = [](double c) { return static_cast<int>(std::lround(c * 255)); };
                field_->setText(std::format("#{:02x}{:02x}{:02x}", part(color.getRed()), part(color.getGreen()), part(color.getBlue())) + (color.isOpaque() ? "" : std::format("{:02x}", part(color.getOpacity()))));
            }
            std::array<std::shared_ptr<Slider>, 4> sliders_;
            std::shared_ptr<TextField> field_;
            std::shared_ptr<shape::Rectangle> after_;
            Color color_;
            bool moving_ = true; // until all sliders exist
        };

        class ColorPickerSkin final : public skin::ComboBoxPopupControl<Color>
        {
        public:
            explicit ColorPickerSkin(ColorPicker& picker)
                : ComboBoxPopupControl(picker), label_(std::make_shared<Label>()), sample_(std::make_shared<shape::Rectangle>(12, 12)), palette_(std::make_shared<layout::VBox>()),
                  grid_(std::make_shared<layout::GridPane>())
            {
                auto box = std::make_shared<layout::StackPane>(sample_);
                box->getStyleClass().setAll("picker-color");
                sample_->getStyleClass().add("picker-color-rect");
                label_->getStyleClass().add("color-picker-label");
                label_->setGraphic(box);
                label_->setMouseTransparent(true);
                palette_->getStyleClass().setAll("color-palette");
                grid_->getStyleClass().setAll("color-picker-grid");
                auto link = std::make_shared<Hyperlink>("Custom Color...");
                link->setFocusTraversable(false);
                link->setOnAction([this] { makeColor(); });
                palette_->getChildren().addAll(grid_, std::make_shared<Separator>(), link);
                registerChangeListener(picker.valueProperty(), [this] { showValue(); });
                // as in JavaFX 21 (tools/javafx-probes/ColorPickerCssLab): without its label the picker shows the colour
                // alone; the rectangle takes the size and the place that style sheets give it
                registerChangeListener(ColorPickerStyle::labelVisible(picker), [this] { showValue(); });
                for (auto* property : {&ColorPickerStyle::rectWidth(picker), &ColorPickerStyle::rectHeight(picker), &ColorPickerStyle::rectX(picker), &ColorPickerStyle::rectY(picker)})
                    registerChangeListener(*property, [this] { shapeSample(); });
                shapeSample();
                showValue();
                updateDisplayArea();
            }
            // As measured in JavaFX a colour picker can become as small as its button with the arrow.
            [[nodiscard]] double computeMinWidth(double, double, double, double, double) const override { return arrowButtonExactWidth(); }
            /// As measured in JavaFX 21 (tools/javafx-probes/ColorPickerLab.java): as wide as the button and the label with
            /// the longest name that it can show, whatever colour it has; 144.72 at 13, with "Dark Magenta".
            [[nodiscard]] double computePrefWidth(double, double, double right, double, double left) const override
            {
                const auto& graphic = label_->getGraphic();
                double label = label_->snappedLeftInset() + (graphic ? graphic->prefWidth(-1) : 0) + label_->snappedRightInset();
                if (ColorPickerStyle::labelVisible(picker()).get())
                {
                    double longest = 0;
                    for (const auto& [name, value] : namedColors())
                        longest = std::max(longest, detail::TextLayout::measure(name, label_->getFont()));
                    label += (graphic ? label_->getGraphicTextGap() : 0) + longest;
                }
                return left + label + arrowWidth() + right;
            }
            [[nodiscard]] double computeMinHeight(double, double, double, double, double) const override { return arrowButtonHeight(); }
            [[nodiscard]] std::shared_ptr<layout::Region> getPopupContent() override { return palette_; }
            [[nodiscard]] NodePtr getDisplayNode() const override { return label_; }

        protected:
            [[nodiscard]] std::shared_ptr<TextField> editor() const override { return nullptr; }
            void commitEditor() override {}
            bool popupKeyPressed(input::KeyEvent& event) override
            {
                const int count = static_cast<int>(squares_.size());
                int next = marked_;
                switch (detail::logicalKey(control(), event.getCode()))
                {
                case KeyCode::LEFT: next -= 1; break;
                case KeyCode::RIGHT: next += 1; break;
                case KeyCode::UP: next -= COLUMNS; break;
                case KeyCode::DOWN: next += COLUMNS; break;
                case KeyCode::ENTER:
                case KeyCode::SPACE:
                    if (marked_ >= 0)
                        choose(colors_[static_cast<std::size_t>(marked_)]);
                    return true;
                default: return false;
                }
                if (marked_ < 0)
                    next = 0;
                if (next >= 0 && next < count)
                    mark(next);
                return true;
            }
            bool keyPressed(input::KeyEvent& event) override
            {
                if (event.getCode() != KeyCode::SPACE && event.getCode() != KeyCode::ENTER)
                    return false;
                picker().show();
                return true;
            }
            void preparePopup(bool styled) override
            {
                if (styled)
                    return;
                colors_ = paletteColors();
                for (const auto& color : picker().getCustomColors())
                    colors_.push_back(color);
                grid_->getChildren().clear();
                squares_.clear();
                marked_ = -1;
                for (std::size_t i = 0; i < colors_.size(); ++i)
                {
                    auto square = std::make_shared<layout::StackPane>(std::make_shared<shape::Rectangle>(13, 13, colors_[i]));
                    square->getStyleClass().setAll("color-square");
                    square->addEventHandler(MouseEvent::MOUSE_RELEASED, [this, color = colors_[i]](MouseEvent& event) {
                        if (event.getButton() == MouseButton::PRIMARY)
                            choose(color);
                    });
                    squares_.push_back(square);
                    grid_->add(square, static_cast<int>(i) % COLUMNS, static_cast<int>(i) / COLUMNS);
                }
                if (const auto found = std::ranges::find(colors_, picker().getValue()); found != colors_.end())
                    mark(static_cast<int>(found - colors_.begin()));
            }

        private:
            [[nodiscard]] ColorPicker& picker() const { return static_cast<ColorPicker&>(getSkinnable()); }
            void mark(int index)
            {
                const auto selected = css::PseudoClass::getPseudoClass("selected");
                if (marked_ >= 0)
                    squares_[static_cast<std::size_t>(marked_)]->pseudoClassStateChanged(selected, false);
                marked_ = index;
                squares_[static_cast<std::size_t>(index)]->pseudoClassStateChanged(selected, true);
            }
            void choose(Color color)
            {
                picker().hide();
                picker().setValue(color);
            }
            void makeColor()
            {
                picker().hide();
                dialog_ = std::make_shared<CustomColorDialog>(picker().getValue());
                dialog_->initOwner(picker().getScene()->getWindow());
                // Not showAndWait(), so that it works inside a game as well.
                dialog_->setOnHidden([this](DialogEvent&) {
                    if (const auto color = dialog_->getResult())
                    {
                        if (!picker().getCustomColors().contains(*color))
                            picker().getCustomColors().add(*color);
                        picker().setValue(*color);
                    }
                });
                static_cast<DialogBase&>(*dialog_).show();
            }
            void showValue()
            {
                sample_->setFill(picker().getValue());
                label_->setText(ColorPickerStyle::labelVisible(picker()).get() ? colorText(picker().getValue()) : "");
                control().requestLayout();
            }
            void shapeSample()
            {
                auto& p = picker();
                sample_->setWidth(ColorPickerStyle::rectWidth(p).get());
                sample_->setHeight(ColorPickerStyle::rectHeight(p).get());
                sample_->setX(ColorPickerStyle::rectX(p).get());
                sample_->setY(ColorPickerStyle::rectY(p).get());
                control().requestLayout();
            }
            std::shared_ptr<Label> label_;
            std::shared_ptr<shape::Rectangle> sample_;
            std::shared_ptr<layout::VBox> palette_;
            std::shared_ptr<layout::GridPane> grid_;
            std::vector<Color> colors_;
            std::vector<std::shared_ptr<layout::StackPane>> squares_;
            int marked_ = -1;
            std::shared_ptr<CustomColorDialog> dialog_;
        };
    }

    ColorPicker::ColorPicker(Color color)
        // the first values of JavaFX 21's skin (ColorPickerCssLab)
        : colorLabelVisible_(this, this, "colorLabelVisible", "-fx-color-label-visible", true), colorRectWidth_(this, this, "colorRectWidth", "-fx-color-rect-width", 12.0),
          colorRectHeight_(this, this, "colorRectHeight", "-fx-color-rect-height", 12.0), colorRectX_(this, this, "colorRectX", "-fx-color-rect-x", 0.0),
          colorRectY_(this, this, "colorRectY", "-fx-color-rect-y", 0.0)
    {
        getStyleClass().add("color-picker");
        setValue(color);
    }
    skin::ColorPickerSkin::ColorPickerSkin(ColorPicker& control) : PublicSkin(control, [&control] { return std::make_shared<control::ColorPickerSkin>(control); }) {}
    std::shared_ptr<layout::Region> skin::ColorPickerSkin::getPopupContent() const { return static_cast<control::ColorPickerSkin&>(parts()).getPopupContent(); }
    NodePtr skin::ColorPickerSkin::getDisplayNode() const { return static_cast<control::ColorPickerSkin&>(parts()).getDisplayNode(); }
    std::shared_ptr<TextField> skin::ColorPickerSkin::getEditor() const { return static_cast<control::ColorPickerSkin&>(parts()).getEditor(); }
    SkinPtr ColorPicker::createDefaultSkin() { return std::make_shared<skin::ColorPickerSkin>(*this); }
}
