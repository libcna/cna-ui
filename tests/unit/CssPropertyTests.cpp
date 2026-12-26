// SPDX-License-Identifier: MIT
// Properties that a style sheet sets, measured in JavaFX 21 with tools/javafx-probes/CellSizeLab.java:
// -fx-cell-size makes the cells of a list at least that large and the rows of a table exactly that high, and leaves the
// cells of trees and tables alone; a fixed cell size wins.
#include "UiFixture.hpp"

#include <format>

#include "CNAUI/beans/property/Properties.hpp"
#include "CNAUI/scene/control/DatePicker.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/control/ListView.hpp"
#include "CNAUI/scene/control/Spinner.hpp"
#include "CNAUI/scene/control/TableView.hpp"
#include "CNAUI/scene/control/TreeView.hpp"
#include "CNAUI/scene/control/skin/ListCellSkin.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/scene/text/Text.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::control;

class CssProperties : public cnaui::test::UiTest
{
protected:
    std::shared_ptr<ListView<std::string>> list, across;
    std::shared_ptr<TreeView<std::string>> tree;
    std::shared_ptr<TableView<std::string>> table;
    std::shared_ptr<shape::Rectangle> rect;
    static std::string sizes(Node& owner, const std::string& selector, bool width = false)
    {
        std::string text;
        int n = 0;
        for (const auto& cell : owner.lookupAll(selector))
        {
            if (n++ >= 2)
                break;
            text += std::format("{:.0f} ", width ? cell->getLayoutBounds().getWidth() : cell->getLayoutBounds().getHeight());
        }
        return text;
    }
    /// The sizes of the first two cells of the list, of the list that lies across, of the tree and of the rows and cells of the table.
    std::string with(const std::string& css)
    {
        list = std::make_shared<ListView<std::string>>();
        list->getItems().addAll({"a", "b", "c"});
        across = std::make_shared<ListView<std::string>>();
        across->getItems().addAll({"i", "i", "i"}); // narrow, so that the cell size decides
        across->setOrientation(cnaui::geometry::Orientation::HORIZONTAL);
        auto top = std::make_shared<TreeItem<std::string>>("root");
        top->getChildren().add(std::make_shared<TreeItem<std::string>>("child"));
        top->setExpanded(true);
        tree = std::make_shared<TreeView<std::string>>(top);
        table = std::make_shared<TableView<std::string>>();
        table->getItems().addAll({"a", "b"});
        auto column = std::make_shared<TableColumn<std::string, std::string>>("c");
        column->setCellValueFactory([](const auto& data) { return std::make_shared<cnaui::beans::property::StringProperty>(data.getValue()); });
        table->getColumns().add(column);
        rect = std::make_shared<shape::Rectangle>(40, 20);
        rect->getStyleClass().add("rect");
        auto root = std::make_shared<layout::HBox>(list, across, tree, table, rect);
        show(root, 1000, 300);
        if (!css.empty())
            scene->getStylesheets().add("data:text/css," + css);
        frame();
        frame();
        return "list " + sizes(*list, ".list-cell") + "| across " + sizes(*across, ".list-cell", true) + "| tree " + sizes(*tree, ".tree-cell") + "| rows " + sizes(*table, ".table-row-cell") +
               "| cells " + sizes(*table, ".table-row-cell > .table-cell");
    }
};

