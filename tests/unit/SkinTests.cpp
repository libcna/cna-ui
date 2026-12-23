// SPDX-License-Identifier: MIT
#include "UiFixture.hpp"

#include "CNAUI/detail/UserAgentStyles.hpp"
#include "CNAUI/collections/FXCollections.hpp"
#include "CNAUI/scene/SnapshotParameters.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/ListView.hpp"
#include "CNAUI/scene/control/Separator.hpp"
#include "CNAUI/scene/control/SkinBase.hpp"
#include "CNAUI/scene/control/TableView.hpp"
#include "CNAUI/scene/control/TextArea.hpp"
#include "CNAUI/scene/control/ToggleGroup.hpp"
#include "CNAUI/scene/image/WritableImage.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/shape/Polygon.hpp"
#include "CNAUI/scene/shape/SVGPath.hpp"

#include <cstdio>

using namespace cnaui::scene;
using namespace cnaui::scene::control;
using cnaui::collections::ObservableList;
using cnaui::scene::input::KeyCombination;
using cnaui::scene::input::KeyCode;
using cnaui::scene::input::KeyEvent;
using cnaui::scene::layout::Region;
using cnaui::scene::layout::VBox;

namespace
{
    /// A control of an application with a skin of its own, written as for JavaFX.
    class Gauge : public Control
    {
    public:
        ObservableList<int> values;
        int installed = 0, changes = 0, invalidations = 0;

    protected:
        SkinPtr createDefaultSkin() override;
    };
    class GaugeSkin : public SkinBase<Gauge>
    {
    public:
        explicit GaugeSkin(Gauge& gauge) : SkinBase(gauge), bar(std::make_shared<Region>())
        {
            getChildren().add(bar);
            registerListChangeListener(gauge.values, [&gauge](const cnaui::collections::ListChangeListener<int>::Change&) { ++gauge.changes; });
            registerInvalidationListener(gauge.values, [&gauge] { ++gauge.invalidations; });
        }
        void install() override { ++getSkinnable().installed; }
        void stop() { unregisterListChangeListeners(getSkinnable().values); }
        void layoutChildren(double x, double y, double w, double h) override { layoutInArea(*bar, x, y, w / 2, h, 0, cnaui::geometry::HPos::LEFT, cnaui::geometry::VPos::TOP); }
        std::shared_ptr<Region> bar;
    };
    SkinPtr Gauge::createDefaultSkin() { return std::make_shared<GaugeSkin>(*this); }
}

class Skins : public cnaui::test::UiTest
{
};

TEST_F(Skins, SkinOfAnApplication)
{
    auto gauge = std::make_shared<Gauge>();
    gauge->setPrefSize(100, 20);
    gauge->setMaxWidth(100);
    show(std::make_shared<VBox>(gauge));
    EXPECT_EQ(gauge->installed, 1);
    const auto skin = std::static_pointer_cast<GaugeSkin>(gauge->getSkin());
    EXPECT_EQ(skin->getNode(), gauge);
    EXPECT_EQ(skin->bar->getWidth(), 50);
    EXPECT_EQ(skin->bar->getHeight(), 20);
    gauge->values.add(1);
    EXPECT_EQ(gauge->changes, 1);
    EXPECT_GE(gauge->invalidations, 1);
    skin->stop();
    gauge->values.add(2);
    EXPECT_EQ(gauge->changes, 1);
}

TEST_F(Skins, RegionWithAShape)
{
    auto region = std::make_shared<Region>();
    region->setPrefSize(40, 40);
    region->setMaxWidth(40);
    region->setStyle("-fx-background-color: red; -fx-shape: 'M0 0 L10 0 L0 10 Z';");
    show(std::make_shared<VBox>(region));
    ASSERT_NE(region->getShape(), nullptr);
    const auto color = [&](int x, int y) { return region->snapshot()->getPixelReader()->getArgb(x, y); };
    EXPECT_EQ(color(5, 5), 0xffff0000U);
    EXPECT_EQ(color(35, 35), 0xffffffffU);
    region->setScaleShape(false); // 10 by 10 in the middle
    EXPECT_EQ(color(5, 5), 0xffffffffU);
    EXPECT_EQ(color(17, 17), 0xffff0000U);
    region->setCenterShape(false);
    EXPECT_EQ(color(2, 2), 0xffff0000U);
    EXPECT_EQ(color(17, 17), 0xffffffffU);
    auto path = std::make_shared<shape::SVGPath>();
    path->setContent("M20 20 H40 V40 H20 Z");
    region->setShape(path);
    EXPECT_EQ(color(30, 30), 0xffff0000U);
    path->setContent("M0 20 H20 V40 H0 Z");
    EXPECT_EQ(color(30, 30), 0xffffffffU);
    path->setContent("M0 0 H20 V20 H0 Z"); // a second change arrives too
    EXPECT_EQ(color(10, 10), 0xffff0000U);
}

