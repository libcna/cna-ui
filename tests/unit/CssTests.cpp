// SPDX-License-Identifier: MIT
// What a style sheet does to nodes, with the values that JavaFX 21 gives for the same sheet and the same nodes
// (tools/javafx-probes/CssLab.java).
#include "UiFixture.hpp"

#include <filesystem>
#include <format>
#include <fstream>
#include <set>

#include "CNAUI/css/CssValue.hpp"
#include "CNAUI/collections/FXCollections.hpp"
#include "CNAUI/scene/control/Accordion.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/CheckBox.hpp"
#include "CNAUI/scene/control/ComboBox.hpp"
#include "CNAUI/scene/control/Hyperlink.hpp"
#include "CNAUI/scene/control/ListView.hpp"
#include "CNAUI/scene/control/ProgressBar.hpp"
#include "CNAUI/scene/control/ProgressIndicator.hpp"
#include "CNAUI/scene/control/RadioButton.hpp"
#include "CNAUI/scene/control/ScrollBar.hpp"
#include "CNAUI/scene/control/ScrollPane.hpp"
#include "CNAUI/scene/control/Separator.hpp"
#include "CNAUI/scene/control/Slider.hpp"
#include "CNAUI/scene/control/SplitPane.hpp"
#include "CNAUI/scene/control/TabPane.hpp"
#include "CNAUI/scene/control/TextField.hpp"
#include "CNAUI/scene/control/TitledPane.hpp"
#include "CNAUI/scene/control/ToggleButton.hpp"
#include "CNAUI/scene/control/TreeView.hpp"
#include "CNAUI/scene/layout/FlowPane.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/scene/text/Text.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;
using cnaui::geometry::Insets;
using cnaui::scene::paint::Color;

namespace
{
    std::string color(const paint::Paint& paint)
    {
        const Color* c = paint.asColor();
        if (c == nullptr)
            return "no color";
        std::string text = std::format("#{:02x}{:02x}{:02x}", std::lround(c->getRed() * 255), std::lround(c->getGreen() * 255), std::lround(c->getBlue() * 255));
        return c->getOpacity() < 1 ? text + std::format("/{:.2f}", c->getOpacity()) : text;
    }
    std::string bg(const Region& region) { return region.getBackground().getFills().empty() ? "none" : color(region.getBackground().getFills().front().getFill()); }
    std::string n(double value) { return std::format("{}", std::round(value * 100) / 100.0); }
    template <typename T>
    std::shared_ptr<T> styled(std::initializer_list<const char*> classes)
    {
        auto node = std::make_shared<T>();
        for (const char* name : classes)
            node->getStyleClass().add(name);
        return node;
    }
}

class Css : public cnaui::test::UiTest
{
};

TEST_F(Css, LikeJavaFX)
{
    const std::string css = ".root { -my-color: #102030; -fx-font-size: 20px; }"
                            ".box { -fx-background-color: red; -fx-padding: 1 2 3 4; }"
                            ".box.special { -fx-background-color: green; }"
                            "#one { -fx-background-color: blue; }"
                            ".outer .box { -fx-padding: 5; }"
                            ".outer > .box { -fx-padding: 6; }"
                            "Pane.box { -fx-padding: 7; }"
                            ".box:hover { -fx-background-color: yellow; }"
                            ".box:custom { -fx-background-color: -my-color; }"
                            ".later { -fx-background-color: #010101; }"
                            ".earlier { -fx-background-color: #020202; }"
                            ".label { -fx-text-fill: -my-color; }"
                            ".derived { -fx-background-color: derive(#808080, 50%); }"
                            ".ladder { -fx-background-color: ladder(#202020, white 49%, black 50%); }"
                            ".em { -fx-padding: 0.5em; -fx-font-size: 2em; }"
                            ".opacity { -fx-opacity: 0.25; -fx-rotate: 30; -fx-translate-x: 7; }"
                            ".rect { -fx-fill: lime; -fx-stroke: navy; -fx-stroke-width: 3; }"
                            ".important { -fx-background-color: purple !important; }"
                            ".inner-text { -fx-font-weight: bold; }"
                            ".parent-font { -fx-font-size: 30px; -fx-font-family: 'Monospaced'; }"
                            ".radius { -fx-background-radius: 4 8; -fx-background-insets: 1 2; -fx-border-color: red blue; -fx-border-width: 1 2 3 4; }"
                            ".filled { -fx-background-color: white, black; -fx-background-radius: 4 8, 2; -fx-background-insets: 1 2, 3; }"
                            ".size { -fx-pref-width: 123; -fx-min-height: 45; -fx-max-width: 200; }"
                            ".unknown-value { -fx-padding: none; -fx-background-color: notacolor; }"
                            ".a .b .c { -fx-padding: 8; }"
                            ".c { -fx-padding: 9; }"
                            "* { -fx-opacity: 1; }";
    auto plain = styled<Pane>({"box"}), special = styled<Pane>({"box", "special"}), one = styled<Pane>({"box", "special"}), inlined = styled<Pane>({"box"}), set = styled<Pane>({"box"});
    one->setId("one");
    inlined->setId("one");
    inlined->setStyle("-fx-background-color: #abcdef; -fx-padding: 11;");
    set->setPadding(Insets(13));
    set->setBackground(Background(BackgroundFill(Color::WHITE)));
    auto stack = styled<StackPane>({"box"});
    auto inOuter = styled<Pane>({"box"}), deep = styled<Pane>({"box"});
    auto outer = std::make_shared<VBox>(inOuter, std::make_shared<VBox>(deep));
    outer->getStyleClass().add("outer");
    auto custom = styled<Pane>({"box"});
    custom->pseudoClassStateChanged(cnaui::css::PseudoClass::getPseudoClass("custom"), true);
    auto order1 = styled<Pane>({"later", "earlier"}), order2 = styled<Pane>({"earlier", "later"});
    auto label = std::make_shared<Label>("text");
    auto derived = styled<Pane>({"derived"}), ladder = styled<Pane>({"ladder"});
    auto em = std::make_shared<Label>("em");
    em->getStyleClass().add("em");
    auto opacity = styled<Pane>({"opacity"});
    auto rect = std::make_shared<shape::Rectangle>(10, 10);
    rect->getStyleClass().add("rect");
    auto important = styled<Pane>({"important"});
    important->setStyle("-fx-background-color: orange;");
    auto text = std::make_shared<text::Text>("t");
    text->getStyleClass().add("inner-text");
    auto child = std::make_shared<Label>("child");
    auto fontParent = std::make_shared<VBox>(child, text);
    fontParent->getStyleClass().add("parent-font");
    auto radius = styled<Pane>({"radius"}), filled = styled<Pane>({"filled"}), size = styled<Pane>({"size"}), unknown = styled<Pane>({"unknown-value"}), c = styled<Pane>({"c"});
    auto b = std::make_shared<VBox>(c);
    b->getStyleClass().add("b");
    auto a = std::make_shared<VBox>(b);
    a->getStyleClass().add("a");
    auto root = std::make_shared<VBox>(plain, special, one, inlined, set, stack, outer, custom, order1, order2, label, derived, ladder, em, opacity, rect, important, fontParent, radius, size, unknown, a, filled);
    show(root, 300, 600);
    scene->getStylesheets().add("data:text/css," + css);
    frame();
    const auto padding = [](const Region& region) {
        const Insets p = region.getPadding();
        return n(p.getTop()) + "," + n(p.getRight()) + "," + n(p.getBottom()) + "," + n(p.getLeft());
    };

    EXPECT_EQ(bg(*plain) + " padding " + padding(*plain), "#ff0000 padding 7,7,7,7"); // Pane.box is more than .box
    EXPECT_EQ(bg(*special), "#008000");
    EXPECT_EQ(bg(*one), "#0000ff");
    EXPECT_EQ(bg(*inlined) + " padding " + n(inlined->getPadding().getTop()), "#abcdef padding 11");
    EXPECT_EQ(bg(*set) + " padding " + n(set->getPadding().getTop()), "#ff0000 padding 7"); // a sheet of the scene wins over what the program set
    EXPECT_EQ(n(stack->getPadding().getTop()), "1");
    EXPECT_EQ(n(inOuter->getPadding().getTop()), "6");
    EXPECT_EQ(n(deep->getPadding().getTop()), "5");
    EXPECT_EQ(bg(*custom), "#102030");
    EXPECT_EQ(bg(*order1) + " " + bg(*order2), "#020202 #020202"); // the later rule, in whatever order the classes are
    EXPECT_EQ(color(label->getTextFill()) + " font " + n(label->getFont().getSize()), "#102030 font 20");
    EXPECT_EQ(bg(*derived), "#b9b9b9");
    EXPECT_EQ(bg(*ladder), "#ffffff");
    EXPECT_EQ("padding " + n(em->getPadding().getTop()) + " font " + n(em->getFont().getSize()), "padding 20 font 40"); // an em is the node's own font
    EXPECT_EQ(n(opacity->getOpacity()) + " rotate " + n(opacity->getRotate()) + " translate " + n(opacity->getTranslateX()), "0.25 rotate 30 translate 7");
    EXPECT_EQ(color(rect->getFill()) + " " + color(rect->getStroke()) + " " + n(rect->getStrokeWidth()), "#00ff00 #000080 3");
    EXPECT_EQ(bg(*important), "#800080"); // !important wins over the style of the node
    EXPECT_EQ("label " + n(child->getFont().getSize()) + ", text " + n(text->getFont().getSize()) + " " + text->getFont().getStyle(), "label 30, text 30 Bold");
    EXPECT_TRUE(radius->getBackground().getFills().empty()); // a radius alone makes no background
    ASSERT_FALSE(radius->getBorder().getStrokes().empty());
    const auto& stroke = radius->getBorder().getStrokes().front();
    EXPECT_EQ(color(stroke.getTopStroke()) + "," + color(stroke.getRightStroke()) + "," + color(stroke.getBottomStroke()) + " widths " + n(stroke.getWidths().getTop()) + "," + n(stroke.getWidths().getLeft()) + " insets " +
                  n(radius->getInsets().getTop()) + "," + n(radius->getInsets().getLeft()),
              "#ff0000,#0000ff,#ff0000 widths 1,4 insets 1,4");
    ASSERT_EQ(filled->getBackground().getFills().size(), 2U);
    const auto& first = filled->getBackground().getFills()[0];
    const auto& second = filled->getBackground().getFills()[1];
    EXPECT_EQ(bg(*filled) + " radius " + n(first.getRadii().getTopLeftHorizontalRadius()) + "," + n(first.getRadii().getTopRightHorizontalRadius()) + " insets " + n(first.getInsets().getTop()) + "," +
                  n(first.getInsets().getRight()) + "; second " + color(second.getFill()) + " radius " + n(second.getRadii().getTopLeftHorizontalRadius()) + " insets " + n(second.getInsets().getTop()),
              "#ffffff radius 4,8 insets 1,2; second #000000 radius 2 insets 3");
    EXPECT_EQ(n(size->getPrefWidth()) + " " + n(size->getMinHeight()) + " " + n(size->getMaxWidth()), "123 45 200");
    EXPECT_EQ(bg(*unknown) + " padding " + n(unknown->getPadding().getTop()), "none padding 0");
    EXPECT_EQ(n(c->getPadding().getTop()), "8");

    plain->getStyleClass().add("special");
    plain->applyCss();
    EXPECT_EQ(bg(*plain), "#008000");
    inlined->setStyle("");
    inlined->applyCss();
    EXPECT_EQ(bg(*inlined) + " padding " + n(inlined->getPadding().getTop()), "#0000ff padding 7");
    set->setBackground(Background());
    set->applyCss();
    EXPECT_EQ(bg(*set), "#ff0000");
    root->setStyle("-my-color: #ff0000;");
    root->applyCss();
    EXPECT_EQ(color(label->getTextFill()) + " and " + bg(*custom), "#ff0000 and #ff0000");
}

