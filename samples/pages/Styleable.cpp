// SPDX-License-Identifier: MIT
// A control of a program's own whose look comes from CSS (javafx.css): styleable properties made by a StyleablePropertyFactory, a
// CssMetaData written by hand with a SimpleStyleableDoubleProperty, the origins of the values, and the converters of javafx.css.converter.
#include <cmath>
#include <format>
#include <numbers>

#include <CNAUI/css/CssParser.hpp>
#include <CNAUI/css/SimpleStyleableBooleanProperty.hpp>
#include <CNAUI/css/SimpleStyleableDoubleProperty.hpp>
#include <CNAUI/css/SimpleStyleableFloatProperty.hpp>
#include <CNAUI/css/SimpleStyleableIntegerProperty.hpp>
#include <CNAUI/css/SimpleStyleableLongProperty.hpp>
#include <CNAUI/css/SimpleStyleableObjectProperty.hpp>
#include <CNAUI/css/SimpleStyleableStringProperty.hpp>
#include <CNAUI/css/StyleableBooleanProperty.hpp>
#include <CNAUI/css/StyleableFloatProperty.hpp>
#include <CNAUI/css/StyleableIntegerProperty.hpp>
#include <CNAUI/css/StyleableLongProperty.hpp>
#include <CNAUI/css/StyleConverter.hpp>
#include <CNAUI/css/Styleable.hpp>
#include <CNAUI/css/StyleableObjectProperty.hpp>
#include <CNAUI/css/StyleableStringProperty.hpp>
#include <CNAUI/scene/effect/Effect.hpp>
#include <CNAUI/scene/shape/Line.hpp>
#include <CNAUI/css/StyleablePropertyFactory.hpp>
#include <CNAUI/css/converter/Converters.hpp>
#include <CNAUI/scene/control/TextArea.hpp>
#include <CNAUI/scene/layout/Region.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/shape/Arc.hpp>
#include <CNAUI/scene/text/Text.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using control::Label;
using paint::Color;
using samples::button;
using samples::group;
using samples::row;

namespace
{
    /// A dial of a value between 0 and 1: its color, the width of its ring, its caption, the place of the caption and the gap
    /// around the ring all come from CSS (-dial-color, -dial-width, -dial-caption, -dial-caption-side and -dial-gap).
    class Dial : public layout::Region
    {
    public:
        static inline css::StyleablePropertyFactory<Dial> FACTORY;
        css::StyleableObjectProperty<Color> color = FACTORY.createStyleableColorProperty(this, "color", "-dial-color", [](Dial& d) { return &d.color; }, Color::GRAY);
        css::StyleableDoubleProperty ringWidth = FACTORY.createStyleableNumberProperty(this, "ringWidth", "-dial-width", [](Dial& d) { return &d.ringWidth; }, 8.0);
        css::StyleableStringProperty caption = FACTORY.createStyleableStringProperty(this, "caption", "-dial-caption", [](Dial& d) { return &d.caption; }, "dial");
        css::StyleableProperty<geometry::Side> captionSide = FACTORY.createStyleableEnumProperty<geometry::Side>(this, "captionSide", "-dial-caption-side", [](Dial& d) { return &d.captionSide; }, geometry::Side::BOTTOM);