// JavaFX 21, tools/javafx-probes/SeparatorLab.java (separator-fx.txt): a separator has no padding; its line is 3 high or
// 6 wide with insets of 2 1 1 1 or 3, centred with Math.round, and colours its first row or its second column along
// its whole length. Colours are CNAUI's own; the row or column that is coloured is compared.
TEST_F(Skins, SeparatorLikeJavaFX)
{
    using cnaui::geometry::HPos, cnaui::geometry::Orientation, cnaui::geometry::VPos;
    std::vector<std::pair<std::string, std::shared_ptr<Separator>>> all;
    for (const auto orientation : {Orientation::HORIZONTAL, Orientation::VERTICAL})
        for (const int across : {-1, 12})
        {
            auto s = std::make_shared<Separator>(orientation);
            const bool horizontal = orientation == Orientation::HORIZONTAL;
            if (across > 0)
                horizontal ? s->setPrefHeight(across) : s->setPrefWidth(across);
            horizontal ? s->setPrefWidth(20) : s->setPrefHeight(20);
            all.emplace_back(std::string(horizontal ? "HORIZONTAL" : "VERTICAL") + (across > 0 ? " 12 across" : ""), s);
        }
    auto top = std::make_shared<Separator>(), bottom = std::make_shared<Separator>(), left = std::make_shared<Separator>(Orientation::VERTICAL);
    top->setPrefSize(20, 12);
    top->setValignment(VPos::TOP);
    bottom->setPrefSize(20, 12);
    bottom->setValignment(VPos::BOTTOM);
    left->setPrefSize(12, 20);
    left->setHalignment(HPos::LEFT);
    all.emplace_back("HORIZONTAL 12 across, TOP", top);
    all.emplace_back("HORIZONTAL 12 across, BOTTOM", bottom);
    all.emplace_back("VERTICAL 12 across, LEFT", left);
    auto root = std::make_shared<VBox>(10);
    root->setFillWidth(false);
    root->setStyle("-fx-background-color: white; -fx-padding: 10;");
    for (const auto& [name, s] : all)
        root->getChildren().add(s);
    show(root, 300, 400);
    std::string log;
    for (const auto& [name, s] : all)
    {
        const auto line = std::dynamic_pointer_cast<Region>(s->lookup(".line"));
        ASSERT_NE(line, nullptr);
        const auto insets = line->getInsets();
        char text[300];
        std::snprintf(text, sizeof text, "%s: padding %.1f, size %.2f x %.2f, line at %.2f, %.2f size %.2f x %.2f pref %.2f x %.2f insets %g %g %g %g, coloured",
                      name.c_str(), s->getPadding().getTop() + s->getPadding().getRight() + s->getPadding().getBottom() + s->getPadding().getLeft(), s->getWidth(),
                      s->getHeight(), line->getLayoutX(), line->getLayoutY(), line->getWidth(), line->getHeight(), line->prefWidth(-1), line->prefHeight(-1),
                      insets.getTop(), insets.getRight(), insets.getBottom(), insets.getLeft());
        log += text;
        const auto image = s->snapshot();
        const auto pixels = image->getPixelReader();
        const bool horizontal = s->getOrientation() == Orientation::HORIZONTAL;
        const int across = static_cast<int>(horizontal ? image->getHeight() : image->getWidth());
        const int along = static_cast<int>(horizontal ? image->getWidth() : image->getHeight());
        const auto at = [&](int a, int b) { return horizontal ? pixels->getArgb(a, b) : pixels->getArgb(b, a); };
        for (int a = 0; a < across; ++a)
            if (at(along / 2, a) != 0xffffffffU)
            {
                int whole = 0;
                for (int b = 0; b < along; ++b)
                    whole += at(b, a) == at(along / 2, a) ? 1 : 0;
                log += " " + std::to_string(a) + (whole == along ? "" : " (" + std::to_string(whole) + " pixels)");
            }
        log += "\n";
    }
    EXPECT_EQ(log, R"(HORIZONTAL: padding 0.0, size 20.00 x 3.00, line at 0.00, 0.00 size 20.00 x 3.00 pref 2.00 x 3.00 insets 2 1 1 1, coloured 0
HORIZONTAL 12 across: padding 0.0, size 20.00 x 12.00, line at 0.00, 5.00 size 20.00 x 3.00 pref 2.00 x 3.00 insets 2 1 1 1, coloured 5
VERTICAL: padding 0.0, size 6.00 x 20.00, line at 0.00, 0.00 size 6.00 x 20.00 pref 6.00 x 6.00 insets 3 3 3 3, coloured 1
VERTICAL 12 across: padding 0.0, size 12.00 x 20.00, line at 3.00, 0.00 size 6.00 x 20.00 pref 6.00 x 6.00 insets 3 3 3 3, coloured 4
HORIZONTAL 12 across, TOP: padding 0.0, size 20.00 x 12.00, line at 0.00, 0.00 size 20.00 x 3.00 pref 2.00 x 3.00 insets 2 1 1 1, coloured 0
HORIZONTAL 12 across, BOTTOM: padding 0.0, size 20.00 x 12.00, line at 0.00, 9.00 size 20.00 x 3.00 pref 2.00 x 3.00 insets 2 1 1 1, coloured 9
VERTICAL 12 across, LEFT: padding 0.0, size 12.00 x 20.00, line at 0.00, 0.00 size 6.00 x 20.00 pref 6.00 x 6.00 insets 3 3 3 3, coloured 1
)");
}

