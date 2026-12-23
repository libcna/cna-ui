// SPDX-License-Identifier: MIT
// Properties that a style sheet sets, measured in JavaFX 21 with ~/deps/cnaui-javafx-probes/CellSizeLab.java:
// -fx-cell-size makes the cells of a list at least that large and the rows of a table exactly that high, and leaves the
// cells of trees and tables alone; a fixed cell size wins.
#include "UiFixture.hpp"

#include <format>

#include "CNAUI/beans/property/Properties.hpp"
#include "CNAUI/scene/control/DatePicker.hpp"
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
    EXPECT_EQ(with(""), "list 24 24 | across 24 24 | tree 24 24 | rows 24 24 | cells 24 24 ");
    EXPECT_EQ(with(".list-cell { -fx-cell-size: 40px; } .tree-cell { -fx-cell-size: 36px; } .table-row-cell { -fx-cell-size: 50px; }"),
              "list 40 40 | across 40 40 | tree 24 24 | rows 50 50 | cells 50 50 ");
    EXPECT_EQ(with(".list-cell { -fx-cell-size: 24px; } .tree-cell { -fx-cell-size: 24px; } .table-row-cell { -fx-cell-size: 24px; }"),
              "list 24 24 | across 24 24 | tree 24 24 | rows 24 24 | cells 24 24 ");
    // A list cell is never smaller than its content, which is 22 high with the font of the tests and 24 with that of
    // JavaFX; a row of a table is.
    EXPECT_EQ(with(".list-cell { -fx-cell-size: 10px; } .tree-cell { -fx-cell-size: 10px; } .table-row-cell { -fx-cell-size: 10px; }").substr(0, 13), "list 22 22 | ");
    EXPECT_EQ(sizes(*table, ".table-row-cell"), "10 10 ");
    EXPECT_EQ(with(".list-cell { -fx-cell-size: 3em; -fx-padding: 10px; } .table-cell { -fx-cell-size: 60px; }"), "list 39 39 | across 39 39 | tree 24 24 | rows 24 24 | cells 24 24 ");
    EXPECT_EQ(with(".list-view { -fx-fixed-cell-size: 30px; } .list-cell { -fx-cell-size: 40px; }"), "list 30 30 | across 30 30 | tree 24 24 | rows 24 24 | cells 24 24 ");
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