// derive() for greys in steps of 5 % and for some colors: every number was measured in JavaFX 21 (DeriveLab2.java).
TEST_F(Css, DeriveLikeJavaFX)
{
    struct Case
    {
        const char* color;
        double lighter50[3], lighter10[3], darker50[3];
    };
    const Case cases[] = {
        {"rgb(0,0,0)", {0.3000, 0.3000, 0.3000}, {0.0600, 0.0600, 0.0600}, {0.0000, 0.0000, 0.0000}},
        {"rgb(13,13,13)", {0.3357, 0.3357, 0.3357}, {0.1079, 0.1079, 0.1079}, {0.0357, 0.0357, 0.0357}},
        {"rgb(38,38,38)", {0.4043, 0.4043, 0.4043}, {0.2001, 0.2001, 0.2001}, {0.1043, 0.1043, 0.1043}},
        {"rgb(51,51,51)", {0.4400, 0.4400, 0.4400}, {0.2480, 0.2480, 0.2480}, {0.1000, 0.1000, 0.1000}},
        {"rgb(64,64,64)", {0.4757, 0.4757, 0.4757}, {0.2959, 0.2959, 0.2959}, {0.1255, 0.1255, 0.1255}},
        {"rgb(77,77,77)", {0.5463, 0.5463, 0.5463}, {0.3508, 0.3508, 0.3508}, {0.1510, 0.1510, 0.1510}},
        {"rgb(89,89,89)", {0.5769, 0.5769, 0.5769}, {0.3946, 0.3946, 0.3946}, {0.1745, 0.1745, 0.1745}},
        {"rgb(102,102,102)", {0.6400, 0.6400, 0.6400}, {0.4480, 0.4480, 0.4480}, {0.2000, 0.2000, 0.2000}},
        {"rgb(115,115,115)", {0.6706, 0.6706, 0.6706}, {0.4949, 0.4949, 0.4949}, {0.2255, 0.2255, 0.2255}},
        {"rgb(128,128,128)", {0.7261, 0.7261, 0.7261}, {0.5468, 0.5468, 0.5468}, {0.2510, 0.2510, 0.2510}},
        {"rgb(140,140,140)", {0.7520, 0.7520, 0.7520}, {0.5896, 0.5896, 0.5896}, {0.2745, 0.2745, 0.2745}},
        {"rgb(153,153,153)", {0.8000, 0.8000, 0.8000}, {0.6400, 0.6400, 0.6400}, {0.3000, 0.3000, 0.3000}},
        {"rgb(204,204,204)", {0.9000, 0.9000, 0.9000}, {0.8200, 0.8200, 0.8200}, {0.4000, 0.4000, 0.4000}},
        {"rgb(217,217,217)", {0.9702, 0.9702, 0.9702}, {0.8748, 0.8748, 0.8748}, {0.4255, 0.4255, 0.4255}},
        {"rgb(242,242,242)", {0.9898, 0.9898, 0.9898}, {0.9572, 0.9572, 0.9572}, {0.4745, 0.4745, 0.4745}},
        {"rgb(255,255,255)", {1.0000, 1.0000, 1.0000}, {1.0000, 1.0000, 1.0000}, {0.5000, 0.5000, 0.5000}},
        {"#0000ff", {0.3000, 0.3000, 1.0000}, {0.0600, 0.0600, 1.0000}, {0.0000, 0.0000, 0.7000}},
        {"#00ff00", {0.4500, 1.0000, 0.4500}, {0.0900, 1.0000, 0.0900}, {0.0000, 0.5000, 0.0000}},
        {"#ffff00", {1.0000, 1.0000, 0.8000}, {1.0000, 1.0000, 0.1600}, {0.5000, 0.5000, 0.0000}},
        {"#000080", {0.1954, 0.1954, 0.6514}, {0.0319, 0.0319, 0.5318}, {0.0000, 0.0000, 0.3514}},
        {"#804000", {0.6514, 0.4234, 0.1954}, {0.5318, 0.2819, 0.0319}, {0.2510, 0.1255, 0.0000}},
        {"#408080", {0.4908, 0.7012, 0.7012}, {0.2926, 0.5418, 0.5418}, {0.1255, 0.2510, 0.2510}},
        {"#202060", {0.3005, 0.3005, 0.5635}, {0.1545, 0.1545, 0.4139}, {0.0878, 0.0878, 0.2635}},
        {"#e0e0ff", {0.9757, 0.9757, 1.0000}, {0.8979, 0.8979, 1.0000}, {0.4392, 0.4392, 0.5000}},
        {"#ff8080", {1.0000, 0.7510, 0.7510}, {1.0000, 0.5518, 0.5518}, {0.5000, 0.2510, 0.2510}},
        {"#102030", {0.2303, 0.3344, 0.4318}, {0.0885, 0.1652, 0.2369}, {0.0439, 0.0893, 0.1318}},
        {"#f0f8ff", {0.9882, 0.9945, 1.0000}, {0.9506, 0.9769, 1.0000}, {0.4706, 0.4863, 0.5000}},
    };
    auto root = std::make_shared<VBox>();
    std::vector<std::shared_ptr<Pane>> panes;
    for (const Case& each : cases)
        for (const char* percent : {"50%", "10%", "-50%"})
        {
            auto pane = std::make_shared<Pane>();
            pane->setStyle(std::string("-fx-background-color: derive(") + each.color + ", " + percent + ");");
            panes.push_back(pane);
            root->getChildren().add(pane);
        }
    show(root, 100, 100);
    frame();
    std::size_t at = 0;
    for (const Case& each : cases)
        for (const auto* expected : {each.lighter50, each.lighter10, each.darker50})
        {
            const auto& fills = panes[at++]->getBackground().getFills();
            ASSERT_FALSE(fills.empty()) << each.color;
            const Color* c = fills.front().getFill().asColor();
            ASSERT_NE(c, nullptr) << each.color;
            // Four thousandths: JavaFX keeps the hue less exactly, which shows in the middle channel of #102030. A wrong
            // band would be off by two hundredths and more.
            EXPECT_NEAR(c->getRed(), expected[0], 0.004) << each.color << " " << at;
            EXPECT_NEAR(c->getGreen(), expected[1], 0.004) << each.color << " " << at;
            EXPECT_NEAR(c->getBlue(), expected[2], 0.004) << each.color << " " << at;
        }
}