TEST_F(Skins, ScrollToEvents)
{
    auto list = std::make_shared<ListView<std::string>>(cnaui::collections::FXCollections::observableArrayList<std::string>("a", "b", "c"));
    show(std::make_shared<VBox>(list));
    int target = -1;
    list->setOnScrollTo([&](ScrollToEvent<int>& event) { target = event.getScrollTarget(); });
    list->scrollTo(2);
    EXPECT_EQ(target, 2);
    list->scrollTo(std::string("b"));
    EXPECT_EQ(target, 1);

    auto table = std::make_shared<TableView<std::string>>();
    auto column = std::make_shared<TableColumn<std::string, std::string>>("A");
    table->getColumns().add(column);
    int row = -1;
    std::string name;
    table->setOnScrollTo([&](ScrollToEvent<int>& event) { row = event.getScrollTarget(); });
    table->setOnScrollToColumn([&](ScrollToEvent<std::shared_ptr<TableColumnBase>>& event) { name = event.getScrollTarget()->getText(); });
    table->scrollTo(4);
    table->scrollToColumnIndex(0);
    EXPECT_EQ(row, 4);
    EXPECT_EQ(name, "A");
}

TEST_F(Skins, TextAreaScrolling)
{
    std::string text;
    for (int i = 0; i < 100; ++i)
        text += "line\n";
    auto area = std::make_shared<TextArea>(text);
    area->setScrollTop(120); // before it is shown
    show(std::make_shared<VBox>(area));
    EXPECT_NEAR(area->getScrollTop(), 120, 0.01);
    area->setScrollTop(1e6);
    const double end = area->getScrollTop();
    EXPECT_GT(end, 500);
    EXPECT_LT(end, 5000);
    host.scrolled(center(*area), 0, 40);
    frame();
    EXPECT_LT(area->getScrollTop(), end);
}

TEST(KeyCombinations, ModifiersThatDoNotMatter)
{
    const KeyCombination keys(KeyCode::A, KeyCombination::CONTROL_DOWN, KeyCombination::SHIFT_ANY);
    const auto pressed = [](bool control, bool shift, bool alt) {
        cnaui::scene::input::Modifiers modifiers;
        modifiers.control = control;
        modifiers.shift = shift;
        modifiers.alt = alt;
        return KeyEvent(KeyEvent::KEY_PRESSED, "", KeyCode::A, modifiers);
    };
    EXPECT_TRUE(keys.match(pressed(true, false, false)));
    EXPECT_TRUE(keys.match(pressed(true, true, false)));
    EXPECT_FALSE(keys.match(pressed(false, true, false)));
    EXPECT_FALSE(keys.match(pressed(true, true, true)));
    EXPECT_EQ(keys.getShift(), KeyCombination::ModifierValue::ANY);
    EXPECT_EQ(keys.getName(), "Ignore Shift+Ctrl+A"); // as JavaFX names it
    EXPECT_EQ(keys.getDisplayText(), "Ctrl+A");
    EXPECT_EQ(KeyCombination::valueOf(keys.getName()), keys);
}