        /// Meta data written by hand: the gap may be styled only while the dial is not fixed.
        struct GapMetaData final : css::CssMetaData<Dial, double>
        {
            GapMetaData() : CssMetaData("-dial-gap", css::converter::SizeConverter::getInstance(), 4.0) {}
            [[nodiscard]] bool isSettable(const Dial& dial) const override { return !dial.fixed; }
            [[nodiscard]] css::StyleableProperty<double>* getStyleableProperty(Dial& dial) const override { return &dial.gap; }
        };
        static inline const GapMetaData GAP;
        bool fixed = false;
        css::SimpleStyleableDoubleProperty gap{GAP, this, "gap", 4.0};
        // More meta data by hand, for properties of other kinds: the number of ticks around the ring, round ends of the ring, and
        // where the ring starts (an angle). The converters come from StyleConverter, as in JavaFX.
        static inline const css::CssMetaData<Dial, int> TICKS{"-dial-ticks", css::StyleConverter<>::getSizeConverter(), 0, false};
        static inline const css::CssMetaData<Dial, bool> ROUNDED{"-dial-rounded", css::StyleConverter<>::getBooleanConverter(), false, false};
        static inline const css::CssMetaData<Dial, float> START{"-dial-start", css::StyleConverter<>::getSizeConverter(), 90.0F, false};
        css::SimpleStyleableIntegerProperty ticks{TICKS, this, "ticks", 0};
        css::SimpleStyleableBooleanProperty rounded{ROUNDED, this, "rounded", false};
        css::SimpleStyleableFloatProperty start{START, this, "start", 90.0F};
        // And the rest of the kinds: a dashed track made by the factory, the unit after the value, the color of the track, the font of
        // the caption (read by FontConverter) and the number of steps the value is rounded to.
        css::StyleableBooleanProperty dashed = FACTORY.createStyleableBooleanProperty(this, "dashed", "-dial-dashed", [](Dial& d) { return &d.dashed; }, false);
        static inline const css::CssMetaData<Dial, std::string> UNIT{"-dial-unit", css::StyleConverter<>::getStringConverter(), "%", false};
        static inline const css::CssMetaData<Dial, Color> TRACK{"-dial-track-color", css::StyleConverter<>::getColorConverter(), Color::web("#e9ecef"), false};
        static inline const css::CssMetaData<Dial, text::Font> FONT{"-dial-font", css::converter::FontConverter::getInstance(), text::Font::getDefault(), false};
        static inline const css::CssMetaData<Dial, long long> STEPS{"-dial-steps", css::StyleConverter<>::getSizeConverter(), 100LL, false};
        css::SimpleStyleableStringProperty unit{UNIT, this, "unit", "%"};
        css::SimpleStyleableObjectProperty<Color> trackColor{TRACK, this, "trackColor", Color::web("#e9ecef")};
        css::SimpleStyleableObjectProperty<text::Font> font{FONT, this, "font", text::Font::getDefault()};
        css::SimpleStyleableLongProperty steps{STEPS, this, "steps", 100LL};

        explicit Dial(double value) : value_(value)
        {
            getStyleClass().add("dial");
            track_->setFill(Color::TRANSPARENT);
            track_->setStroke(Color::web("#e9ecef"));
            ring_->setFill(Color::TRANSPARENT);
            getChildren().addAll(track_, ring_, text_);
            watching_.emplace_back(color.subscribe([this] { requestLayout(); }));
            watching_.emplace_back(ringWidth.subscribe([this] { requestLayout(); }));
            watching_.emplace_back(caption.subscribe([this] { requestLayout(); }));
            watching_.emplace_back(captionSide.subscribe([this] { requestLayout(); }));
            watching_.emplace_back(gap.subscribe([this] { requestLayout(); }));
            watching_.emplace_back(ticks.subscribe([this] { requestLayout(); }));
            watching_.emplace_back(rounded.subscribe([this] { requestLayout(); }));
            watching_.emplace_back(start.subscribe([this] { requestLayout(); }));
            for (beans::Observable* more : std::initializer_list<beans::Observable*>{&dashed, &unit, &trackColor, &font, &steps})
                watching_.emplace_back(more->subscribe([this] { requestLayout(); }));
        }

    protected:
        double computePrefWidth(double) const override { return 120; }
        double computePrefHeight(double) const override { return 140; }
        void layoutChildren() override
        {
            const long long parts = std::max(1LL, steps.getValue());
            text_->setText(std::format("{} {}{}", caption.getValue(), static_cast<long long>(std::lround(value_ * static_cast<double>(parts))) * 100 / parts, unit.getValue()));
            text_->setFont(font.getValue());
            const double captionHeight = text_->getLayoutBounds().getHeight() + 4;
            const bool top = captionSide.getValue() == geometry::Side::TOP;
            const double size = std::min(getWidth(), getHeight() - captionHeight), radius = std::max(1.0, size / 2 - gap.getValue() - ringWidth.getValue() / 2);
            const double cx = getWidth() / 2, cy = (top ? captionHeight : 0) + size / 2;
            for (const auto& arc : {track_, ring_})
            {
                arc->setCenterX(cx);
                arc->setCenterY(cy);
                arc->setRadiusX(radius);
                arc->setRadiusY(radius);
                arc->setStrokeWidth(ringWidth.getValue());
            }
            track_->setStroke(trackColor.getValue());
            track_->getStrokeDashArray().setAll(dashed.getValue() ? std::vector<double>{6, 4} : std::vector<double>{});
            track_->setStartAngle(0);
            track_->setLength(360);
            ring_->setStartAngle(start.getValue());
            ring_->setLength(-360 * value_);
            ring_->setStroke(color.getValue());
            ring_->setStrokeLineCap(rounded.getValue() ? shape::StrokeLineCap::ROUND : shape::StrokeLineCap::BUTT);
            while (static_cast<int>(tickLines_.size()) < std::max(0, ticks.getValue()))
            {
                tickLines_.push_back(std::make_shared<shape::Line>());
                getChildren().add(tickLines_.back());
            }
            for (std::size_t i = 0; i < tickLines_.size(); ++i)
            {
                const bool shown = static_cast<int>(i) < ticks.getValue();
                tickLines_[i]->setVisible(shown);
                if (!shown)
                    continue;
                const double angle = 2 * std::numbers::pi * static_cast<double>(i) / std::max(1, ticks.getValue());
                const double inner = radius - ringWidth.getValue(), outer = radius + ringWidth.getValue();
                tickLines_[i]->setStartX(cx + inner * std::cos(angle));
                tickLines_[i]->setStartY(cy - inner * std::sin(angle));
                tickLines_[i]->setEndX(cx + outer * std::cos(angle));
                tickLines_[i]->setEndY(cy - outer * std::sin(angle));
                tickLines_[i]->setStroke(Color::web("#495057"));
            }
            text_->relocate(cx - text_->getLayoutBounds().getWidth() / 2, top ? 0 : size + 4);
        }