// --- Styleable properties of a program's own class -------------------------------------------------------------------
// With the names of JavaFX: a factory, meta data, SimpleStyleableDoubleProperty. The expected values are what
// JavaFX 21 prints for the same class and the same style sheets (tools/javafx-probes/CssFactoryLab.java). Where
// JavaFX has null for a value CNAUI has the default value of the type, and where it has no origin, USER_AGENT.

#include "CNAUI/beans/property/Properties.hpp"
#include "CNAUI/css/SimpleStyleableDoubleProperty.hpp"
#include "CNAUI/css/StyleablePropertyFactory.hpp"
#include "CNAUI/scene/effect/Effects.hpp"

namespace
{
    using cnaui::css::StyleOrigin;
    using cnaui::css::StyleableProperty;
    using cnaui::util::Duration;

    class Gauge : public Region
    {
    public:
        using Effect = std::shared_ptr<cnaui::scene::effect::Effect>;
        static inline cnaui::css::StyleablePropertyFactory<Gauge> FACTORY;
        StyleableProperty<bool> flag = FACTORY.createStyleableBooleanProperty(this, "flag", "-g-flag", [](Gauge& g) { return &g.flag; });
        StyleableProperty<Color> color = FACTORY.createStyleableColorProperty(this, "color", "-g-color", [](Gauge& g) { return &g.color; });
        StyleableProperty<Duration> time = FACTORY.createStyleableDurationProperty(this, "time", "-g-time", [](Gauge& g) { return &g.time; });
        StyleableProperty<Effect> glow = FACTORY.createStyleableEffectProperty(this, "glow", "-g-effect", [](Gauge& g) { return &g.glow; });
        StyleableProperty<cnaui::geometry::Pos> pos = FACTORY.createStyleableEnumProperty<cnaui::geometry::Pos>(this, "pos", "-g-pos", [](Gauge& g) { return &g.pos; });
        StyleableProperty<text::Font> font = FACTORY.createStyleableFontProperty(this, "labelFont", "-g-font", [](Gauge& g) { return &g.font; });
        StyleableProperty<Insets> insets = FACTORY.createStyleableInsetsProperty(this, "insets", "-g-insets", [](Gauge& g) { return &g.insets; });
        StyleableProperty<paint::Paint> paint = FACTORY.createStyleablePaintProperty(this, "paint", "-g-paint", [](Gauge& g) { return &g.paint; });
        StyleableProperty<double> size = FACTORY.createStyleableNumberProperty(this, "size", "-g-size", [](Gauge& g) { return &g.size; });
        StyleableProperty<std::string> text = FACTORY.createStyleableStringProperty(this, "text", "-g-text", [](Gauge& g) { return &g.text; });
        StyleableProperty<std::string> url = FACTORY.createStyleableUrlProperty(this, "url", "-g-url", [](Gauge& g) { return &g.url; });
        StyleableProperty<double> width = FACTORY.createStyleableNumberProperty(this, "barWidth", "-g-width", [](Gauge& g) { return &g.width; }, 7.5, true);

        /// Meta data written by hand, as a subclass with the two functions of JavaFX.
        struct GapMetaData final : cnaui::css::CssMetaData<Gauge, double>
        {
            GapMetaData() : CssMetaData("-g-gap", cnaui::css::converter::SizeConverter::getInstance(), 3.0) {}
            [[nodiscard]] bool isSettable(const Gauge& g) const override { return g.gapSettable; }
            [[nodiscard]] StyleableProperty<double>* getStyleableProperty(Gauge& g) const override { return &g.gap; }
        };
        static inline const GapMetaData GAP;
        bool gapSettable = true;
        int invalidations = 0;
        cnaui::css::SimpleStyleableDoubleProperty gap{GAP, this, "gap", 3.0, [this] { ++invalidations; }};
        /// Made from the meta data that the factory already has.
        StyleableProperty<double> second = FACTORY.createStyleableNumberProperty(this, "second", "-g-size");
    };

    std::string origin(StyleOrigin value)
    {
        return value == StyleOrigin::USER_AGENT ? "null" : value == StyleOrigin::USER ? "USER" : value == StyleOrigin::AUTHOR ? "AUTHOR" : "INLINE";
    }
}

