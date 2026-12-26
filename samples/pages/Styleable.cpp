// SPDX-License-Identifier: MIT
// A control of a program's own whose look comes from CSS (javafx.css): styleable properties made by a StyleablePropertyFactory, a
// CssMetaData written by hand with a SimpleStyleableDoubleProperty, the origins of the values, and the converters of javafx.css.converter.
#include <format>

#include <CNAUI/css/CssParser.hpp>
#include <CNAUI/css/SimpleStyleableDoubleProperty.hpp>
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
        css::StyleableProperty<Color> color = FACTORY.createStyleableColorProperty(this, "color", "-dial-color", [](Dial& d) { return &d.color; }, Color::GRAY);
        css::StyleableProperty<double> ringWidth = FACTORY.createStyleableNumberProperty(this, "ringWidth", "-dial-width", [](Dial& d) { return &d.ringWidth; }, 8.0);
        css::StyleableProperty<std::string> caption = FACTORY.createStyleableStringProperty(this, "caption", "-dial-caption", [](Dial& d) { return &d.caption; }, "dial");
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
        }

    protected:
        double computePrefWidth(double) const override { return 120; }
        double computePrefHeight(double) const override { return 140; }
        void layoutChildren() override
        {
            text_->setText(caption.getValue());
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
            track_->setStartAngle(0);
            track_->setLength(360);
            ring_->setStartAngle(90);
            ring_->setLength(-360 * value_);
            ring_->setStroke(color.getValue());
            text_->relocate(cx - text_->getLayoutBounds().getWidth() / 2, top ? 0 : size + 4);
        }

    private:
        double value_;
        std::shared_ptr<shape::Arc> track_ = std::make_shared<shape::Arc>(), ring_ = std::make_shared<shape::Arc>();
        std::shared_ptr<text::Text> text_ = std::make_shared<text::Text>();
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
             "A control of the program's own styled by CSS: four styleable properties made by a StyleablePropertyFactory and one whose "
             "CssMetaData is written by hand (it may be styled only while the dial is not fixed). Edit the style sheet and put it to use, set a "
             "value in the program or inline, and see where each value came from; the meta data and the converters are listed in the log.",
             [](samples::Context& context) -> NodePtr {
                 auto sheet = std::make_shared<control::TextArea>(".dial { -dial-color: #1c7ed6; -dial-width: 10; -dial-caption: 'disk'; }\n"
                                                                  ".dial.warm { -dial-color: #e8590c; -dial-caption-side: top; -dial-gap: 1em; }\n"
                                                                  "#thin { -dial-width: 3; -dial-caption: 'thin'; }\n");
                 sheet->setPrefRowCount(4);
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
                 });
                 return std::make_shared<layout::VBox>(10, sheet, row({use, set, inline_, fix}), meta, dials);
             })
