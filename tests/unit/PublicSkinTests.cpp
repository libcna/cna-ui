// SPDX-License-Identifier: MIT
#include <gtest/gtest.h>

#include "CNAUI/scene/control/skin/ButtonSkin.hpp"
#include "CNAUI/scene/control/skin/CheckBoxSkin.hpp"
#include "CNAUI/scene/control/skin/DateCellSkin.hpp"
#include "CNAUI/scene/control/skin/HyperlinkSkin.hpp"
#include "CNAUI/scene/control/skin/LabelSkin.hpp"
#include "CNAUI/scene/control/skin/ListCellSkin.hpp"
#include "CNAUI/scene/control/skin/ListViewSkin.hpp"
#include "CNAUI/scene/control/skin/ScrollPaneSkin.hpp"
#include "CNAUI/scene/control/skin/SliderSkin.hpp"
#include "CNAUI/scene/control/skin/TableCellSkin.hpp"
#include "CNAUI/scene/control/skin/TableRowSkin.hpp"
#include "CNAUI/scene/control/skin/TableViewSkin.hpp"
#include "CNAUI/scene/control/skin/TextFieldSkin.hpp"
#include "CNAUI/scene/control/skin/TreeTableCellSkin.hpp"
#include "CNAUI/scene/control/skin/TreeTableRowSkin.hpp"
#include "CNAUI/scene/control/skin/TreeTableViewSkin.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "../support/UiFixture.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::control;
using cnaui::scene::layout::VBox;

namespace
{
    using PublicSkins = cnaui::test::UiTest;

    /// As in JavaFX: the usual slider with something behind it.
    class MarkedSliderSkin : public skin::SliderSkin
    {
    public:
        explicit MarkedSliderSkin(Slider& slider) : SliderSkin(slider), mark(std::make_shared<shape::Rectangle>(4, 4)) { getChildren().add(0, mark); }
        [[nodiscard]] double computePrefHeight(double w, double t, double r, double b, double l) const override { return SliderSkin::computePrefHeight(w, t, r, b, l) + 10; }
        void layoutChildren(double x, double y, double w, double h) override
        {
            SliderSkin::layoutChildren(x, y + 10, w, h - 10);
            mark->setX(x + w / 2);
        }
        std::shared_ptr<shape::Rectangle> mark;
    };
}

TEST_F(PublicSkins, CanBeDerivedFrom)
{
    auto plain = std::make_shared<Slider>(0, 100, 50), marked = std::make_shared<Slider>(0, 100, 50);
    const auto own = std::make_shared<MarkedSliderSkin>(*marked);
    marked->setSkin(own);
    show(std::make_shared<VBox>(plain, marked));
    EXPECT_NE(std::dynamic_pointer_cast<skin::SliderSkin>(plain->getSkin()), nullptr);
    EXPECT_EQ(marked->getHeight(), plain->getHeight() + 10);
    EXPECT_EQ(own->mark->getParent(), marked.get());
    EXPECT_NEAR(own->mark->getX(), marked->getWidth() / 2, 10);
    // It still works as a slider.
    const auto end = marked->localToScene(cnaui::geometry::Point2D(marked->getWidth() - 3, 10 + plain->getHeight() / 2));
    click(end);
    EXPECT_GT(marked->getValue(), 90);
}

TEST_F(PublicSkins, CanBeReplacedWhileShown)
{
    auto slider = std::make_shared<Slider>(0, 100, 50);
    show(std::make_shared<VBox>(slider));
    const auto before = slider->getChildrenUnmodifiable().size();
    slider->setSkin(std::make_shared<skin::SliderSkin>(*slider));
    frame();
    EXPECT_EQ(slider->getChildrenUnmodifiable().size(), before);
    slider->setSkin(std::make_shared<MarkedSliderSkin>(*slider));
    frame();
    EXPECT_EQ(slider->getChildrenUnmodifiable().size(), before + 1);
    const auto at = slider->localToScene(cnaui::geometry::Point2D(3, 10 + (slider->getHeight() - 10) / 2));
    click(at);
    EXPECT_LT(slider->getValue(), 10);
    slider->setValue(100);
    frame();
}

TEST_F(PublicSkins, LettersArriveAfterReplacingTheSkin)
{
    auto field = std::make_shared<TextField>("a");
    show(std::make_shared<VBox>(field));
    field->setSkin(std::make_shared<skin::TextFieldSkin>(*field));
    frame();
    field->requestFocus();
    field->end();
    type("bc");
    EXPECT_EQ(field->getText(), "abc");
}

TEST_F(PublicSkins, LabelsLetTheMouseThrough)
{
    auto label = std::make_shared<Label>("text");
    auto box = std::make_shared<VBox>(label);
    int presses = 0;
    box->setOnMousePressed([&](input::MouseEvent&) { ++presses; });
    show(box);
    click({5, 5});
    EXPECT_EQ(presses, 1);
}

TEST_F(PublicSkins, ScrollPaneGivesItsBars)
{
    auto pane = std::make_shared<ScrollPane>();
    pane->setContent(std::make_shared<shape::Rectangle>(1000, 1000));
    pane->setPrefSize(100, 100);
    show(std::make_shared<VBox>(pane));
    const auto own = std::dynamic_pointer_cast<skin::ScrollPaneSkin>(pane->getSkin());
    ASSERT_NE(own, nullptr);
    pane->setVvalue(0.5);
    EXPECT_EQ(own->getVerticalScrollBar().getValue(), 0.5);
    EXPECT_EQ(own->getHorizontalScrollBar().getOrientation(), cnaui::geometry::Orientation::HORIZONTAL);
}

TEST_F(PublicSkins, TablesAndCells)
{
    using Item = std::string;
    auto table = std::make_shared<TableView<Item>>();
    auto column = std::make_shared<TableColumn<Item, std::string>>("A");
    column->setCellValueFactory([](const auto& features) { return std::make_shared<cnaui::beans::property::SimpleStringProperty>(features.getValue()); });
    int cells = 0;
    column->setCellFactory([&](TableColumn<Item, std::string>&) {
        struct Cell : TableCell<Item, std::string>
        {
            void updateItem(const std::string& item, bool empty) override
            {
                TableCell::updateItem(item, empty);
                setText(empty ? "" : item);
            }
        };
        auto cell = std::make_shared<Cell>();
        cell->setSkin(std::make_shared<skin::TableCellSkin<Item, std::string>>(*cell));
        ++cells;
        return cell;
    });
    table->getColumns().add(column);
    table->getItems().addAll("one", "two");
    table->setSkin(std::make_shared<skin::TableViewSkin<Item>>(*table));
    table->setRowFactory([](TableView<Item>&) {
        auto row = std::make_shared<TableRow<Item>>();
        row->setSkin(std::make_shared<skin::TableRowSkin<Item>>(*row));
        return row;
    });
    show(std::make_shared<VBox>(table), 300, 300);
    EXPECT_GT(cells, 0);
    table->getSelectionModel()->select(1);
    table->scrollTo(1);
    frame();
    EXPECT_EQ(table->getSelectionModel()->getSelectedItem(), "two");
}