TEST_F(Css, StyleablePropertiesOfAProgramLikeJavaFX)
{
    auto g = std::make_shared<Gauge>();
    auto child = std::make_shared<Gauge>();
    auto inner = std::make_shared<StackPane>(child);
    inner->setId("inner");
    auto root = std::make_shared<StackPane>(g, inner);
    show(root, 200, 100);
    g->getStyleClass().add("gauge");
    child->getStyleClass().add("gauge");

    // The defaults of the factory.
    const auto& all = Gauge::FACTORY.getCssMetaData();
    ASSERT_EQ(all.size(), 12U);
    std::string names;
    for (const auto* meta : all)
        names += meta->getProperty() + (meta->isInherits() ? "(inherits) " : " ");
    EXPECT_EQ(names, "-g-flag -g-color -g-time -g-effect -g-pos -g-font(inherits) -g-insets -g-paint -g-size -g-text -g-url -g-width(inherits) ");
    EXPECT_THROW((void)Gauge::FACTORY.createColorCssMetaData("-g-flag", nullptr), std::bad_cast);               // ClassCastException
    const auto& again = Gauge::FACTORY.createBooleanCssMetaData("-g-flag", [](Gauge& s) { return &s.flag; }, true); // the first one stays
    EXPECT_EQ(&again, g->flag.getCssMetaData());
    EXPECT_FALSE(again.getInitialValue());
    EXPECT_THROW((void)Gauge::FACTORY.createStyleableBooleanProperty(g.get(), "x", "-g-never-made"), std::out_of_range); // NoSuchElementException
    EXPECT_THROW((void)Gauge::FACTORY.createBooleanCssMetaData("", nullptr), std::invalid_argument);                  // IllegalArgumentException
    EXPECT_EQ(g->gap.getCssMetaData(), &Gauge::GAP);
    EXPECT_EQ(g->gap.getBean(), static_cast<const void*>(g.get()));
    EXPECT_EQ(g->gap.getName(), "gap");
    EXPECT_TRUE(again.isSettable(*g));
    EXPECT_EQ(again.getStyleableProperty(*g), &g->flag);

    const auto state = [](const Gauge& gauge) {
        const auto line = [](const char* name, const std::string& value, StyleOrigin from) { return std::string(name) + " = " + value + " origin " + origin(from) + "\n"; };
        const auto number = [](double v) { return std::format("{:.1f}", v); };
        const auto& f = gauge.font.getValue();
        const auto& i = gauge.insets.getValue();
        const auto& p = gauge.paint.getValue();
        return line("flag", gauge.flag.getValue() ? "true" : "false", gauge.flag.getStyleOrigin()) + line("color", color(gauge.color.getValue()), gauge.color.getStyleOrigin()) +
               line("time", gauge.time.getValue().isUnknown() ? "UNKNOWN" : number(gauge.time.getValue().toMillis()) + " ms", gauge.time.getStyleOrigin()) +
               line("effect", !gauge.glow.getValue() ? "null" : std::dynamic_pointer_cast<effect::DropShadow>(gauge.glow.getValue()) ? "DropShadow" : "other", gauge.glow.getStyleOrigin()) +
               line("pos", gauge.pos.getValue() == cnaui::geometry::Pos::BOTTOM_RIGHT ? "BOTTOM_RIGHT" : gauge.pos.getValue() == cnaui::geometry::Pos() ? "null" : "other", gauge.pos.getStyleOrigin()) +
               line("font", f.getFamily() + " " + f.getStyle() + " " + number(f.getSize()), gauge.font.getStyleOrigin()) +
               line("insets", number(i.getTop()) + "," + number(i.getRight()) + "," + number(i.getBottom()) + "," + number(i.getLeft()), gauge.insets.getStyleOrigin()) +
               line("paint", p.asLinearGradient() != nullptr ? "LinearGradient " + std::to_string(p.asLinearGradient()->getStops().size()) + " stops" : color(p), gauge.paint.getStyleOrigin()) +
               line("size", number(gauge.size.getValue()), gauge.size.getStyleOrigin()) + line("text", gauge.text.getValue().empty() ? "null" : gauge.text.getValue(), gauge.text.getStyleOrigin()) +
               line("url", gauge.url.getValue().empty() ? "null" : gauge.url.getValue(), gauge.url.getStyleOrigin()) + line("width", number(gauge.width.getValue()), gauge.width.getStyleOrigin()) +
               line("gap", number(gauge.gap.getValue()), gauge.gap.getStyleOrigin());
    };
    const std::string family = text::Font::getDefault().getFamily();
    const std::string initial = "flag = false origin null\ncolor = #000000 origin null\ntime = UNKNOWN origin null\neffect = null origin null\npos = null origin null\n"
                                "font = " + family + " Regular 13.0 origin null\ninsets = 0.0,0.0,0.0,0.0 origin null\npaint = #000000 origin null\nsize = 0.0 origin null\n"
                                "text = null origin null\nurl = null origin null\nwidth = 7.5 origin null\ngap = 3.0 origin null\n";
    EXPECT_EQ(state(*g), initial);

    root->getStylesheets().add("data:text/css,.gauge { -g-flag: true; -g-color: #336699; -g-time: 250ms; -g-effect: dropshadow(gaussian, red, 4, 0, 1, 1); -g-pos: bottom-right;"
                               " -g-font: bold 20px 'DejaVu Sans'; -g-insets: 1 2 3 4; -g-paint: linear-gradient(to right, red, blue); -g-size: 2em; -g-text: 'hello';"
                               " -g-gap: 11; }\n.gauge { -g-url: url('picture.png'); }\n#inner { -g-width: 40; }");
    root->applyCss();
    EXPECT_EQ(state(*g), "flag = true origin AUTHOR\ncolor = #336699 origin AUTHOR\ntime = 250.0 ms origin AUTHOR\neffect = DropShadow origin AUTHOR\npos = BOTTOM_RIGHT origin AUTHOR\n"
                         "font = DejaVu Sans Bold 20.0 origin AUTHOR\ninsets = 1.0,2.0,3.0,4.0 origin AUTHOR\npaint = LinearGradient 2 stops origin AUTHOR\nsize = 26.0 origin AUTHOR\n"
                         "text = hello origin AUTHOR\nurl = picture.png origin AUTHOR\nwidth = 7.5 origin null\ngap = 11.0 origin AUTHOR\n"); // JavaFX: url = file:/.../picture.png
    EXPECT_EQ(child->width.getValue(), 40); // inherits from #inner
    EXPECT_EQ(child->width.getStyleOrigin(), StyleOrigin::AUTHOR);
    EXPECT_EQ(g->invalidations, 1);
    EXPECT_EQ(g->second.getValue(), 26); // the same meta data, another property

    // What the program sets gives way to an author's style sheet, and returns when the sheet is gone.
    g->size.setValue(5);
    g->gap.setValue(20);
    EXPECT_EQ(g->gap.getStyleOrigin(), StyleOrigin::USER);
    g->setStyle("-g-text: 'inline';");
    root->applyCss();
    EXPECT_EQ(std::format("size {:.1f} origin {}, gap {:.1f} origin {}, text {} origin {}", g->size.getValue(), origin(g->size.getStyleOrigin()), g->gap.getValue(),
                          origin(g->gap.getStyleOrigin()), g->text.getValue(), origin(g->text.getStyleOrigin())),
              "size 26.0 origin AUTHOR, gap 11.0 origin AUTHOR, text inline origin INLINE");
    g->gap.applyStyle(StyleOrigin::AUTHOR, 30);
    EXPECT_EQ(g->gap.getValue(), 30);
    EXPECT_EQ(g->gap.getStyleOrigin(), StyleOrigin::AUTHOR);

    // Meta data that say "not settable" keep the style sheets away.
    g->gapSettable = false;
    g->gap.applyStyle(StyleOrigin::USER_AGENT, 3);
    root->getStylesheets().clear();
    root->applyCss();
    EXPECT_EQ(state(*g), "flag = false origin null\ncolor = #000000 origin null\ntime = UNKNOWN origin null\neffect = null origin null\npos = null origin null\n"
                         "font = " + family + " Regular 13.0 origin null\ninsets = 0.0,0.0,0.0,0.0 origin null\npaint = #000000 origin null\nsize = 5.0 origin USER\n"
                         "text = inline origin INLINE\nurl = null origin null\nwidth = 7.5 origin null\ngap = 3.0 origin null\n");
    root->getStylesheets().add("data:text/css,.gauge { -g-gap: 12; -g-size: 9; }");
    root->applyCss();
    EXPECT_EQ(g->gap.getValue(), 3); // still not settable
    g->gapSettable = true;
    root->getStylesheets().setAll("data:text/css,.gauge { -g-gap: 12; -g-size: 9;  }");
    root->applyCss();
    EXPECT_EQ(std::format("gap {:.1f} origin {}, size {:.1f} origin {}", g->gap.getValue(), origin(g->gap.getStyleOrigin()), g->size.getValue(), origin(g->size.getStyleOrigin())),
              "gap 12.0 origin AUTHOR, size 9.0 origin AUTHOR");

    // A bound property is the program's; unbound, the style sheet has it again, and without one the value stays.
    cnaui::beans::property::DoubleProperty source(77.0);
    g->gap.bind(source);
    root->applyCss();
    EXPECT_EQ(std::format("gap {:.1f} origin {}", g->gap.getValue(), origin(g->gap.getStyleOrigin())), "gap 77.0 origin USER");
    g->gap.unbind();
    root->getStylesheets().setAll("data:text/css,.gauge { -g-gap: 13; }");
    root->applyCss();
    EXPECT_EQ(std::format("gap {:.1f} origin {}", g->gap.getValue(), origin(g->gap.getStyleOrigin())), "gap 13.0 origin AUTHOR");
    g->gap.bind(source);
    root->applyCss();
    g->gap.unbind();
    root->getStylesheets().clear();
    root->applyCss();
    EXPECT_EQ(std::format("gap {:.1f} origin {}", g->gap.getValue(), origin(g->gap.getStyleOrigin())), "gap 77.0 origin USER");

    // The converters by the names of JavaFX's StyleConverter.
    EXPECT_EQ(&cnaui::css::StyleConverter<>::getSizeConverter(), &cnaui::css::converter::SizeConverter::getInstance());
    EXPECT_EQ(&cnaui::css::StyleConverter<>::getEnumConverter<cnaui::geometry::Pos>(), &cnaui::css::converter::EnumConverter<cnaui::geometry::Pos>::getInstance());
    const cnaui::css::Units units{10};
    cnaui::css::CssValue em;
    em.kind = cnaui::css::CssValue::Kind::Number;
    em.number = 1.5;
    em.text = "em";
    EXPECT_EQ(cnaui::css::StyleConverter<>::getSizeConverter().convert(em, units), 15.0);
    EXPECT_FALSE(cnaui::css::StyleConverter<>::getBooleanConverter().convert(em, units).has_value());
}

// JavaFX 21, tools/javafx-probes/CssUrlLab.java (cssurl-fx.txt): a relative url() of a style sheet names a file next to
// the sheet. Different: an address with a leading '/' is a path of the file system here, in JavaFX the root of the
// class path; and an image is named by its path, where JavaFX writes a file: URL.
TEST_F(Css, RelativeUrlsOfStyleSheetsLikeJavaFX)
{
    const auto parsed = cnaui::css::CssParser().parse("/app/css/a.css", ".a { -fx-background-image: url(\"../img/a.png\"), url(http://h/b.png); -fx-border-image-source: url(/abs.png); -fx-x: url(c.png) }");
    std::string urls;
    for (const auto& declaration : parsed->getRules().at(0).getDeclarations())
        urls += declaration.getParsedValue().toString() + "; ";
    EXPECT_EQ(urls, "url(/app/img/a.png), url(http://h/b.png); url(/abs.png); url(/app/css/c.png); ");

    const auto dir = std::filesystem::path(::testing::TempDir()) / "cnaui-css-urls";
    std::filesystem::create_directories(dir / "sheets");
    {
        std::ofstream sheet(dir / "sheets" / "a.css");
        sheet << ".one { -fx-background-image: url(\"../img/a.png\"); }\n"
                 ".two { -fx-border-image-source: url(img2/b.png); -fx-border-image-width: 1; -fx-border-image-slice: 1; }\n";
    }
    const auto one = std::make_shared<Region>(), two = std::make_shared<Region>(), four = std::make_shared<Region>();
    one->getStyleClass().add("one");
    two->getStyleClass().add("two");
    four->setStyle("-fx-background-image: url(\"c.png\");");
    const auto root = std::make_shared<Pane>(one, two, four);
    const auto sheetScene = std::make_shared<Scene>(root, 100, 100);
    sheetScene->getStylesheets().add((dir / "sheets" / "a.css").string());
    root->applyCss();
    const std::string base = dir.generic_string() + "/";
    const auto named = [&base](const std::string& url) { return url.starts_with(base) ? "<dir>/" + url.substr(base.size()) : url; };
    std::string log = "background of .one: " + (one->getBackground().getImages().empty() ? "none" : named(one->getBackground().getImages().at(0).getImage()->getUrl())) + "\n";
    log += "border image of .two: " + (two->getBorder().getImages().empty() ? "none" : named(two->getBorder().getImages().at(0).getImage()->getUrl())) + "\n";
    std::filesystem::remove_all(dir);
    const std::string javafx = R"fx(background of .one: <dir>/img/a.png
border image of .two: <dir>/sheets/img2/b.png
background of .three: none
background of the inline style: none
)fx";
    EXPECT_EQ(log, javafx.substr(0, javafx.find("background of .three")));
}