TEST_F(Skins, LayoutPulseListeners)
{
    show(std::make_shared<VBox>());
    std::string log;
    const auto before = scene->addPreLayoutPulseListener([&] { log += "before "; });
    scene->addPostLayoutPulseListener([&] { log += "after "; });
    frame();
    EXPECT_EQ(log, "before after ");
    scene->removePreLayoutPulseListener(before);
    frame();
    EXPECT_EQ(log, "before after after ");
}

TEST(KeyCombinations, Characters)
{
    using cnaui::scene::input::KeyCharacterCombination;
    const KeyCharacterCombination plus("+", KeyCombination::SHORTCUT_DOWN);
    EXPECT_EQ(plus.getCharacter(), "+");
    EXPECT_EQ(plus.getName(), "Shortcut+'+'"); // the shortcut modifier keeps its name; it is Control when a key is pressed
    EXPECT_EQ(plus.getDisplayText(), "Ctrl++");
    EXPECT_EQ(KeyCombination::valueOf("Shortcut+'+'"), KeyCombination(plus));
    EXPECT_NE(KeyCombination::valueOf("Ctrl+'+'"), KeyCombination(plus));
    cnaui::scene::input::Modifiers control;
    control.control = true;
    EXPECT_TRUE(plus.match(KeyEvent(KeyEvent::KEY_PRESSED, "", KeyCode::PLUS, control)));
    EXPECT_FALSE(plus.match(KeyEvent(KeyEvent::KEY_PRESSED, "", KeyCode::PLUS, {})));
    EXPECT_TRUE(KeyCharacterCombination("x").match(KeyEvent(KeyEvent::KEY_PRESSED, "", KeyCode::X, {})));
    // A character that no key of the US keyboard types is a combination that matches nothing, as in JavaFX without such a key.
    const KeyCharacterCombination accent("\xC3\xA9");
    EXPECT_EQ(accent.getName(), "'\xC3\xA9'");
    EXPECT_FALSE(accent.isNull());
    EXPECT_FALSE(accent.match(KeyEvent(KeyEvent::KEY_PRESSED, "", KeyCode::E, {})));
    EXPECT_EQ(KeyCombination::SHIFT_ANY.getKey(), KeyCode::SHIFT);
    EXPECT_EQ(KeyCombination::SHIFT_ANY.getValue(), KeyCombination::ModifierValue::ANY);
    EXPECT_EQ(KeyCode::ENTER.getCode(), 10);
    EXPECT_EQ(KeyCode::A.getChar(), "A");
}

TEST_F(Skins, UserAgentStylesheets)
{
    class Styled : public cnaui::scene::layout::Region
    {
    public:
        [[nodiscard]] std::string getUserAgentStylesheet() const override { return "data:text/css,.own { -fx-opacity: 0.5; -fx-rotate: 5; }"; }
    };
    auto root = std::make_shared<VBox>();
    auto own = std::make_shared<Styled>();
    own->getStyleClass().add("own");
    root->getChildren().add(own);
    show(root);
    EXPECT_EQ(own->getOpacity(), 0.5);
    scene->getStylesheets().add("data:text/css,.own { -fx-opacity: 0.7; }"); // an author's rule is stronger
    frame();
    EXPECT_EQ(own->getOpacity(), 0.7);
    EXPECT_EQ(own->getRotate(), 5);

    scene->getStylesheets().clear();
    cnaui::detail::setUserAgentStylesheet("data:text/css,.root { -fx-scale-x: 3; }");
    frame();
    EXPECT_EQ(root->getScaleX(), 3);
    scene->setUserAgentStylesheet("data:text/css,.root { -fx-scale-x: 4; }");
    frame();
    EXPECT_EQ(root->getScaleX(), 4);
    scene->setUserAgentStylesheet("");
    cnaui::detail::setUserAgentStylesheet("MODENA");
    frame();
    EXPECT_EQ(root->getScaleX(), 1);
}