TEST_F(CssProperties, CellSizeLikeJavaFX)
{
    // Without a wish a cell is as large as what it shows: 22 with the font of the tests, as in JavaFX with that font.
    EXPECT_EQ(with(""), "list 22 22 | across 20 20 | tree 22 22 | rows 24 24 | cells 24 24 ");
    EXPECT_EQ(with(".list-cell { -fx-cell-size: 40px; } .tree-cell { -fx-cell-size: 36px; } .table-row-cell { -fx-cell-size: 50px; }"),
              "list 40 40 | across 40 40 | tree 22 22 | rows 50 50 | cells 50 50 ");
    EXPECT_EQ(with(".list-cell { -fx-cell-size: 24px; } .tree-cell { -fx-cell-size: 24px; } .table-row-cell { -fx-cell-size: 24px; }"),
              "list 22 22 | across 20 20 | tree 22 22 | rows 24 24 | cells 24 24 ");
    // A list cell is never smaller than its content, which is 22 high with the font of the tests and 24 with that of
    // JavaFX; a row of a table is.
    EXPECT_EQ(with(".list-cell { -fx-cell-size: 10px; } .tree-cell { -fx-cell-size: 10px; } .table-row-cell { -fx-cell-size: 10px; }").substr(0, 13), "list 22 22 | ");
    EXPECT_EQ(sizes(*table, ".table-row-cell"), "10 10 ");
    EXPECT_EQ(with(".list-cell { -fx-cell-size: 3em; -fx-padding: 10px; } .table-cell { -fx-cell-size: 60px; }"), "list 39 39 | across 39 39 | tree 22 22 | rows 24 24 | cells 24 24 ");
    EXPECT_EQ(with(".list-view { -fx-fixed-cell-size: 30px; } .list-cell { -fx-cell-size: 40px; }"), "list 30 30 | across 30 30 | tree 22 22 | rows 24 24 | cells 24 24 ");
    // The skin tells the size, as CellSkinBase of JavaFX does.
    (void)with(".list-cell { -fx-cell-size: 40px; }");
    const auto cell = std::dynamic_pointer_cast<ListCell<std::string>>(list->lookupAll(".list-cell").front());
    ASSERT_TRUE(cell);
    skin::ListCellSkin<std::string> skin(*cell);
    EXPECT_EQ(skin.getCellSize(), 40);
}

TEST_F(CssProperties, MoreThatAStyleSheetSets)
{
    (void)with(".rect { -fx-arc-width: 12; -fx-arc-height: 8px; }");
    EXPECT_EQ(rect->getArcWidth(), 12);
    EXPECT_EQ(rect->getArcHeight(), 8);
    auto picker = std::make_shared<DatePicker>();
    auto spinner = std::make_shared<Spinner<int>>(0, 10, 1);
    auto text = std::make_shared<text::Text>("t");
    text->getStyleClass().add("t");
    show(std::make_shared<layout::HBox>(picker, spinner, text), 600, 100);
    EXPECT_FALSE(picker->isShowWeekNumbers());
    EXPECT_EQ(spinner->getInitialDelay(), cnaui::util::Duration::millis(300));
    scene->getStylesheets().add("data:text/css,.date-picker { -fx-show-week-numbers: true; } .spinner { -fx-initial-delay: 500ms; -fx-repeat-delay: 0.1s; } .t { -fx-bounds-type: visual; }");
    frame();
    EXPECT_TRUE(picker->isShowWeekNumbers());
    EXPECT_EQ(spinner->getInitialDelay(), cnaui::util::Duration::millis(500));
    EXPECT_EQ(spinner->getRepeatDelay(), cnaui::util::Duration::millis(100));
    EXPECT_EQ(text->getBoundsType(), text::TextBoundsType::VISUAL);
}