// JavaFX 21, tools/javafx-probes/GradientStopLab.java (gradientstop-fx.txt): the stops of a gradient in a style sheet. A
// percentage or a number up to 1 is a share of the way; the first stop at the end of the way ends the stops, or else the
// first stop with a length (a larger number, or a number with a unit); other stops with a length are left out; a stop
// before its predecessor moves up to it. Paint.valueOf() refuses all of these but percentages.
TEST_F(Css, StopsOfGradientsLikeJavaFX)
{
    const std::vector<std::string> styles = {
        "linear-gradient(to bottom, black 60, #141414 60.1%, black 100%)",
        "linear-gradient(to bottom, red 60, blue 100%)",
        "linear-gradient(to bottom, red 60px, blue 100%)",
        "linear-gradient(to bottom, red 0.5, blue)",
        "linear-gradient(to bottom, red, blue 50, lime)",
        "linear-gradient(to bottom, red 1em, blue)",
        "linear-gradient(from 0px 0px to 0px 100px, red 30, blue 100%)",
        "linear-gradient(to bottom, red 20%, blue 10%)",
        "radial-gradient(radius 50%, red 30, blue)",
        "linear-gradient(to bottom, red 1, blue)",
        "linear-gradient(to bottom, red 0, blue 1)",
        "linear-gradient(to bottom, red 1.5, blue)",
        "linear-gradient(to bottom, red -0.2, blue)",
        "linear-gradient(to bottom, red 150%, blue)",
        "linear-gradient(to bottom, red -20%, blue)",
        "linear-gradient(to bottom, red, blue, lime)",
        "linear-gradient(to bottom, red 60)",
        "linear-gradient(to bottom, red 60, blue 70)",
        "linear-gradient(to bottom, red, blue 30%, lime, yellow 90%)",
        "linear-gradient(to bottom, red 2, blue 3, lime 100%)",
        "linear-gradient(to bottom, red 2, blue 0.5)",
        "linear-gradient(to bottom, red 0.2, blue 2, lime 0.8)",
        "linear-gradient(to bottom, red 0.2, blue 2)",
        "linear-gradient(to bottom, red 0.2, blue 2, lime 3)",
        "linear-gradient(to bottom, red 2, blue)",
        "linear-gradient(to bottom, red, blue 2)",
        "linear-gradient(to bottom, red 0.5, blue 0.3)",
        "linear-gradient(to bottom, red 50%, blue 0.3)",
        "linear-gradient(to bottom, red 0.5, blue 1.2, lime 1.1)",
        "linear-gradient(to bottom, red 0.3, blue 0.3, lime 0.3, yellow)",
        "linear-gradient(to bottom, red 1, blue 1, lime 1)",
        "linear-gradient(to bottom, red 0, blue 0, lime)",
        "linear-gradient(to bottom, red, green, blue, white)",
        "linear-gradient(to bottom, red 10%, green, blue, white 70%)",
        "linear-gradient(to bottom, red 0.1, green, blue, white 0.7)",
        "linear-gradient(to bottom, red 15%, green, blue, yellow, white 85%)",
    };
    auto box = std::make_shared<VBox>();
    for (const auto& style : styles)
    {
        auto region = std::make_shared<Region>();
        region->setPrefSize(100, 200);
        region->setStyle("-fx-background-color: " + style + ";");
        box->getChildren().add(region);
    }
    show(box, 200, 600);
    std::string shown;
    for (std::size_t i = 0; i < styles.size(); ++i)
    {
        const auto& region = static_cast<const Region&>(*box->getChildren().get(static_cast<int>(i)));
        const auto& fills = region.getBackground().getFills();
        std::string parsed;
        try
        {
            parsed = cnaui::scene::paint::Paint::valueOf(styles[i]).toString();
        }
        catch (const std::invalid_argument&)
        {
            parsed = "IllegalArgumentException";
        }
        shown += styles[i] + "\n    -> " + (fills.empty() ? "no background" : fills.front().getFill().toString()) + "\n    valueOf " + parsed + "\n";
    }
    // gradientstop-fx.txt but for one line: Paint.valueOf() of JavaFX measures a length against a gradient in pixels
    // (30 of 100 pixels: 30%); CNAUI refuses it, as it does in a gradient of shares (differences.md).
    std::string expected = R"(linear-gradient(to bottom, black 60, #141414 60.1%, black 100%)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0x141414ff 0.0%, 0x141414ff 60.099999999999994%, 0x000000ff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red 60, blue 100%)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0x0000ffff 0.0%, 0x0000ffff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red 60px, blue 100%)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0x0000ffff 0.0%, 0x0000ffff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red 0.5, blue)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0xff0000ff 50.0%, 0x0000ffff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red, blue 50, lime)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0x00ff00ff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red 1em, blue)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0x0000ffff 0.0%, 0x0000ffff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(from 0px 0px to 0px 100px, red 30, blue 100%)
    -> linear-gradient(from 0.0px 0.0px to 0.0px 100.0px, 0x0000ffff 0.0%, 0x0000ffff 100.0%)
    valueOf linear-gradient(from 0.0px 0.0px to 0.0px 100.0px, 0xff0000ff 0.0%, 0xff0000ff 30.0%, 0x0000ffff 100.0%)
linear-gradient(to bottom, red 20%, blue 10%)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0xff0000ff 20.0%, 0x0000ffff 20.0%, 0x0000ffff 100.0%)
    valueOf linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0xff0000ff 20.0%, 0x0000ffff 20.0%, 0x0000ffff 100.0%)
radial-gradient(radius 50%, red 30, blue)
    -> radial-gradient(focus-angle 0.0deg, focus-distance 0.0% , center 0.0% 0.0%, radius 50.0%, 0x0000ffff 0.0%, 0x0000ffff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red 1, blue)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0xff0000ff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red 0, blue 1)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0x0000ffff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red 1.5, blue)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0x0000ffff 0.0%, 0x0000ffff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red -0.2, blue)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0x0000ffff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red 150%, blue)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0xff0000ff 100.0%)
    valueOf linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0xff0000ff 100.0%)
linear-gradient(to bottom, red -20%, blue)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0x0000ffff 100.0%)
    valueOf linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0x0000ffff 100.0%)
linear-gradient(to bottom, red, blue, lime)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0x0000ffff 50.0%, 0x00ff00ff 100.0%)
    valueOf linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0x0000ffff 50.0%, 0x00ff00ff 100.0%)
linear-gradient(to bottom, red 60)
    -> no background
    valueOf IllegalArgumentException
linear-gradient(to bottom, red 60, blue 70)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0xff0000ff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red, blue 30%, lime, yellow 90%)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0x0000ffff 30.0%, 0x00ff00ff 60.0%, 0xffff00ff 90.0%, 0xffff00ff 100.0%)
    valueOf linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0x0000ffff 30.0%, 0x00ff00ff 60.00000000000001%, 0xffff00ff 90.0%, 0xffff00ff 100.0%)
linear-gradient(to bottom, red 2, blue 3, lime 100%)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0x00ff00ff 0.0%, 0x00ff00ff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red 2, blue 0.5)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0xff0000ff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red 0.2, blue 2, lime 0.8)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0xff0000ff 20.0%, 0x0000ffff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red 0.2, blue 2)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0xff0000ff 20.0%, 0x0000ffff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red 0.2, blue 2, lime 3)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0xff0000ff 20.0%, 0x0000ffff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red 2, blue)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0x0000ffff 0.0%, 0x0000ffff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red, blue 2)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0x0000ffff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red 0.5, blue 0.3)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0xff0000ff 50.0%, 0x0000ffff 50.0%, 0x0000ffff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red 50%, blue 0.3)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0xff0000ff 50.0%, 0x0000ffff 50.0%, 0x0000ffff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red 0.5, blue 1.2, lime 1.1)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0xff0000ff 50.0%, 0x0000ffff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red 0.3, blue 0.3, lime 0.3, yellow)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0xff0000ff 30.0%, 0x00ff00ff 30.0%, 0xffff00ff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red 1, blue 1, lime 1)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0xff0000ff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red 0, blue 0, lime)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0x0000ffff 0.0%, 0x00ff00ff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red, green, blue, white)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0x008000ff 33.333333333333336%, 0x0000ffff 66.66666666666667%, 0xffffffff 100.0%)
    valueOf linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0x008000ff 33.33333333333333%, 0x0000ffff 66.66666666666666%, 0xffffffff 100.0%)
linear-gradient(to bottom, red 10%, green, blue, white 70%)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0xff0000ff 10.0%, 0x008000ff 30.0%, 0x0000ffff 50.0%, 0xffffffff 70.0%, 0xffffffff 100.0%)
    valueOf linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0xff0000ff 10.0%, 0x008000ff 30.0%, 0x0000ffff 50.0%, 0xffffffff 70.0%, 0xffffffff 100.0%)
linear-gradient(to bottom, red 0.1, green, blue, white 0.7)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0xff0000ff 10.0%, 0x008000ff 30.0%, 0x0000ffff 50.0%, 0xffffffff 70.0%, 0xffffffff 100.0%)
    valueOf IllegalArgumentException
linear-gradient(to bottom, red 15%, green, blue, yellow, white 85%)
    -> linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0xff0000ff 15.0%, 0x008000ff 32.5%, 0x0000ffff 50.0%, 0xffff00ff 67.5%, 0xffffffff 85.0%, 0xffffffff 100.0%)
    valueOf linear-gradient(from 0.0% 0.0% to 0.0% 100.0%, 0xff0000ff 0.0%, 0xff0000ff 15.0%, 0x008000ff 32.49999999999999%, 0x0000ffff 50.0%, 0xffff00ff 67.5%, 0xffffffff 85.0%, 0xffffffff 100.0%)
)";
    const std::string javafx = "    valueOf linear-gradient(from 0.0px 0.0px to 0.0px 100.0px, 0xff0000ff 0.0%, 0xff0000ff 30.0%, 0x0000ffff 100.0%)";
    expected.replace(expected.find(javafx), javafx.size(), "    valueOf IllegalArgumentException");
    EXPECT_EQ(shown, expected);
}