    private:
        double value_;
        std::shared_ptr<shape::Arc> track_ = std::make_shared<shape::Arc>(), ring_ = std::make_shared<shape::Arc>();
        std::shared_ptr<text::Text> text_ = std::make_shared<text::Text>();
        std::vector<std::shared_ptr<shape::Line>> tickLines_;
        std::vector<util::ScopedSubscription> watching_;
    };

    std::string originName(css::StyleOrigin origin)
    {
        switch (origin)
        {
        case css::StyleOrigin::USER_AGENT: return "USER_AGENT";
        case css::StyleOrigin::USER: return "USER (set by the program)";
        case css::StyleOrigin::AUTHOR: return "AUTHOR";
        case css::StyleOrigin::INLINE: return "INLINE";
        }
        return "";
    }
}

CNAUI_SAMPLE("javafx.css", "StyleablePropertyFactory",
             "A control of the program's own styled by CSS: four styleable properties made by a StyleablePropertyFactory, and four whose "
             "CssMetaData is written by hand with converters from StyleConverter: the gap (styled only while the dial is not fixed), the number "
             "of ticks, round ends and the angle where the ring starts. Edit the style sheet and put it to use, set a value in the program or "
             "inline, and see where each value came from (#thin also styles the unit, steps, track color, dashes and font); the meta data and the converters of javafx.css.converter are listed in the log.",
             [](samples::Context& context) -> NodePtr {
                 auto sheet = std::make_shared<control::TextArea>(".dial { -dial-color: #1c7ed6; -dial-width: 10; -dial-caption: 'disk'; }\n"
                                                                  ".dial.warm { -dial-color: #e8590c; -dial-caption-side: top; -dial-gap: 1em; -dial-ticks: 12; -dial-rounded: true; }\n"
                                                                  "#thin { -dial-width: 3; -dial-caption: 'thin'; -dial-start: 0; -dial-ticks: 4; -dial-steps: 4; -dial-unit: ' pct';\n"
                                                                  "        -dial-track-color: #ffe8cc; -dial-dashed: true; -dial-font: italic 11px serif; }\n");
                 sheet->setPrefRowCount(5);
                 auto plain = std::make_shared<Dial>(0.35), warm = std::make_shared<Dial>(0.7), thin = std::make_shared<Dial>(0.9);
                 warm->getStyleClass().add("warm");
                 thin->setId("thin");
                 auto dials = row({plain, warm, thin}, 30);
                 const auto apply = [sheet, dials] {
                     std::string text;
                     for (const unsigned char c : sheet->getText())
                         text += std::isalnum(c) ? std::string(1, static_cast<char>(c)) : std::format("%{:02X}", c);
                     dials->getStylesheets().setAll(std::vector<std::string>{"data:text/css," + text});
                 };
                 apply();
                 const auto describe = [&context](const char* name, const Dial& dial) {
                     const css::Styleable& styleable = dial; // what CSS sees of the dial: its styleable properties
                     // Seen through the abstract classes of JavaFX, as code that takes any styleable integer, float or long would.
                     const css::StyleableIntegerProperty& ticks = dial.ticks;
                     const css::StyleableFloatProperty& start = dial.start;
                     const css::StyleableLongProperty& steps = dial.steps;
                     context.log(std::format("{}: ticks {}, start {}, steps {} ({}), unit '{}', track {}, dashed {}, font {} {}", name, ticks.getValue(), start.getValue(), steps.getValue(),
                                             originName(steps.getStyleOrigin()), dial.unit.getValue(), dial.trackColor.getValue().toString(), dial.dashed.getValue(), dial.font.getValue().getFamily(),
                                             dial.font.getValue().getSize()));
                     context.log(std::format("{} has {} styleable properties; ticks {} ({}), rounded {}, start {}", name, styleable.styleableProperties().size(), dial.ticks.getValue(),
                                             originName(dial.ticks.getStyleOrigin()), dial.rounded.getValue(), dial.start.getValue()));
                     context.log(std::format("{}: color {} ({}), width {} ({}), caption '{}' ({}), gap {} ({})", name, dial.color.getValue().toString(), originName(dial.color.getStyleOrigin()),
                                             dial.ringWidth.getValue(), originName(dial.ringWidth.getStyleOrigin()), dial.caption.getValue(), originName(dial.caption.getStyleOrigin()),
                                             dial.gap.getValue(), originName(dial.gap.getStyleOrigin())));
                 };
                 auto use = button("put the sheet to use", [apply, plain, warm, thin, describe] {
                     apply();
                     plain->applyCss();
                     warm->applyCss();
                     thin->applyCss();
                     describe("plain", *plain);
                     describe("warm", *warm);
                     describe("thin", *thin);
                 });
                 auto set = button("the program sets the plain color", [plain, describe] {
                     plain->color.setValue(Color::SEAGREEN);
                     describe("plain", *plain);
                 });
                 auto inline_ = button("inline style on warm", [warm, describe] {
                     warm->setStyle("-dial-color: purple; -dial-width: 16;");
                     warm->applyCss();
                     describe("warm", *warm);
                 });
                 auto fix = button("fix the warm gap", [warm, describe] {
                     warm->fixed = !warm->fixed;
                     warm->gap.setValue(4);
                     warm->applyCss();
                     describe("warm", *warm);
                 });
                 auto meta = button("list the meta data and convert values", [&context] {
                     for (const auto* data : Dial::FACTORY.getCssMetaData())
                         context.log(std::format("CssMetaData {}{}", data->getProperty(), data->isInherits() ? " (inherits)" : ""));
                     context.log(std::format("CssMetaData {} written by hand, initial {}", Dial::GAP.getProperty(), Dial::GAP.getInitialValue()));
                     const css::Units units{20};
                     context.log(std::format("SizeConverter '2em' at 20px fonts: {}", css::converter::SizeConverter::getInstance().convert(css::CssParser::parseValue("2em"), units).value_or(-1)));
                     context.log("ColorConverter 'derive(red, 50%)': " + css::converter::ColorConverter::getInstance().convert(css::CssParser::parseValue("derive(red, 50%)"), units).value_or(Color::BLACK).toString());
                     context.log(std::format("BooleanConverter 'true': {}", css::converter::BooleanConverter::getInstance().convert(css::CssParser::parseValue("true"), units).value_or(false)));
                     context.log("StringConverter \"'quoted'\": " + css::converter::StringConverter::getInstance().convert(css::CssParser::parseValue("'quoted'"), units).value_or("?"));
                     const auto side = css::converter::EnumConverter<geometry::Side>::getInstance().convert(css::CssParser::parseValue("left"), units);
                     context.log(std::format("EnumConverter<Side> 'left': {}", side && *side == geometry::Side::LEFT ? "LEFT" : "?"));
                     context.log("DurationConverter '250ms': " + css::converter::DurationConverter::getInstance().convert(css::CssParser::parseValue("250ms"), units).value_or(util::Duration::ZERO).toString());
                     context.log("InsetsConverter '1 2 3 4': " + css::converter::InsetsConverter::getInstance().convert(css::CssParser::parseValue("1 2 3 4"), units).value_or(geometry::Insets()).toString());
                     context.log(std::format("PaintConverter 'linear-gradient(red, blue)': {}", css::converter::PaintConverter::getInstance().convert(css::CssParser::parseValue("linear-gradient(red, blue)"), units).has_value() ? "a gradient" : "none"));
                     context.log("CursorConverter 'hand': " + css::converter::CursorConverter::getInstance().convert(css::CssParser::parseValue("hand"), units).value_or(Cursor::DEFAULT).toString());
                     const auto shadow = css::converter::EffectConverter::getInstance().convert(css::CssParser::parseValue("dropshadow(gaussian, black, 4, 0, 1, 1)"), units);
                     context.log(std::format("EffectConverter 'dropshadow(...)': {}", shadow && *shadow ? "a drop shadow" : "none"));
                     context.log("URLConverter 'url(dial.png)': " + css::converter::URLConverter::getInstance().convert(css::CssParser::parseValue("url(dial.png)"), units).value_or("?"));
                 });
                 return std::make_shared<layout::VBox>(10, sheet, row({use, set, inline_, fix}), meta, dials);
             })