// How lengths of style sheets become pixels, measured in JavaFX 21 with tools/javafx-probes/EmLab.java: lengths
// that depend on the font are rounded to tenths of a pixel, also the size of a font; the other units are exact.
TEST_F(CssProperties, LengthsLikeJavaFX)
{
    struct Case
    {
        const char* length;
        double at13, at20;
    };
    const Case cases[] = {{"0.333333em", 4.3, 6.7}, {"0.333em", 4.3, 6.7}, {"0.666667em", 8.7, 13.3}, {"0.25em", 3.3, 5.0},  {"0.05em", 0.7, 1.0},
                          {"0.04em", 0.5, 0.8},     {"1.167em", 15.2, 23.3}, {"2em", 26.0, 40.0},      {"1ex", 6.5, 10.0},    {"0.5ex", 3.3, 5.0},
                          {"3.26px", 3.26, 3.26},   {"3.25px", 3.25, 3.25},  {"3.24", 3.24, 3.24},     {"10pt", 40.0 / 3, 40.0 / 3}, {"0.1in", 9.6, 9.6},
                          {"1cm", 96 / 2.54, 96 / 2.54}, {"5mm", 5 * 96 / 25.4, 5 * 96 / 25.4}, {"1pc", 16, 16}, {"1.05em", 13.7, 21.0}, {"0.3846em", 5.0, 7.7},
                          {"0.38em", 4.9, 7.6},     {"-0.25em", -3.3, -5.0}};
    std::string css;
    int index = 0;
    for (const auto& c : cases)
        css += ".r" + std::to_string(index++) + " { -fx-padding: " + c.length + "; -fx-min-width: " + c.length + "; } ";
    css += ".big { -fx-font-size: 20px; } .f1 { -fx-font-size: 1.167em; } .f2 { -fx-font-size: 0.917em; } .f3 { -fx-font-size: 10pt; } .f4 { -fx-font-size: 133.3%; } "
           ".arc { -fx-arc-width: 0.333333em; -fx-stroke-width: 0.333333em; }";
    auto small = std::make_shared<layout::VBox>(), big = std::make_shared<layout::VBox>();
    big->getStyleClass().add("big");
    std::vector<std::shared_ptr<layout::Region>> at13, at20;
    for (int i = 0; i < index; ++i)
    {
        at13.push_back(std::make_shared<layout::Region>());
        at20.push_back(std::make_shared<layout::Region>());
        at13.back()->getStyleClass().add("r" + std::to_string(i));
        at20.back()->getStyleClass().add("r" + std::to_string(i));
        small->getChildren().add(at13.back());
        big->getChildren().add(at20.back());
    }
    std::vector<std::shared_ptr<Label>> fonts13, fonts20;
    for (const char* name : {"f1", "f2", "f3", "f4"})
    {
        fonts13.push_back(std::make_shared<Label>("x"));
        fonts20.push_back(std::make_shared<Label>("x"));
        fonts13.back()->getStyleClass().add(name);
        fonts20.back()->getStyleClass().add(name);
        small->getChildren().add(fonts13.back());
        big->getChildren().add(fonts20.back());
    }
    auto arc = std::make_shared<shape::Rectangle>(30, 30);
    arc->getStyleClass().add("arc");
    small->getChildren().add(arc);
    show(std::make_shared<layout::VBox>(small, big), 400, 600);
    scene->getStylesheets().add("data:text/css," + css);
    frame();
    for (int i = 0; i < index; ++i)
    {
        EXPECT_NEAR(at13[static_cast<std::size_t>(i)]->getPadding().getTop(), cases[i].at13, 1e-9) << cases[i].length;
        EXPECT_NEAR(at13[static_cast<std::size_t>(i)]->getMinWidth(), cases[i].at13, 1e-9) << cases[i].length;
        EXPECT_NEAR(at20[static_cast<std::size_t>(i)]->getPadding().getTop(), cases[i].at20, 1e-9) << cases[i].length << " in 20 pixels";
    }
    const double sizes13[] = {15.2, 11.9, 40.0 / 3, 17.329}, sizes20[] = {23.3, 18.3, 40.0 / 3, 26.66};
    for (std::size_t i = 0; i < 4; ++i)
    {
        EXPECT_NEAR(fonts13[i]->getFont().getSize(), sizes13[i], 1e-4) << "font " << i;
        EXPECT_NEAR(fonts20[i]->getFont().getSize(), sizes20[i], 1e-4) << "font " << i << " in 20 pixels";
    }
    EXPECT_NEAR(arc->getArcWidth(), 4.3, 1e-9);
    EXPECT_NEAR(arc->getStrokeWidth(), 4.3, 1e-9);
}

// JavaFX 21, tools/javafx-probes/OpaqueInsetsLab-fx.txt: -fx-opaque-insets sets the opaque insets of a region, one to four sizes.
TEST_F(CssProperties, OpaqueInsetsLikeJavaFX)
{
    const std::vector<std::string> styles{"", "-fx-opaque-insets: 2;", "-fx-opaque-insets: 1 2 3 4;", "-fx-opaque-insets: 1em;"};
    auto root = std::make_shared<cnaui::scene::layout::VBox>();
    root->setStyle("-fx-font-size: 13px;");
    for (const auto& style : styles)
    {
        auto region = std::make_shared<cnaui::scene::layout::Region>();
        region->setStyle(style);
        root->getChildren().add(region);
    }
    show(root, 100, 100);
    std::vector<std::string> got;
    for (const auto& child : root->getChildren())
    {
        const auto& insets = static_cast<cnaui::scene::layout::Region&>(*child).getOpaqueInsets();
        got.push_back(insets ? insets->toString() : "null");
    }
    EXPECT_EQ(got, (std::vector<std::string>{"null", "Insets [top=2.0, right=2.0, bottom=2.0, left=2.0]", "Insets [top=1.0, right=2.0, bottom=3.0, left=4.0]",
                                              "Insets [top=13.0, right=13.0, bottom=13.0, left=13.0]"}));
}