// JavaFX 21, tools/javafx-probes/DataUriLab-fx.txt: a style sheet may be any data URI: plain, percent-encoded, base64, with a
// charset, without a media type or with another one.
TEST_F(Css, StyleSheetsFromDataUrisLikeJavaFX)
{
    const std::vector<std::string> uris{"data:text/css,.r { -fx-background-color: #ff0000; }",
                                        "data:text/css,.r%20%7B%20-fx-background-color%3A%20%23ff0000%3B%20%7D",
                                        "data:text/css;base64,LnIgeyAtZngtYmFja2dyb3VuZC1jb2xvcjogI2ZmMDAwMDsgfQ==",
                                        "data:text/css;charset=utf-8,.r { -fx-background-color: #ff0000; }",
                                        "data:text/css;charset=utf-8;base64,LnIgeyAtZngtYmFja2dyb3VuZC1jb2xvcjogI2ZmMDAwMDsgfQ==",
                                        "data:,.r { -fx-background-color: #ff0000; }",
                                        "data:text/plain,.r { -fx-background-color: #ff0000; }"};
    auto root = std::make_shared<VBox>();
    std::vector<std::shared_ptr<Pane>> regions;
    for (const auto& uri : uris)
    {
        auto region = styled<Pane>({"r"});
        region->getStylesheets().add(uri);
        root->getChildren().add(region);
        regions.push_back(region);
    }
    show(root, 100, 100);
    for (std::size_t i = 0; i < uris.size(); ++i)
        EXPECT_EQ(bg(*regions[i]), "#ff0000") << uris[i];
}

// Which declaration wins: specificity, order, origins, !important, inherit, child and descendant selectors, a parent's sheets
// beside the scene's, comma lists, the universal selector, a value that does not convert, lookups. The lines are what
// tools/javafx-probes/CascadeLab.java prints in JavaFX 21.
TEST_F(Css, CascadeLikeJavaFX)
{
    const std::string sheet = "Label { -fx-text-fill: #010101; }"
                              ".a { -fx-text-fill: #020202; }"
                              "#specific { -fx-text-fill: #030303; }"
                              ".a.b { -fx-text-fill: #040404; }"
                              ".order { -fx-text-fill: #050505; }"
                              ".order { -fx-text-fill: #060606; }"
                              ".user { -fx-text-fill: #070707; }"
                              ".inline { -fx-text-fill: #080808; }"
                              ".important { -fx-text-fill: #090909 !important; }"
                              ".outer > .child { -fx-text-fill: #0a0a0a; }"
                              ".outer .desc { -fx-text-fill: #0b0b0b; }"
                              ".outer { -fx-font-size: 22px; -fx-opacity: 0.5; }"
                              ".inherits { -fx-opacity: inherit; -fx-font-size: inherit; }"
                              ".list1, .list2 { -fx-text-fill: #0c0c0c; }"
                              "* { -fx-underline: true; }"
                              ".plain { -fx-underline: false; }"
                              ".bad { -fx-text-fill: #0d0d0d; }"
                              ".bad { -fx-text-fill: no-such-color; }"
                              ".lookup { -c1: -c2; -c2: #0e0e0e; -fx-text-fill: -c1; }"
                              ".bylocal { -fx-text-fill: #0f0f0f; }"
                              "#idorder.a { -fx-text-fill: #101010; }"
                              ".a#idorder { -fx-text-fill: #111111; }";
    const auto label = [](const char* id, std::initializer_list<const char*> classes = {}) {
        auto made = std::make_shared<Label>(id);
        made->setId(id);
        for (const char* name : classes)
            made->getStyleClass().add(name);
        return made;
    };
    auto type = label("type"), a = label("a", {"a"}), specific = label("specific", {"a"}), ab = label("ab", {"a", "b"}), order = label("order", {"order"});
    auto user = label("user", {"user"}), inlined = label("inline", {"inline"}), important = label("important", {"important"});
    auto child = label("child", {"child"}), desc = label("desc", {"desc"}), deepChild = label("deepChild", {"child"}), deepDesc = label("deepDesc", {"desc"});
    auto inherits = label("inherits", {"inherits"}), noInherit = label("noInherit");
    auto list1 = label("list1", {"list1"}), list2 = label("list2", {"list2"}), plain = label("plain", {"plain"}), bad = label("bad", {"bad"}), lookup = label("lookup", {"lookup"});
    auto bylocal = label("bylocal", {"bylocal"}), parentfirst = label("parentfirst", {"parentfirst"}), idorder = label("idorder", {"a"});
    user->setTextFill(Color::web("#a0a0a0"));
    inlined->setStyle("-fx-text-fill: #b0b0b0;");
    important->setStyle("-fx-text-fill: #c0c0c0;");
    auto inner = std::make_shared<VBox>(deepChild, deepDesc);
    auto outer = std::make_shared<VBox>(child, desc, inner, inherits, noInherit);
    outer->getStyleClass().add("outer");
    auto local = std::make_shared<VBox>(bylocal, parentfirst);
    local->getStylesheets().add("data:text/css,.bylocal { -fx-text-fill: #121212; } .parentfirst { -fx-text-fill: #131313; }");
    auto root = std::make_shared<VBox>(type, a, specific, ab, order, user, inlined, important, outer, list1, list2, plain, bad, lookup, local, idorder);
    show(root, 400, 800);
    scene->getStylesheets().addAll(std::vector<std::string>{"data:text/css," + sheet, "data:text/css,.parentfirst { -fx-text-fill: #141414; }"});
    frame();
    std::string log;
    for (const auto& each : {type, a, specific, ab, order, user, inlined, important, child, desc, deepChild, deepDesc, inherits, noInherit, list1, list2, plain, bad, lookup, bylocal, parentfirst, idorder})
        log += std::format("{:<14} fill {} size {:.1f} opacity {:.2f} underline {}\n", each->getId(), color(each->getTextFill()), each->getFont().getSize(), each->getOpacity(), each->isUnderline());
    user->setTextFill(Color::web("#a1a1a1"));
    log += "after setTextFill: " + color(user->getTextFill()) + "\n";
    root->applyCss();
    log += "after applyCss: " + color(user->getTextFill()) + "\n";
    user->getStyleClass().add("order");
    root->applyCss();
    log += "after a class change: " + color(user->getTextFill()) + "\n";
    EXPECT_EQ(log, R"(type           fill #010101 size 13.0 opacity 1.00 underline true
a              fill #020202 size 13.0 opacity 1.00 underline true
specific       fill #030303 size 13.0 opacity 1.00 underline true
ab             fill #040404 size 13.0 opacity 1.00 underline true
order          fill #060606 size 13.0 opacity 1.00 underline true
user           fill #070707 size 13.0 opacity 1.00 underline true
inline         fill #b0b0b0 size 13.0 opacity 1.00 underline true
important      fill #090909 size 13.0 opacity 1.00 underline true
child          fill #0a0a0a size 22.0 opacity 1.00 underline true
desc           fill #0b0b0b size 22.0 opacity 1.00 underline true
deepChild      fill #010101 size 22.0 opacity 1.00 underline true
deepDesc       fill #0b0b0b size 22.0 opacity 1.00 underline true
inherits       fill #010101 size 22.0 opacity 0.50 underline true
noInherit      fill #010101 size 22.0 opacity 1.00 underline true
list1          fill #0c0c0c size 13.0 opacity 1.00 underline true
list2          fill #0c0c0c size 13.0 opacity 1.00 underline true
plain          fill #010101 size 13.0 opacity 1.00 underline false
bad            fill #000000 size 13.0 opacity 1.00 underline true
lookup         fill #0e0e0e size 13.0 opacity 1.00 underline true
bylocal        fill #121212 size 13.0 opacity 1.00 underline true
parentfirst    fill #131313 size 13.0 opacity 1.00 underline true
idorder        fill #111111 size 13.0 opacity 1.00 underline true
after setTextFill: #a1a1a1
after applyCss: #070707
after a class change: #070707
)");
}

namespace
{
    std::string states(const Node* node)
    {
        if (node == nullptr)
            return "none";
        std::set<std::string> names;
        for (const auto& pseudo : node->getPseudoClassStates())
            names.emplace(pseudo.getPseudoClassName());
        std::string text = "[";
        for (const auto& name : names)
            text += (text.size() > 1 ? ", " : "") + name;
        return text + "]";
    }
    /// The visible cells under @p parent, by their index; the cells without one last.
    std::vector<NodePtr> cellsOf(Node& parent, const std::string& selector)
    {
        auto found = parent.lookupAll(selector);
        std::erase_if(found, [](const NodePtr& n) { return !n->isVisible(); });
        const auto index = [](const NodePtr& n) {
            const int i = dynamic_cast<const CellBase&>(*n).getIndex();
            return i < 0 ? 999 : i;
        };
        std::ranges::stable_sort(found, {}, index);
        return found;
    }
}

// The pseudo-classes of controls and of parts of their skins in several states, as tools/javafx-probes/PseudoClassLab.java
// prints them in JavaFX 21.
TEST_F(Css, PseudoClassesOfControlsLikeJavaFX)
{
    auto def = std::make_shared<Button>("default"), cancel = std::make_shared<Button>("cancel"), disabled = std::make_shared<Button>("disabled"), armed = std::make_shared<Button>("armed");
    def->setDefaultButton(true);
    cancel->setCancelButton(true);
    disabled->setDisable(true);
    auto checked = std::make_shared<CheckBox>("checked"), undetermined = std::make_shared<CheckBox>("undetermined");
    checked->setSelected(true);
    undetermined->setAllowIndeterminate(true);
    undetermined->setIndeterminate(true);
    auto radio = std::make_shared<RadioButton>("radio");
    radio->setSelected(true);
    auto toggle = std::make_shared<ToggleButton>("toggle");
    toggle->setSelected(true);
    auto readonly = std::make_shared<TextField>("readonly");
    readonly->setEditable(false);
    auto focused = std::make_shared<TextField>("focused");
    auto visited = std::make_shared<Hyperlink>("visited");
    visited->setVisited(true);
    auto open = std::make_shared<TitledPane>("open", std::make_shared<Label>("x")), closed = std::make_shared<TitledPane>("closed", std::make_shared<Label>("y"));
    closed->setExpanded(false);
    auto vertical = std::make_shared<Slider>();
    vertical->setOrientation(cnaui::geometry::Orientation::VERTICAL);
    vertical->setPrefHeight(60);
    auto bar = std::make_shared<ScrollBar>();
    auto separator = std::make_shared<Separator>(cnaui::geometry::Orientation::VERTICAL);
    auto split = std::make_shared<SplitPane>(std::make_shared<Label>("a"), std::make_shared<Label>("b"));
    split->setOrientation(cnaui::geometry::Orientation::VERTICAL);
    auto progress = std::make_shared<ProgressBar>(-1);
    auto indicator = std::make_shared<ProgressIndicator>(0.5);
    auto list = std::make_shared<ListView<std::string>>(cnaui::collections::FXCollections::observableArrayList<std::string>("one", "two"));
    list->setPrefSize(100, 100);
    list->getSelectionModel()->select(0);
    auto root = std::make_shared<TreeItem<std::string>>("root"), branch = std::make_shared<TreeItem<std::string>>("branch");
    branch->getChildren().add(std::make_shared<TreeItem<std::string>>("leaf"));
    root->getChildren().addAll(branch, std::make_shared<TreeItem<std::string>>("lone"));
    root->setExpanded(true);
    auto tree = std::make_shared<TreeView<std::string>>(root);
    tree->setPrefSize(120, 120);
    auto tabs = std::make_shared<TabPane>(std::make_shared<Tab>("first"), std::make_shared<Tab>("second"));
    tabs->setSide(cnaui::geometry::Side::LEFT);
    tabs->setPrefSize(150, 80);
    auto editableCombo = std::make_shared<ComboBox<std::string>>(cnaui::collections::FXCollections::observableArrayList<std::string>("x"));
    editableCombo->setEditable(true);
    auto pannable = std::make_shared<ScrollPane>(std::make_shared<Label>("content"));
    pannable->setPannable(true);
    pannable->setFitToWidth(true);
    pannable->setPrefSize(80, 40);
    auto accordion = std::make_shared<Accordion>(std::make_shared<TitledPane>("in", std::make_shared<Label>("z")));
    const std::vector<std::pair<std::string, NodePtr>> controls = {
        {"Button 'default'", def}, {"Button 'cancel'", cancel}, {"Button 'disabled'", disabled}, {"Button 'armed'", armed}, {"CheckBox 'checked'", checked},
        {"CheckBox 'undetermined'", undetermined}, {"RadioButton 'radio'", radio}, {"ToggleButton 'toggle'", toggle}, {"TextField 'readonly'", readonly},
        {"TextField 'focused'", focused}, {"Hyperlink 'visited'", visited}, {"TitledPane 'open'", open}, {"TitledPane 'closed'", closed}, {"Slider ''", vertical},
        {"ScrollBar ''", bar}, {"Separator ''", separator}, {"SplitPane ''", split}, {"ProgressBar ''", progress}, {"ProgressIndicator ''", indicator},
        {"ListView ''", list}, {"TreeView ''", tree}, {"TabPane ''", tabs}, {"ComboBox ''", editableCombo}, {"ScrollPane ''", pannable}, {"Accordion ''", accordion}};
    auto pane = std::make_shared<FlowPane>();
    for (const auto& [name, node] : controls)
        pane->getChildren().add(node);
    show(pane, 900, 700);
    focused->requestFocus();
    armed->arm();
    frame();
    frame();
    std::string log;
    const auto say = [&log](const std::string& name, const Node* node) { log += name + ": " + states(node) + "\n"; };
    for (const auto& [name, node] : controls)
        say(name, node.get());
    say("CheckBox box", checked->lookup(".box").get());
    say("TitledPane title", open->lookup(".title").get());
    say("Slider thumb", vertical->lookup(".thumb").get());
    say("SplitPane divider", split->lookup(".split-pane-divider").get());
    int i = 0;
    for (const auto& cell : cellsOf(*list, ".list-cell"))
        say(std::format("list cell {}", i++), cell.get());
    i = 0;
    for (const auto& cell : cellsOf(*tree, ".tree-cell"))
        say(std::format("tree cell {}", i++), cell.get());
    i = 0;
    for (const auto& tab : tabs->lookupAll(".tab"))
        say(std::format("tab {}", i++), tab.get());
    say("tab header area", tabs->lookup(".tab-header-area").get());
    // As in JavaFX but for focus-within: JavaFX makes the cell that its focus model marks a focused node, so that cell, its ListView
    // and TreeView say :focus-within though the keyboard is in the text field ("ListView '': [focus-within, vertical]", "TreeView '':
    // [focus-within]", "list cell 0: [even, filled, focus-within, focused, selected]", "tree cell 0: [even, expanded, filled,
    // focus-within, focused]"). CNAUI gives the cell :focused only (differences.md).
    EXPECT_EQ(log, R"(Button 'default': [default]
Button 'cancel': [cancel]
Button 'disabled': [disabled]
Button 'armed': [armed]
CheckBox 'checked': [determinate, selected]
CheckBox 'undetermined': [indeterminate]
RadioButton 'radio': [selected]
ToggleButton 'toggle': [selected]
TextField 'readonly': [readonly]
TextField 'focused': [focus-within, focused]
Hyperlink 'visited': [visited]
TitledPane 'open': [expanded]
TitledPane 'closed': [collapsed]
Slider '': [vertical]
ScrollBar '': [horizontal]
Separator '': [vertical]
SplitPane '': [vertical]
ProgressBar '': [indeterminate]
ProgressIndicator '': [determinate]
ListView '': [vertical]
TreeView '': []
TabPane '': [left]
ComboBox '': [editable]
ScrollPane '': [fitToWidth, pannable]
Accordion '': []
CheckBox box: []
TitledPane title: []
Slider thumb: []
SplitPane divider: []
list cell 0: [even, filled, focused, selected]
list cell 1: [filled, odd]
list cell 2: [empty, even]
list cell 3: [empty, odd]
list cell 4: [empty, even]
list cell 5: [empty, odd]
tree cell 0: [even, expanded, filled, focused]
tree cell 1: [collapsed, filled, odd]
tree cell 2: [collapsed, even, filled]
tree cell 3: [empty, odd]
tree cell 4: [empty, even]
tree cell 5: [empty, odd]
tab 0: [left, selected]
tab 1: [left]
tab header area: []
)");
}

#include "CNAUI/scene/SubScene.hpp"

// The user agent style sheet of a sub scene replaces the default look inside it; the scene's sheets reach inside, its user agent
// sheet does not. The lines are what tools/javafx-probes/SubSceneStyleLab.java prints in JavaFX 21.
TEST_F(Css, UserAgentStyleSheetOfASubSceneLikeJavaFX)
{
    auto outside = std::make_shared<Button>("outside"), inside = std::make_shared<Button>("inside");
    auto outsideLabel = std::make_shared<Label>("outside"), insideLabel = std::make_shared<Label>("inside");
    auto content = std::make_shared<VBox>(inside, insideLabel);
    auto sub = std::make_shared<SubScene>(content, 200, 100);
    auto root = std::make_shared<VBox>(outside, outsideLabel, sub);
    show(root, 300, 300);
    // Where each value comes from: the colors of the default look are CNAUI's own (decision 10), so they are named, not written.
    const auto describe = [](const Region& r, const Label& text) {
        const auto& fills = r.getBackground().getFills();
        const std::string first = fills.empty() ? "none" : color(fills.front().getFill()), fill = color(text.getTextFill());
        const Insets p = r.getPadding();
        return std::format("background {} padding {:.2f},{:.2f} text {} size {:.1f}", first == "#112233" ? "sub agent" : first == "#aabbcc" ? "scene agent" : "default", p.getTop(), p.getLeft(),
                           fill == "#445566" ? "sub agent" : fill == "#778899" ? "root sheet" : fill == "#000000" ? "initial" : "default", text.getFont().getSize());
    };
    std::string log;
    const auto say = [&](const char* step) {
        frame();
        log += std::string(step) + "\n  outside button " + describe(*outside, *outsideLabel) + "\n  inside button  " + describe(*inside, *insideLabel) + "\n";
    };
    const std::string ua = "data:text/css,.button { -fx-background-color: %23112233; } .label { -fx-text-fill: %23445566; }";
    say("nothing set");
    sub->setUserAgentStylesheet(ua);
    say("sub scene user agent sheet");
    scene->getStylesheets().add("data:text/css,.button { -fx-padding: 9; } .label { -fx-font-size: 20; }");
    say("and a sheet of the scene");
    content->getStylesheets().add("data:text/css,.label { -fx-text-fill: %23778899; }");
    say("and a sheet on the sub scene's root");
    sub->setUserAgentStylesheet("");
    say("sub scene sheet taken away");
    scene->setUserAgentStylesheet("data:text/css,.button { -fx-background-color: %23aabbcc; }");
    say("scene user agent sheet");
    sub->setUserAgentStylesheet(ua);
    say("both user agent sheets");
    // JavaFX's lines with the modena look ("fills 4 first #ffffff", text #333333) named "default".
    EXPECT_EQ(log, R"(nothing set
  outside button background default padding 4.30,8.70 text default size 13.0
  inside button  background default padding 4.30,8.70 text default size 13.0
sub scene user agent sheet
  outside button background default padding 4.30,8.70 text default size 13.0
  inside button  background sub agent padding 0.00,0.00 text sub agent size 13.0
and a sheet of the scene
  outside button background default padding 9.00,9.00 text default size 20.0
  inside button  background sub agent padding 9.00,9.00 text sub agent size 20.0
and a sheet on the sub scene's root
  outside button background default padding 9.00,9.00 text default size 20.0
  inside button  background sub agent padding 9.00,9.00 text root sheet size 20.0
sub scene sheet taken away
  outside button background default padding 9.00,9.00 text default size 20.0
  inside button  background default padding 9.00,9.00 text root sheet size 20.0
scene user agent sheet
  outside button background scene agent padding 9.00,9.00 text initial size 20.0
  inside button  background default padding 9.00,9.00 text root sheet size 20.0
both user agent sheets
  outside button background scene agent padding 9.00,9.00 text initial size 20.0
  inside button  background sub agent padding 9.00,9.00 text root sheet size 20.0
)");
}

// Nothing of CSS crosses the border of a sub scene: no inherited font, no descendant selector naming a parent outside, no
// looked-up color defined outside, no inherit. The lines are what tools/javafx-probes/SubSceneInheritLab.java prints in JavaFX 21.
TEST_F(Css, NothingCrossesTheBorderOfASubSceneLikeJavaFX)
{
    auto plain = std::make_shared<Label>("plain"), desc = std::make_shared<Label>("desc"), looked = std::make_shared<Label>("looked"), inherits = std::make_shared<Label>("inherits");
    desc->getStyleClass().add("desc");
    looked->getStyleClass().add("looked");
    inherits->getStyleClass().add("inherits");
    auto content = std::make_shared<VBox>(plain, desc, looked, inherits);
    auto sub = std::make_shared<SubScene>(content, 200, 150);
    sub->getStyleClass().add("sub");
    auto beside = std::make_shared<Label>("beside");
    beside->getStyleClass().addAll("desc", "looked", "inherits");
    auto outer = std::make_shared<VBox>(beside, sub);
    outer->getStyleClass().add("outer");
    outer->setStyle("-fx-font-size: 22px; -my-color: #123456; -fx-opacity: 0.5;");
    show(std::make_shared<VBox>(outer), 300, 300);
    scene->getStylesheets().add("data:text/css,.outer .desc { -fx-text-fill: %230a0b0c; } .sub .desc { -fx-underline: true; } .looked { -fx-text-fill: -my-color; } .inherits { -fx-opacity: inherit; }");
    frame();
    std::string log;
    for (const auto& l : {beside, plain, desc, looked, inherits})
    {
        const std::string fill = color(l->getTextFill());
        // The default text color is CNAUI's own (decision 10); JavaFX's #333333 is named "default".
        log += std::format("{:<8} size {:.1f} fill {} underline {} opacity {:.2f}\n", l->getText(), l->getFont().getSize(), fill == "#0a0b0c" || fill == "#000000" || fill == "#123456" ? fill : "default",
                           l->isUnderline(), l->getOpacity());
    }
    EXPECT_EQ(log, R"(beside   size 22.0 fill #0a0b0c underline false opacity 0.50
plain    size 13.0 fill default underline false opacity 1.00
desc     size 13.0 fill default underline false opacity 1.00
looked   size 13.0 fill #000000 underline false opacity 1.00
inherits size 13.0 fill default underline false opacity 1.00
)");
}

#include "CNAUI/scene/input/InputEvents.hpp"

// A press on a button inside a sub scene passes the filters outside and inside, each with its own source and coordinates, and the
// button keeps it to itself; Tab does not go into the sub scene, and inside it goes round the sub scene only. As tools/javafx-probes/SubSceneEventLab.java finds in JavaFX 21.
TEST_F(Css, EventsAndTabAtASubSceneLikeJavaFX)
{
    using cnaui::scene::input::MouseEvent;
    auto before = std::make_shared<Button>("before"), inside = std::make_shared<Button>("inside"), after = std::make_shared<Button>("after");
    before->setId("before");
    inside->setId("inside");
    after->setId("after");
    auto second = std::make_shared<Button>("second");
    second->setId("second");
    auto content = std::make_shared<VBox>(inside, second);
    content->setId("content");
    content->setStyle("-fx-padding: 10;");
    auto sub = std::make_shared<SubScene>(content, 150, 90);
    sub->setId("sub");
    auto outer = std::make_shared<VBox>(before, sub, after);
    outer->setId("outer");
    outer->setStyle("-fx-padding: 5;");
    show(outer, 300, 200);
    std::string log;
    const auto name = [](const cnaui::event::EventTarget* target) {
        const auto* node = dynamic_cast<const Node*>(target);
        return node != nullptr && !node->getId().empty() ? node->getId() : std::string(target == nullptr ? "null" : "?");
    };
    std::vector<cnaui::util::ScopedSubscription> keep;
    for (const NodePtr& n : std::vector<NodePtr>{outer, sub, content, inside})
    {
        keep.emplace_back(n->addEventFilter(MouseEvent::MOUSE_PRESSED, [&log, &name, raw = n.get()](MouseEvent& e) {
            log += std::format("filter  {:<8} source {:<8} target {:<8} x {:.0f} y {:.0f}\n", raw->getId(), name(e.getSource()), name(e.getTarget()), e.getX(), e.getY());
        }));
        keep.emplace_back(n->addEventHandler(MouseEvent::MOUSE_PRESSED, [&log, &name, raw = n.get()](MouseEvent& e) {
            log += std::format("handler {:<8} source {:<8} target {:<8} x {:.0f} y {:.0f}\n", raw->getId(), name(e.getSource()), name(e.getTarget()), e.getX(), e.getY());
        }));
    }
    keep.emplace_back(scene->addEventFilter(MouseEvent::MOUSE_PRESSED, [&log, &name](MouseEvent& e) {
        log += std::format("filter  scene    target {:<8} x {:.0f} y {:.0f}\n", name(e.getTarget()), e.getX(), e.getY());
    }));
    const auto b = inside->localToScreen(inside->getLayoutBounds());
    press({b.getMinX() + 7, b.getMinY() + 5});
    release({b.getMinX() + 7, b.getMinY() + 5});
    before->requestFocus();
    frame();
    const auto owner = [this] { return scene->getFocusOwner() ? scene->getFocusOwner()->getId() : std::string("null"); };
    type(KeyCode::TAB);
    log += "Tab -> " + owner() + "\n";
    type(KeyCode::TAB);
    log += "Tab -> " + owner() + "\n";
    type(KeyCode::TAB, {.shift = true});
    log += "Shift+Tab -> " + owner() + "\n";
    // Inside, the focus goes round the nodes of the sub scene.
    inside->requestFocus();
    frame();
    log += "inside asks -> " + owner() + "\n";
    type(KeyCode::TAB);
    log += "Tab -> " + owner() + "\n";
    inside->requestFocus();
    frame();
    type(KeyCode::TAB, {.shift = true});
    log += "Shift+Tab -> " + owner() + "\n";
    EXPECT_EQ(log, R"(filter  scene    target inside   x 22 y 44
filter  outer    source outer    target inside   x 22 y 44
filter  sub      source sub      target inside   x 17 y 15
filter  content  source content  target inside   x 17 y 15
filter  inside   source inside   target inside   x 7 y 5
handler inside   source inside   target inside   x 7 y 5
Tab -> after
Tab -> before
Shift+Tab -> after
inside asks -> inside
Tab -> second
Shift+Tab -> second
)");
}
