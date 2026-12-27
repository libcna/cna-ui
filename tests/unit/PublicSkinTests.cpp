// SPDX-License-Identifier: MIT
#include <gtest/gtest.h>

#include <format>
#include <tuple>

#include "CNAUI/scene/control/skin/ButtonSkin.hpp"
#include "CNAUI/scene/control/skin/CheckBoxSkin.hpp"
#include "CNAUI/scene/control/skin/ContextMenuSkin.hpp"
#include "CNAUI/scene/control/skin/DateCellSkin.hpp"
#include "CNAUI/scene/control/skin/HyperlinkSkin.hpp"
#include "CNAUI/scene/control/skin/LabelSkin.hpp"
#include "CNAUI/scene/control/skin/ListCellSkin.hpp"
#include "CNAUI/scene/control/skin/ListViewSkin.hpp"
#include "CNAUI/scene/control/skin/MenuBarSkin.hpp"
#include "CNAUI/scene/control/skin/ScrollPaneSkin.hpp"
#include "CNAUI/scene/control/skin/SliderSkin.hpp"
#include "CNAUI/scene/control/skin/TableCellSkin.hpp"
#include "CNAUI/scene/control/skin/TableRowSkin.hpp"
#include "CNAUI/scene/control/skin/TableViewSkin.hpp"
#include "CNAUI/scene/control/skin/TextAreaSkin.hpp"
#include "CNAUI/scene/control/skin/VirtualFlow.hpp"
#include "CNAUI/scene/control/skin/TextFieldSkin.hpp"
#include "CNAUI/scene/control/skin/TooltipSkin.hpp"
#include "CNAUI/scene/control/skin/TreeTableCellSkin.hpp"
#include "CNAUI/scene/control/skin/TreeTableRowSkin.hpp"
#include "CNAUI/scene/control/skin/TreeTableViewSkin.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/text/Text.hpp"
#include "CNAUI/scene/shape/Arc.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/detail/UiThread.hpp"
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

namespace
{
    class NodeSkin final : public PopupSkin
    {
    public:
        NodeSkin(PopupControl& control, NodePtr node, int* disposed = nullptr) : PopupSkin(control), node_(std::move(node)), disposed_(disposed) {}
        [[nodiscard]] NodePtr getNode() const override { return node_; }
        void dispose() override
        {
            if (disposed_ != nullptr)
                ++*disposed_;
        }

    private:
        NodePtr node_;
        int* disposed_;
    };
}

TEST_F(PublicSkins, PopupsHaveSkinsOfTheirOwn)
{
    auto root = std::make_shared<layout::VBox>();
    show(root);
    PopupControl popup;
    EXPECT_EQ(popup.getSkin(), nullptr);
    EXPECT_EQ(popup.getPrefWidth(), PopupControl::USE_COMPUTED_SIZE);
    EXPECT_EQ(popup.prefWidth(-1), 0);
    int disposed = 0;
    auto content = std::make_shared<shape::Rectangle>(50, 20);
    popup.setSkin(std::make_shared<NodeSkin>(popup, content, &disposed));
    EXPECT_EQ(popup.prefWidth(-1), 50);
    popup.getStyleClass().add("mine");
    popup.setStyle("-fx-padding: 5");
    popup.setId("popup");
    popup.show(*root, 10, 10);
    frame();
    EXPECT_EQ(popup.getWidth(), 60);
    EXPECT_EQ(popup.getHeight(), 30);
    EXPECT_EQ(popup.getScene()->lookup("#popup"), popup.getStyleableNode()->shared_from_this());
    EXPECT_EQ(popup.getScene()->lookup(".mine"), popup.getStyleableNode()->shared_from_this());
    popup.hide();
    popup.setPrefSize(200, 100);
    EXPECT_EQ(popup.prefWidth(-1), 200);
    popup.show(*root, 10, 10);
    EXPECT_EQ(popup.getWidth(), 200);
    popup.setSkin(nullptr);
    EXPECT_EQ(disposed, 1);
    EXPECT_EQ(content->getScene(), nullptr);
}

TEST_F(PublicSkins, MenusAndTooltipsCanGetAnotherSkin)
{
    auto root = std::make_shared<layout::VBox>();
    show(root);
    Tooltip tip("A hint");
    tip.setStyle("-fx-padding: 0");
    tip.show(*root, 10, 10);
    frame();
    ASSERT_NE(std::dynamic_pointer_cast<skin::TooltipSkin>(tip.getSkin()), nullptr);
    EXPECT_EQ(tip.getSkin()->getNode().get(), tip.getStyleableNode());
    tip.hide();
    tip.setSkin(std::make_shared<NodeSkin>(tip, std::make_shared<shape::Rectangle>(70, 20)));
    tip.show(*root, 10, 10);
    frame();
    EXPECT_EQ(tip.getWidth(), 70);
    const auto& classes = tip.getStyleableNode()->getStyleClass();
    EXPECT_TRUE(classes.contains("tooltip") && classes.contains("root"));
    tip.setSkin(std::make_shared<skin::TooltipSkin>(tip));
    EXPECT_NE(dynamic_cast<Label*>(tip.getStyleableNode()), nullptr);

    ContextMenu menu(std::make_shared<MenuItem>("One"));
    menu.setMinWidth(150);
    menu.show(*root, 10, 10);
    frame();
    EXPECT_EQ(menu.getWidth(), 150);
    EXPECT_NE(std::dynamic_pointer_cast<skin::ContextMenuSkin>(menu.getSkin()), nullptr);
    const double height = menu.getHeight();
    menu.getItems().add(std::make_shared<MenuItem>("Another item that is much longer than the first one"));
    frame();
    EXPECT_GT(menu.getWidth(), 200); // a popup grows with its content
    EXPECT_GT(menu.getHeight(), height);
}

TEST_F(PublicSkins, MenuBarsPlaceTheirMenus)
{
    auto bar = std::make_shared<MenuBar>();
    bar->getMenus().addAll(std::make_shared<Menu>("A"), std::make_shared<Menu>("B"));
    show(std::make_shared<cnaui::scene::layout::VBox>(bar), 400, 200);
    const auto skin = std::dynamic_pointer_cast<skin::MenuBarSkin>(bar->getSkin());
    ASSERT_TRUE(skin);
    const auto titles = [&] {
        std::vector<double> x; // in the bar: the titles stand in a container, as in JavaFX
        const auto container = std::dynamic_pointer_cast<cnaui::scene::Parent>(bar->lookup(".container"));
        if (container)
            for (const auto& child : container->getChildrenUnmodifiable())
                x.push_back(container->getLayoutX() + child->getLayoutX());
        return x;
    };
    const auto before = titles();
    ASSERT_EQ(before.size(), 2U);
    skin->setSpacing(10);
    frame();
    EXPECT_NEAR(titles()[1] - before[1], 8, 0.01); // from the 2 of the style sheet, which are those of JavaFX, to 10
    skin->setContainerAlignment(cnaui::geometry::Pos::TOP_RIGHT);
    frame();
    EXPECT_GT(titles()[0], 200);
    EXPECT_NEAR(titles()[1] - titles()[0], before[1] - before[0] + 8, 0.01);
}

TEST_F(PublicSkins, TextSkinsTellWhereCharactersAre)
{
    auto field = std::make_shared<TextField>("hello");
    auto area = std::make_shared<TextArea>("one\ntwo");
    show(std::make_shared<VBox>(field, area), 400, 300);
    const auto one = std::dynamic_pointer_cast<skin::TextFieldSkin>(field->getSkin());
    const auto box = one->getCharacterBounds(2);
    EXPECT_GT(box.getWidth(), 1);
    const auto hit = one->getIndex(box.getMinX() + 1, box.getMinY() + 2);
    EXPECT_EQ(hit.getCharIndex(), 2);
    EXPECT_TRUE(hit.isLeading());
    one->positionCaret(hit, false);
    EXPECT_EQ(field->getCaretPosition(), 2);
    one->positionCaret(one->getIndex(box.getMaxX() + 1, box.getMinY() + 2), true);
    EXPECT_EQ(field->getSelectedText(), "l");
    one->deleteChar(false);
    EXPECT_EQ(field->getText(), "helo");
    const auto two = std::dynamic_pointer_cast<skin::TextAreaSkin>(area->getSkin());
    EXPECT_GT(two->getCharacterBounds(4).getMinY(), two->getCharacterBounds(0).getMinY());
    area->positionCaret(5);
    frame();
    EXPECT_NEAR(two->getCaretBounds().getMinX(), two->getCharacterBounds(5).getMinX(), 0.01);
    EXPECT_NEAR(two->getMenuPosition().getY(), two->getCaretBounds().getMaxY(), 0.01);
}

TEST_F(PublicSkins, FlowsScrollToAPositionAndByDragging)
{
    auto flow = std::make_shared<skin::VirtualFlow>();
    flow->setCellFactory([] { return std::make_shared<ListCell<std::string>>(); });
    flow->setFixedCellSize(20);
    flow->setCellCount(100);
    flow->setPrefHeight(100);
    show(std::make_shared<VBox>(flow), 200, 200);
    frame();
    EXPECT_EQ(flow->getPosition(), 0);
    flow->scrollToBottom(50);
    frame();
    EXPECT_EQ(flow->getLastVisibleCellWithinViewport()->getIndex(), 50);
    EXPECT_EQ(flow->getFirstVisibleCellWithinViewport()->getIndex(), 46);
    flow->setPosition(1);
    frame();
    EXPECT_EQ(flow->getLastVisibleCell()->getIndex(), 99);
    flow->scrollToTop(10);
    frame();
    drag({50, 90}, {50, 50});
    frame();
    EXPECT_EQ(flow->getFirstVisibleCell()->getIndex(), 10); // not pannable
    flow->setPannable(true);
    drag({50, 90}, {50, 50});
    frame();
    EXPECT_EQ(flow->getFirstVisibleCell()->getIndex(), 12);
}

TEST_F(PublicSkins, RowsOfTreeTablesHaveTheIndent)
{
    using S = std::string;
    auto root = std::make_shared<TreeItem<S>>("root");
    root->getChildren().add(std::make_shared<TreeItem<S>>("leaf"));
    root->setExpanded(true);
    auto table = std::make_shared<TreeTableView<S>>(root);
    auto column = std::make_shared<TreeTableColumn<S, S>>("Name");
    column->setCellValueFactory([](auto& data) { return data.getValue()->getValue(); });
    column->setPrefWidth(200);
    table->getColumns().add(column);
    table->setStyle("-fx-font-size: 10;");
    show(std::make_shared<VBox>(table), 300, 200);
    const auto textAt = [&] {
        double x = 0;
        const std::function<void(const Node&)> visit = [&](const Node& node) {
            if (const auto* text = dynamic_cast<const text::Text*>(&node); text != nullptr && text->getText() == "leaf")
                x = text->localToScene(text->getLayoutBounds()).getMinX();
            if (const auto* parent = dynamic_cast<const Parent*>(&node))
                for (const auto& child : parent->getChildrenUnmodifiable())
                    visit(*child);
        };
        visit(*table);
        return x;
    };
    const double before = textAt();
    EXPECT_GT(before, 0);
    scene->getStylesheets().add("data:text/css,.tree-table-row-cell{-fx-indent:40;}");
    frame();
    EXPECT_NEAR(textAt() - before, 30, 0.5); // 1em is 10
}

#include "CNAUI/scene/control/Accordion.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/ComboBox.hpp"
#include "CNAUI/scene/control/DatePicker.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/control/ListView.hpp"
#include "CNAUI/scene/control/Spinner.hpp"
#include "CNAUI/scene/control/TableView.hpp"
#include "CNAUI/scene/control/TextField.hpp"
#include "CNAUI/scene/control/TitledPane.hpp"
#include "CNAUI/scene/control/TreeView.hpp"
#include "CNAUI/scene/layout/VBox.hpp"

// Measured in JavaFX 21 with the font DejaVu Sans at 13 pixels, which is CNAUI's default. Text has whole pixels of
// height there, lists and tables have the golden ratio, a spinner is as wide as a text field.
TEST_F(PublicSkins, DefaultSizesAreThoseOfJavaFX)
{
    using namespace cnaui::scene::control;
    const auto button = std::make_shared<cnaui::scene::control::Button>("OK");
    const auto label = std::make_shared<Label>("Label");
    const auto field = std::make_shared<TextField>();
    const auto spinner = std::make_shared<Spinner<int>>(0, 10, 5);
    const auto list = std::make_shared<ListView<std::string>>();
    const auto table = std::make_shared<TableView<std::string>>();
    const auto tree = std::make_shared<TreeView<std::string>>();
    const auto titled = std::make_shared<TitledPane>("Title", std::make_shared<Label>("content"));
    const auto accordion = std::make_shared<Accordion>(std::make_shared<TitledPane>("Title", std::make_shared<Label>("content")));
    show(std::make_shared<cnaui::scene::layout::VBox>(button, label, field, spinner, list, table, tree, titled, accordion), 600, 2000);
    frame();
    EXPECT_NEAR(button->prefWidth(-1), 36.76, 0.01);
    EXPECT_EQ(button->prefHeight(-1), 24);
    EXPECT_NEAR(label->prefWidth(-1), 35.07, 0.01);
    EXPECT_EQ(label->prefHeight(-1), 16);
    EXPECT_NEAR(field->prefWidth(-1), 170.25, 1);
    EXPECT_EQ(field->prefHeight(-1), 24);
    EXPECT_EQ(spinner->prefWidth(-1), field->prefWidth(-1));
    EXPECT_EQ(spinner->prefHeight(-1), 24);
    for (const cnaui::scene::Node* each : {static_cast<const cnaui::scene::Node*>(list.get()), static_cast<const cnaui::scene::Node*>(table.get()), static_cast<const cnaui::scene::Node*>(tree.get())})
    {
        EXPECT_NEAR(each->prefWidth(-1), 247.21, 0.01);
        EXPECT_EQ(each->prefHeight(-1), 400);
    }
    const auto date = std::make_shared<DatePicker>();
    const auto combo = std::make_shared<ComboBox<std::string>>(cnaui::collections::FXCollections::observableArrayList<std::string>("One", "Two", "Three"));
    combo->setValue("One");
    show(std::make_shared<cnaui::scene::layout::VBox>(date, combo, titled, accordion), 600, 400);
    frame();
    EXPECT_NEAR(date->prefWidth(-1), 197.25, 2);
    EXPECT_NEAR(combo->prefWidth(-1), 86, 3);
    EXPECT_EQ(titled->prefHeight(-1), 41);
    EXPECT_EQ(accordion->prefHeight(-1), 24);
}

#include <array>
#include <cstdio>
#include <map>
#include "CNAUI/scene/control/ButtonBar.hpp"
#include "CNAUI/scene/control/CheckBox.hpp"
#include "CNAUI/scene/control/ChoiceBox.hpp"
#include "CNAUI/scene/control/ColorPicker.hpp"
#include "CNAUI/scene/control/Hyperlink.hpp"
#include "CNAUI/scene/control/MenuBar.hpp"
#include "CNAUI/scene/control/MenuButton.hpp"
#include "CNAUI/scene/control/Pagination.hpp"
#include "CNAUI/scene/control/PasswordField.hpp"
#include "CNAUI/scene/control/ProgressBar.hpp"
#include "CNAUI/scene/control/ProgressIndicator.hpp"
#include "CNAUI/scene/control/RadioButton.hpp"
#include "CNAUI/scene/control/ScrollBar.hpp"
#include "CNAUI/scene/control/ScrollPane.hpp"
#include "CNAUI/scene/control/Separator.hpp"
#include "CNAUI/scene/control/Slider.hpp"
#include "CNAUI/scene/control/cell/TextFieldListCell.hpp"
#include "CNAUI/detail/JavaFormat.hpp"
#include "CNAUI/scene/control/SplitMenuButton.hpp"
#include "CNAUI/scene/control/SplitPane.hpp"
#include "CNAUI/scene/control/TabPane.hpp"
#include "CNAUI/scene/control/TextArea.hpp"
#include "CNAUI/scene/control/ToggleButton.hpp"
#include "CNAUI/scene/control/Tooltip.hpp"
#include "CNAUI/scene/control/ToolBar.hpp"
#include "CNAUI/scene/layout/HBox.hpp"

// Not a test: prints the default sizes of the controls in the format of tools/javafx-probes/ProbeSizes.java, to
// compare the two side by side. Run it with --gtest_also_run_disabled_tests --gtest_filter=*PrintDefaultSizes.
namespace
{
    using Measured = std::vector<std::pair<std::string, std::shared_ptr<cnaui::scene::control::Control>>>;
    /// The controls whose sizes tools/javafx-probes/ProbeSizes.java measures in JavaFX, with the same names.
    Measured measuredControls()
    {
    using namespace cnaui::scene::control;
    using cnaui::collections::FXCollections;
    using Push = cnaui::scene::control::Button;
    std::vector<std::pair<std::string, std::shared_ptr<Control>>> c;
    const auto put = [&](const char* name, std::shared_ptr<Control> control) { c.emplace_back(name, std::move(control)); };
    const auto label = [](const char* text) { return std::make_shared<Label>(text); };
    put("Button OK", std::make_shared<Push>("OK"));
    put("Button Cancel", std::make_shared<Push>("Cancel"));
    put("ToggleButton", std::make_shared<ToggleButton>("Toggle"));
    put("CheckBox", std::make_shared<CheckBox>("Check"));
    put("RadioButton", std::make_shared<RadioButton>("Radio"));
    put("Label", label("Label"));
    put("Hyperlink", std::make_shared<Hyperlink>("link"));
    put("TextField", std::make_shared<TextField>());
    put("PasswordField", std::make_shared<PasswordField>());
    put("TextArea", std::make_shared<TextArea>());
    put("Spinner", std::make_shared<Spinner<int>>(0, 10, 5));
    put("ComboBox empty", std::make_shared<ComboBox<std::string>>());
    auto filled = std::make_shared<ComboBox<std::string>>(FXCollections::observableArrayList<std::string>("One", "Two", "Three"));
    filled->setValue("One");
    put("ComboBox items", filled);
    auto editable = std::make_shared<ComboBox<std::string>>(FXCollections::observableArrayList<std::string>("One", "Two", "Three"));
    editable->setEditable(true);
    put("ComboBox editable", editable);
    auto choice = std::make_shared<ChoiceBox<std::string>>(FXCollections::observableArrayList<std::string>("One", "Two", "Three"));
    choice->setValue("One");
    put("ChoiceBox", choice);
    put("DatePicker", std::make_shared<DatePicker>());
    put("ColorPicker", std::make_shared<ColorPicker>());
    put("Slider", std::make_shared<Slider>());
    auto upright = std::make_shared<Slider>();
    upright->setOrientation(cnaui::geometry::Orientation::VERTICAL);
    put("Slider vertical", upright);
    put("ProgressBar", std::make_shared<ProgressBar>(0.5));
    put("ProgressIndicator", std::make_shared<ProgressIndicator>(0.5));
    put("ProgressIndicator indeterminate", std::make_shared<ProgressIndicator>());
    put("ScrollBar", std::make_shared<ScrollBar>());
    put("Separator", std::make_shared<Separator>());
    put("MenuButton", std::make_shared<MenuButton>("Menu"));
    put("SplitMenuButton", std::make_shared<SplitMenuButton>());
    put("ListView", std::make_shared<ListView<std::string>>());
    put("TableView", std::make_shared<TableView<std::string>>());
    put("TreeView", std::make_shared<TreeView<std::string>>());
    put("TabPane", std::make_shared<TabPane>(std::make_shared<Tab>("Tab", label("content"))));
    put("TitledPane", std::make_shared<TitledPane>("Title", label("content")));
    put("Accordion", std::make_shared<Accordion>(std::make_shared<TitledPane>("Title", label("content"))));
    put("ToolBar", std::make_shared<ToolBar>(std::make_shared<Push>("OK")));
    put("MenuBar", std::make_shared<MenuBar>(std::make_shared<Menu>("File")));
    put("Pagination", std::make_shared<Pagination>(5));
    put("ButtonBar", std::make_shared<ButtonBar>());
    put("ScrollPane", std::make_shared<ScrollPane>(label("content")));
    put("SplitPane", std::make_shared<SplitPane>(label("a"), label("b")));
    auto wide = std::make_shared<TextField>();
    wide->setPrefColumnCount(20);
    put("Tooltip-less TextField 20", wide);
        return c;
    }
    // What ProbeSizes.java prints with JavaFX 21 and the font DejaVu Sans 13, which is that of the tests. The width of a
    // ChoiceBox depends on JavaFX's default font too, which measures its menu: 74 where that is DejaVu Sans as here (the
    // hosted machine of 2026-12-23), 72 with the default font of the machine where the rest was measured.
    const char* const SIZES_OF_JAVAFX = R"fx(
Button OK                          pref   36.76 x   24.00  min   30.40 x   24.00
Button Cancel                      pref   62.04 x   24.00  min   30.40 x   24.00
ToggleButton                       pref   62.01 x   24.00  min   30.40 x   24.00
CheckBox                           pref   63.99 x   17.50  min   36.40 x   17.50
RadioButton                        pref   60.82 x   17.20  min   36.40 x   17.20
Label                              pref   35.07 x   16.00  min   12.40 x   16.00
Hyperlink                          pref   30.99 x   22.00  min   20.40 x   22.00
TextField                          pref  170.25 x   24.00  min   16.00 x   24.00
PasswordField                      pref  170.25 x   24.00  min   16.00 x   24.00
TextArea                           pref  546.16 x  173.33  min   44.85 x   37.13
Spinner                            pref  170.25 x   24.00  min   16.00 x   24.00
ComboBox empty                     pref   50.00 x   24.00  min   50.00 x   24.00
ComboBox items                     pref   86.00 x   24.00  min   50.00 x   24.00
ComboBox editable                  pref  198.00 x   24.00  min   50.00 x   24.00
ChoiceBox                          pref   74.00 x   24.00  min   48.10 x   24.00
DatePicker                         pref  197.25 x   24.00  min   50.00 x   24.00
ColorPicker                        pref  144.72 x   24.00  min   17.70 x   18.00
Slider                             pref  140.00 x   15.20  min   45.60 x   15.20
Slider vertical                    pref   15.20 x  140.00  min   15.20 x   45.60
ProgressBar                        pref  100.00 x   19.60  min    0.00 x    0.00
ProgressIndicator                  pref   31.31 x   41.00  min    0.00 x    0.00
ProgressIndicator indeterminate    pref   51.96 x   52.73  min    0.00 x    0.00
ScrollBar                          pref  100.00 x   15.00  min   52.00 x   15.00
Separator                          pref   10.00 x    3.00  min   10.00 x    3.00
MenuButton                         pref   71.69 x   24.00  min   48.40 x   24.00
SplitMenuButton                    pref   45.00 x   24.00  min   45.00 x   24.00
ListView                           pref  247.21 x  400.00  min    2.00 x    2.00
TableView                          pref  247.21 x  400.00  min   16.00 x   43.00
TreeView                           pref  247.21 x  400.00  min    2.00 x    2.00
TabPane                            pref   80.00 x   47.00  min    0.00 x    0.00
TitledPane                         pref   66.00 x   41.00  min   66.00 x   41.00
Accordion                          pref   66.00 x   24.00  min   66.00 x   24.00
ToolBar                            pref   51.00 x   34.00  min   24.00 x   34.00
MenuBar                            pref   59.00 x   27.00  min   49.00 x   27.00
Pagination                         pref  166.00 x   46.00  min   70.00 x   46.00
ButtonBar                          pref    0.00 x    0.00  min    0.00 x    0.00
ScrollPane                         pref   51.77 x   18.00  min   36.00 x   36.00
SplitPane                          pref   25.00 x   18.00  min   25.00 x   18.00
Tooltip-less TextField 20          pref  273.08 x   24.00  min   16.00 x   24.00
)fx";
}

// JavaFX 21, tools/javafx-probes/ChoiceWidthLab.java (choicewidth-fx.txt), on a machine whose default font of JavaFX is
// DejaVu Sans: a choice box is as wide as the text of its value with the button, or as the menu of its items measured with
// the default font, whichever is wider; it can become as narrow as that text cut to its dots with the button; without
// items it wants 50 at every font.
TEST_F(PublicSkins, ChoiceBoxSizesLikeJavaFX)
{
    const char* const javafx = R"fx(font 9 empty min 24.00 x 17.00 pref 50.00 x 17.00 | no value min 24.00 x 17.00 pref 74.00 x 17.00 | One min 32.58 x 17.00 pref 74.00 x 17.00 | Three min 32.58 x 17.00 pref 74.00 x 17.00
font 9 wide item min 32.58 x 17.00 pref 155.00 x 17.00 | short items min 29.52 x 17.00 pref 45.00 x 17.00 | long value min 32.58 x 17.00 pref 155.00 x 17.00
font 9 parts of null: padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | label min 12.00 x 17.00 pref 12.00 x 17.00 padding Insets [top=3.0, right=6.0, bottom=3.0, left=6.0] | open-button min 12.00 x 12.00 pref 12.00 x 12.00 padding Insets [top=4.5, right=6.0, bottom=4.5, left=0.0] | arrow min 6.00 x 3.00 pref 6.00 x 3.00 padding Insets [top=1.5, right=3.0, bottom=1.5, left=3.0]
font 9 parts of One: padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | label min 20.58 x 17.00 pref 30.33 x 17.00 padding Insets [top=3.0, right=6.0, bottom=3.0, left=6.0] | open-button min 12.00 x 12.00 pref 12.00 x 12.00 padding Insets [top=4.5, right=6.0, bottom=4.5, left=0.0] | arrow min 6.00 x 3.00 pref 6.00 x 3.00 padding Insets [top=1.5, right=3.0, bottom=1.5, left=3.0]
font 9 parts of Three: padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | label min 20.58 x 17.00 pref 37.98 x 17.00 padding Insets [top=3.0, right=6.0, bottom=3.0, left=6.0] | open-button min 12.00 x 12.00 pref 12.00 x 12.00 padding Insets [top=4.5, right=6.0, bottom=4.5, left=0.0] | arrow min 6.00 x 3.00 pref 6.00 x 3.00 padding Insets [top=1.5, right=3.0, bottom=1.5, left=3.0]
font 13 empty min 35.70 x 24.00 pref 50.00 x 24.00 | no value min 35.70 x 24.00 pref 74.00 x 24.00 | One min 48.10 x 24.00 pref 74.00 x 24.00 | Three min 48.10 x 24.00 pref 74.00 x 24.00
font 13 wide item min 48.10 x 24.00 pref 155.00 x 24.00 | short items min 43.67 x 24.00 pref 45.00 x 24.00 | long value min 48.10 x 24.00 pref 155.00 x 24.00
font 13 parts of null: padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | label min 18.00 x 24.00 pref 18.00 x 24.00 padding Insets [top=4.3, right=8.7, bottom=4.3, left=8.7] | open-button min 17.70 x 18.00 pref 17.70 x 18.00 padding Insets [top=6.5, right=8.7, bottom=6.5, left=0.0] | arrow min 8.60 x 4.40 pref 8.60 x 4.40 padding Insets [top=2.2, right=4.3, bottom=2.2, left=4.3]
font 13 parts of One: padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | label min 30.40 x 24.00 pref 44.47 x 24.00 padding Insets [top=4.3, right=8.7, bottom=4.3, left=8.7] | open-button min 17.70 x 18.00 pref 17.70 x 18.00 padding Insets [top=6.5, right=8.7, bottom=6.5, left=0.0] | arrow min 8.60 x 4.40 pref 8.60 x 4.40 padding Insets [top=2.2, right=4.3, bottom=2.2, left=4.3]
font 13 parts of Three: padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | label min 30.40 x 24.00 pref 55.52 x 24.00 padding Insets [top=4.3, right=8.7, bottom=4.3, left=8.7] | open-button min 17.70 x 18.00 pref 17.70 x 18.00 padding Insets [top=6.5, right=8.7, bottom=6.5, left=0.0] | arrow min 8.60 x 4.40 pref 8.60 x 4.40 padding Insets [top=2.2, right=4.3, bottom=2.2, left=4.3]
font 20 empty min 53.30 x 39.00 pref 50.00 x 39.00 | no value min 53.30 x 39.00 pref 74.00 x 39.00 | One min 72.37 x 39.00 pref 94.02 x 39.00 | Three min 72.37 x 39.00 pref 111.02 x 39.00
font 20 wide item min 72.37 x 39.00 pref 155.00 x 39.00 | short items min 65.56 x 39.00 pref 65.56 x 39.00 | long value min 72.37 x 39.00 pref 235.93 x 39.00
font 20 parts of null: padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | label min 26.00 x 39.00 pref 26.00 x 39.00 padding Insets [top=6.7, right=13.3, bottom=6.7, left=13.3] | open-button min 27.30 x 27.00 pref 27.30 x 27.00 padding Insets [top=10.0, right=13.3, bottom=10.0, left=0.0] | arrow min 13.40 x 6.60 pref 13.40 x 6.60 padding Insets [top=3.3, right=6.7, bottom=3.3, left=6.7]
font 20 parts of One: padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | label min 45.07 x 39.00 pref 66.72 x 39.00 padding Insets [top=6.7, right=13.3, bottom=6.7, left=13.3] | open-button min 27.30 x 27.00 pref 27.30 x 27.00 padding Insets [top=10.0, right=13.3, bottom=10.0, left=0.0] | arrow min 13.40 x 6.60 pref 13.40 x 6.60 padding Insets [top=3.3, right=6.7, bottom=3.3, left=6.7]
font 20 parts of Three: padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | label min 45.07 x 39.00 pref 83.72 x 39.00 padding Insets [top=6.7, right=13.3, bottom=6.7, left=13.3] | open-button min 27.30 x 27.00 pref 27.30 x 27.00 padding Insets [top=10.0, right=13.3, bottom=10.0, left=0.0] | arrow min 13.40 x 6.60 pref 13.40 x 6.60 padding Insets [top=3.3, right=6.7, bottom=3.3, left=6.7]
font 40 empty min 107.70 x 75.00 pref 50.00 x 75.00 | no value min 107.70 x 75.00 pref 107.70 x 75.00 | One min 145.84 x 75.00 pref 189.15 x 75.00 | Three min 145.84 x 75.00 pref 223.15 x 75.00
font 40 wide item min 145.84 x 75.00 pref 189.15 x 75.00 | short items min 132.21 x 75.00 pref 132.21 x 75.00 | long value min 145.84 x 75.00 pref 472.95 x 75.00
font 40 parts of null: padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | label min 54.00 x 75.00 pref 54.00 x 75.00 padding Insets [top=13.3, right=26.7, bottom=13.3, left=26.7] | open-button min 53.70 x 54.00 pref 53.70 x 54.00 padding Insets [top=20.0, right=26.7, bottom=20.0, left=0.0] | arrow min 26.60 x 13.40 pref 26.60 x 13.40 padding Insets [top=6.7, right=13.3, bottom=6.7, left=13.3]
font 40 parts of One: padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | label min 92.14 x 75.00 pref 135.45 x 75.00 padding Insets [top=13.3, right=26.7, bottom=13.3, left=26.7] | open-button min 53.70 x 54.00 pref 53.70 x 54.00 padding Insets [top=20.0, right=26.7, bottom=20.0, left=0.0] | arrow min 26.60 x 13.40 pref 26.60 x 13.40 padding Insets [top=6.7, right=13.3, bottom=6.7, left=13.3]
font 40 parts of Three: padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | label min 92.14 x 75.00 pref 169.45 x 75.00 padding Insets [top=13.3, right=26.7, bottom=13.3, left=26.7] | open-button min 53.70 x 54.00 pref 53.70 x 54.00 padding Insets [top=20.0, right=26.7, bottom=20.0, left=0.0] | arrow min 26.60 x 13.40 pref 26.60 x 13.40 padding Insets [top=6.7, right=13.3, bottom=6.7, left=13.3]
)fx";
    using cnaui::collections::FXCollections;
    using Choice = cnaui::scene::control::ChoiceBox<std::string>;
    using cnaui::scene::layout::Region;
    const auto choice = [](const char* value, std::vector<std::string> items) {
        auto c = std::make_shared<Choice>(FXCollections::observableArrayList<std::string>(std::move(items)));
        if (value != nullptr)
            c->setValue(value);
        return c;
    };
    const auto n = [](double v) {
        char text[32];
        std::snprintf(text, sizeof text, "%.2f", v);
        return std::string(text);
    };
    const auto m = [&n](const Region& r) { return "min " + n(r.minWidth(-1)) + " x " + n(r.minHeight(-1)) + " pref " + n(r.prefWidth(-1)) + " x " + n(r.prefHeight(-1)); };
    auto root = std::make_shared<cnaui::scene::layout::VBox>();
    root->setFillWidth(false);
    std::vector<std::function<std::string()>> later;
    for (const int size : {9, 13, 20, 40})
    {
        auto box = std::make_shared<cnaui::scene::layout::VBox>();
        box->setFillWidth(false);
        box->setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: " + std::to_string(size) + "px;");
        root->getChildren().add(box);
        const std::vector<std::string> three{"One", "Two", "Three"};
        auto empty = choice(nullptr, {}), none = choice(nullptr, three), one = choice("One", three), threeValue = choice("Three", three);
        auto wide = choice("One", {"One", "A rather long item"}), shortItems = choice("a", {"a", "b"}), longValue = choice("A rather long item", {"a", "A rather long item"});
        for (const auto& c : {empty, none, one, threeValue, wide, shortItems, longValue})
            box->getChildren().add(c);
        const std::string font = "font " + std::to_string(size);
        later.emplace_back([=] {
            std::string text = font + " empty " + m(*empty) + " | no value " + m(*none) + " | One " + m(*one) + " | Three " + m(*threeValue) + "\n";
            text += font + " wide item " + m(*wide) + " | short items " + m(*shortItems) + " | long value " + m(*longValue) + "\n";
            for (const auto& c : {empty, one, threeValue})
            {
                const auto& label = dynamic_cast<const Region&>(*c->lookup(".label"));
                const auto& button = dynamic_cast<const Region&>(*c->lookup(".open-button"));
                const auto& arrow = dynamic_cast<const Region&>(*c->lookup(".arrow"));
                text += font + " parts of " + (c->getValue().empty() ? std::string("null") : c->getValue()) + ": padding " + c->getPadding().toString() + " | label " + m(label) +
                        " padding " + label.getPadding().toString() + " | open-button " + m(button) + " padding " + button.getPadding().toString() + " | arrow " + m(arrow) +
                        " padding " + arrow.getPadding().toString() + "\n";
            }
            return text;
        });
    }
    show(root, 900, 2000);
    frame();
    std::string log;
    for (const auto& line : later)
        log += line();
    EXPECT_EQ(log, javafx);
}

// JavaFX 21, tools/javafx-probes/EmptyLabelLab.java (emptylabel-fx.txt): labelled controls without text are a line high,
// also at least.
TEST_F(PublicSkins, EmptyLabelledSizesLikeJavaFX)
{
    const char* const javafx = R"fx(Label empty min 0.00 x 16.00 pref 0.00 x 16.00
Label Text min 12.40 x 16.00 pref 28.73 x 16.00
Label empty padded min 10.00 x 22.00 pref 10.00 x 22.00
Button empty min 18.00 x 24.00 pref 18.00 x 24.00
Button OK min 30.40 x 24.00 pref 36.76 x 24.00
CheckBox empty min 18.00 x 17.50 pref 18.00 x 17.50
CheckBox Check min 36.40 x 17.50 pref 63.99 x 17.50
ToggleButton empty min 18.00 x 24.00 pref 18.00 x 24.00
Hyperlink empty min 8.00 x 22.00 pref 8.00 x 22.00
)fx";
    using namespace cnaui::scene::control;
    using cnaui::scene::layout::Region;
    const auto n = [](double v) {
        char text[32];
        std::snprintf(text, sizeof text, "%.2f", v);
        return std::string(text);
    };
    const auto m = [&n](const Region& r) { return "min " + n(r.minWidth(-1)) + " x " + n(r.minHeight(-1)) + " pref " + n(r.prefWidth(-1)) + " x " + n(r.prefHeight(-1)); };
    auto empty = std::make_shared<Label>(), text = std::make_shared<Label>("Text"), padded = std::make_shared<Label>();
    padded->setStyle("-fx-padding: 3 5 3 5;");
    auto button = std::make_shared<cnaui::scene::control::Button>(), buttonText = std::make_shared<cnaui::scene::control::Button>("OK");
    auto check = std::make_shared<CheckBox>(), checkText = std::make_shared<CheckBox>("Check");
    auto toggle = std::make_shared<ToggleButton>();
    auto link = std::make_shared<Hyperlink>();
    auto root = std::make_shared<cnaui::scene::layout::VBox>();
    root->setFillWidth(false);
    for (const auto& c : std::vector<std::shared_ptr<Control>>{empty, text, padded, button, buttonText, check, checkText, toggle, link})
        root->getChildren().add(c);
    show(root, 300, 400);
    std::string log = "Label empty " + m(*empty) + "\nLabel Text " + m(*text) + "\nLabel empty padded " + m(*padded) + "\nButton empty " + m(*button) + "\nButton OK " +
                      m(*buttonText) + "\nCheckBox empty " + m(*check) + "\nCheckBox Check " + m(*checkText) + "\nToggleButton empty " + m(*toggle) +
                      "\nHyperlink empty " + m(*link) + "\n";
    EXPECT_EQ(log, javafx);
}

// JavaFX 21, tools/javafx-probes/MarkLab.java (mark-fx.txt, without the class names): the circle of a radio button does
// not snap to pixels, so it is its padding and the dot as they are; the box of a check box rounds its mark up.
TEST_F(PublicSkins, MarksLikeJavaFX)
{
    const char* const javafx = R"fx(font 9 RadioButton pref 41.488 x 12.000 | .radio pref 12.000 x 12.000 size 12.000 x 12.000 padding Insets [top=3.0, right=3.0, bottom=3.0, left=3.0] snap false | .dot pref 6.000 x 6.000 size 6.000 x 6.000 padding Insets [top=3.0, right=3.0, bottom=3.0, left=3.0] snap true
font 9 CheckBox pref 44.686 x 12.800 | .box pref 12.800 x 12.800 size 13.000 x 13.000 padding Insets [top=1.5, right=1.5, bottom=2.3, left=2.3] snap true | .mark pref 8.300 x 8.300 size 10.000 x 10.000 padding Insets [top=3.8, right=3.8, bottom=4.5, left=4.5] snap true
font 10 RadioButton pref 47.320 x 14.000 | .radio pref 13.200 x 13.200 size 14.000 x 14.000 padding Insets [top=3.3, right=3.3, bottom=3.3, left=3.3] snap false | .dot pref 6.600 x 6.600 size 7.400 x 7.400 padding Insets [top=3.3, right=3.3, bottom=3.3, left=3.3] snap true
font 10 CheckBox pref 50.762 x 14.200 | .box pref 14.200 x 14.200 size 15.000 x 15.000 padding Insets [top=1.7, right=1.7, bottom=2.5, left=2.5] snap true | .mark pref 9.200 x 9.200 size 11.000 x 11.000 padding Insets [top=4.2, right=4.2, bottom=5.0, left=5.0] snap true
font 11 RadioButton pref 51.152 x 14.800 | .radio pref 14.800 x 14.800 size 15.000 x 15.000 padding Insets [top=3.7, right=3.7, bottom=3.7, left=3.7] snap false | .dot pref 7.400 x 7.400 size 7.600 x 7.600 padding Insets [top=3.7, right=3.7, bottom=3.7, left=3.7] snap true
font 11 CheckBox pref 54.838 x 15.600 | .box pref 15.600 x 15.600 size 16.000 x 16.000 padding Insets [top=1.8, right=1.8, bottom=2.8, left=2.8] snap true | .mark pref 10.100 x 10.100 size 12.000 x 12.000 padding Insets [top=4.6, right=4.6, bottom=5.5, left=5.5] snap true
font 12 RadioButton pref 54.984 x 16.000 | .radio pref 16.000 x 16.000 size 16.000 x 16.000 padding Insets [top=4.0, right=4.0, bottom=4.0, left=4.0] snap false | .dot pref 8.000 x 8.000 size 8.000 x 8.000 padding Insets [top=4.0, right=4.0, bottom=4.0, left=4.0] snap true
font 12 CheckBox pref 57.914 x 16.000 | .box pref 16.000 x 16.000 size 16.000 x 16.000 padding Insets [top=2.0, right=2.0, bottom=3.0, left=3.0] snap true | .mark pref 11.000 x 11.000 size 11.000 x 11.000 padding Insets [top=5.0, right=5.0, bottom=6.0, left=6.0] snap true
font 13 RadioButton pref 60.816 x 17.200 | .radio pref 17.200 x 17.200 size 18.000 x 18.000 padding Insets [top=4.3, right=4.3, bottom=4.3, left=4.3] snap false | .dot pref 8.600 x 8.600 size 9.400 x 9.400 padding Insets [top=4.3, right=4.3, bottom=4.3, left=4.3] snap true
font 13 CheckBox pref 63.990 x 17.500 | .box pref 17.500 x 17.500 size 18.000 x 18.000 padding Insets [top=2.2, right=2.2, bottom=3.3, left=3.3] snap true | .mark pref 11.900 x 11.900 size 13.000 x 13.000 padding Insets [top=5.4, right=5.4, bottom=6.5, left=6.5] snap true
font 14 RadioButton pref 64.648 x 18.800 | .radio pref 18.800 x 18.800 size 19.000 x 19.000 padding Insets [top=4.7, right=4.7, bottom=4.7, left=4.7] snap false | .dot pref 9.400 x 9.400 size 9.600 x 9.600 padding Insets [top=4.7, right=4.7, bottom=4.7, left=4.7] snap true
font 14 CheckBox pref 68.066 x 18.800 | .box pref 18.800 x 18.800 size 19.000 x 19.000 padding Insets [top=2.3, right=2.3, bottom=3.5, left=3.5] snap true | .mark pref 12.800 x 12.800 size 14.000 x 14.000 padding Insets [top=5.8, right=5.8, bottom=7.0, left=7.0] snap true
font 15 RadioButton pref 69.480 x 20.000 | .radio pref 20.000 x 20.000 size 20.000 x 20.000 padding Insets [top=5.0, right=5.0, bottom=5.0, left=5.0] snap false | .dot pref 10.000 x 10.000 size 10.000 x 10.000 padding Insets [top=5.0, right=5.0, bottom=5.0, left=5.0] snap true
font 15 CheckBox pref 74.143 x 20.300 | .box pref 20.300 x 20.300 size 21.000 x 21.000 padding Insets [top=2.5, right=2.5, bottom=3.8, left=3.8] snap true | .mark pref 13.800 x 13.800 size 15.000 x 15.000 padding Insets [top=6.3, right=6.3, bottom=7.5, left=7.5] snap true
font 16 RadioButton pref 74.313 x 21.200 | .radio pref 21.200 x 21.200 size 22.000 x 22.000 padding Insets [top=5.3, right=5.3, bottom=5.3, left=5.3] snap false | .dot pref 10.600 x 10.600 size 11.400 x 11.400 padding Insets [top=5.3, right=5.3, bottom=5.3, left=5.3] snap true
font 16 CheckBox pref 78.219 x 21.700 | .box pref 21.700 x 21.700 size 22.000 x 22.000 padding Insets [top=2.7, right=2.7, bottom=4.0, left=4.0] snap true | .mark pref 14.700 x 14.700 size 16.000 x 16.000 padding Insets [top=6.7, right=6.7, bottom=8.0, left=8.0] snap true
font 18 RadioButton pref 82.977 x 24.000 | .radio pref 24.000 x 24.000 size 24.000 x 24.000 padding Insets [top=6.0, right=6.0, bottom=6.0, left=6.0] snap false | .dot pref 12.000 x 12.000 size 12.000 x 12.000 padding Insets [top=6.0, right=6.0, bottom=6.0, left=6.0] snap true
font 18 CheckBox pref 88.371 x 24.500 | .box pref 24.500 x 24.500 size 25.000 x 25.000 padding Insets [top=3.0, right=3.0, bottom=4.5, left=4.5] snap true | .mark pref 16.500 x 16.500 size 18.000 x 18.000 padding Insets [top=7.5, right=7.5, bottom=9.0, left=9.0] snap true
font 20 RadioButton pref 92.641 x 26.800 | .radio pref 26.800 x 26.800 size 27.000 x 27.000 padding Insets [top=6.7, right=6.7, bottom=6.7, left=6.7] snap false | .dot pref 13.400 x 13.400 size 13.600 x 13.600 padding Insets [top=6.7, right=6.7, bottom=6.7, left=6.7] snap true
font 20 CheckBox pref 98.523 x 27.300 | .box pref 27.300 x 27.300 size 28.000 x 28.000 padding Insets [top=3.3, right=3.3, bottom=5.0, left=5.0] snap true | .mark pref 18.300 x 18.300 size 20.000 x 20.000 padding Insets [top=8.3, right=8.3, bottom=10.0, left=10.0] snap true
)fx";
    using namespace cnaui::scene::control;
    using cnaui::scene::layout::Region;
    const auto n = [](double v) {
        char text[32];
        std::snprintf(text, sizeof text, "%.3f", v + 1e-9); // halves up, as String.format of Java
        return std::string(text);
    };
    const auto r = [&n](const Node& node) {
        const auto& region = dynamic_cast<const Region&>(node);
        return "pref " + n(region.prefWidth(-1)) + " x " + n(region.prefHeight(-1)) + " size " + n(region.getWidth()) + " x " + n(region.getHeight()) + " padding " +
               region.getPadding().toString() + " snap " + (region.isSnapToPixel() ? "true" : "false");
    };
    auto root = std::make_shared<cnaui::scene::layout::VBox>();
    root->setFillWidth(false);
    std::vector<std::function<std::string()>> later;
    for (const int size : {9, 10, 11, 12, 13, 14, 15, 16, 18, 20})
    {
        auto radio = std::make_shared<RadioButton>("Radio");
        auto check = std::make_shared<CheckBox>("Check");
        auto box = std::make_shared<cnaui::scene::layout::HBox>(radio, check);
        box->setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: " + std::to_string(size) + "px;");
        root->getChildren().add(box);
        later.emplace_back([=] {
            const std::string font = "font " + std::to_string(size);
            return font + " RadioButton pref " + n(radio->prefWidth(-1)) + " x " + n(radio->prefHeight(-1)) + " | .radio " + r(*radio->lookup(".radio")) + " | .dot " +
                   r(*radio->lookup(".dot")) + "\n" + font + " CheckBox pref " + n(check->prefWidth(-1)) + " x " + n(check->prefHeight(-1)) + " | .box " +
                   r(*check->lookup(".box")) + " | .mark " + r(*check->lookup(".mark")) + "\n";
        });
    }
    show(root, 600, 900);
    frame();
    std::string log;
    for (const auto& line : later)
        log += line();
    EXPECT_EQ(log, javafx);
}

// JavaFX 21, tools/javafx-probes/ComboWidthLab.java (combowidth-fx.txt, the sizes and the parts): a combo box wants the
// width of its list, which is the value with the button, or the widest item in a cell of a list with the insets of the list
// and 30 more, whichever is wider, each rounded up; it can become 50 wide.
TEST_F(PublicSkins, ComboBoxSizesLikeJavaFX)
{
    const char* const javafx = R"fx(font 9 empty min 50.00 x 17.00 pref 50.00 x 17.00 | no value min 50.00 x 17.00 pref 68.00 x 17.00 | One min 50.00 x 17.00 pref 68.00 x 17.00 | Three min 50.00 x 17.00 pref 68.00 x 17.00
font 9 wide item min 50.00 x 17.00 pref 125.00 x 17.00 | short items min 50.00 x 17.00 pref 50.00 x 17.00 | long value min 50.00 x 17.00 pref 125.00 x 17.00 | value outside min 50.00 x 17.00 pref 86.00 x 17.00
font 9 parts of null: button cell 'null' min 12.00 x 17.00 pref 12.00 x 17.00 padding Insets [top=3.0, right=6.0, bottom=3.0, left=6.0] | arrow-button min 19.50 x 12.00 pref 19.50 x 12.00 padding Insets [top=4.5, right=6.0, bottom=4.5, left=7.5]
font 9 parts of One: button cell 'One' min 20.58 x 17.00 pref 30.33 x 17.00 padding Insets [top=3.0, right=6.0, bottom=3.0, left=6.0] | arrow-button min 19.50 x 12.00 pref 19.50 x 12.00 padding Insets [top=4.5, right=6.0, bottom=4.5, left=7.5]
font 9 parts of Three: button cell 'Three' min 20.58 x 17.00 pref 37.98 x 17.00 padding Insets [top=3.0, right=6.0, bottom=3.0, left=6.0] | arrow-button min 19.50 x 12.00 pref 19.50 x 12.00 padding Insets [top=4.5, right=6.0, bottom=4.5, left=7.5]
font 9 parts of One: button cell 'One' min 20.58 x 17.00 pref 30.33 x 17.00 padding Insets [top=3.0, right=6.0, bottom=3.0, left=6.0] | arrow-button min 19.50 x 12.00 pref 19.50 x 12.00 padding Insets [top=4.5, right=6.0, bottom=4.5, left=7.5]
font 13 empty min 50.00 x 24.00 pref 50.00 x 24.00 | no value min 50.00 x 24.00 pref 86.00 x 24.00 | One min 50.00 x 24.00 pref 86.00 x 24.00 | Three min 50.00 x 24.00 pref 86.00 x 24.00
font 13 wide item min 50.00 x 24.00 pref 167.00 x 24.00 | short items min 50.00 x 24.00 pref 57.00 x 24.00 | long value min 50.00 x 24.00 pref 167.00 x 24.00 | value outside min 50.00 x 24.00 pref 124.00 x 24.00
font 13 parts of null: button cell 'null' min 18.00 x 24.00 pref 18.00 x 24.00 padding Insets [top=4.3, right=8.7, bottom=4.3, left=8.7] | arrow-button min 28.50 x 18.00 pref 28.50 x 18.00 padding Insets [top=6.5, right=8.7, bottom=6.5, left=10.8]
font 13 parts of One: button cell 'One' min 30.40 x 24.00 pref 44.47 x 24.00 padding Insets [top=4.3, right=8.7, bottom=4.3, left=8.7] | arrow-button min 28.50 x 18.00 pref 28.50 x 18.00 padding Insets [top=6.5, right=8.7, bottom=6.5, left=10.8]
font 13 parts of Three: button cell 'Three' min 30.40 x 24.00 pref 55.52 x 24.00 padding Insets [top=4.3, right=8.7, bottom=4.3, left=8.7] | arrow-button min 28.50 x 18.00 pref 28.50 x 18.00 padding Insets [top=6.5, right=8.7, bottom=6.5, left=10.8]
font 13 parts of One: button cell 'One' min 30.40 x 24.00 pref 44.47 x 24.00 padding Insets [top=4.3, right=8.7, bottom=4.3, left=8.7] | arrow-button min 28.50 x 18.00 pref 28.50 x 18.00 padding Insets [top=6.5, right=8.7, bottom=6.5, left=10.8]
font 20 empty min 50.00 x 39.00 pref 70.00 x 39.00 | no value min 50.00 x 39.00 pref 114.00 x 39.00 | One min 50.00 x 39.00 pref 114.00 x 39.00 | Three min 50.00 x 39.00 pref 128.00 x 39.00
font 20 wide item min 50.00 x 39.00 pref 239.00 x 39.00 | short items min 50.00 x 39.00 pref 83.00 x 39.00 | long value min 50.00 x 39.00 pref 253.00 x 39.00 | value outside min 50.00 x 39.00 pref 188.00 x 39.00
font 20 parts of null: button cell 'null' min 26.00 x 39.00 pref 26.00 x 39.00 padding Insets [top=6.7, right=13.3, bottom=6.7, left=13.3] | arrow-button min 44.00 x 27.00 pref 44.00 x 27.00 padding Insets [top=10.0, right=13.3, bottom=10.0, left=16.7]
font 20 parts of One: button cell 'One' min 45.07 x 39.00 pref 66.72 x 39.00 padding Insets [top=6.7, right=13.3, bottom=6.7, left=13.3] | arrow-button min 44.00 x 27.00 pref 44.00 x 27.00 padding Insets [top=10.0, right=13.3, bottom=10.0, left=16.7]
font 20 parts of Three: button cell 'Three' min 45.07 x 39.00 pref 83.72 x 39.00 padding Insets [top=6.7, right=13.3, bottom=6.7, left=13.3] | arrow-button min 44.00 x 27.00 pref 44.00 x 27.00 padding Insets [top=10.0, right=13.3, bottom=10.0, left=16.7]
font 20 parts of One: button cell 'One' min 45.07 x 39.00 pref 66.72 x 39.00 padding Insets [top=6.7, right=13.3, bottom=6.7, left=13.3] | arrow-button min 44.00 x 27.00 pref 44.00 x 27.00 padding Insets [top=10.0, right=13.3, bottom=10.0, left=16.7]
font 40 empty min 50.00 x 75.00 pref 141.00 x 75.00 | no value min 50.00 x 75.00 pref 194.00 x 75.00 | One min 50.00 x 75.00 pref 223.00 x 75.00 | Three min 50.00 x 75.00 pref 257.00 x 75.00
font 40 wide item min 50.00 x 75.00 pref 444.00 x 75.00 | short items min 50.00 x 75.00 pref 166.00 x 75.00 | long value min 50.00 x 75.00 pref 507.00 x 75.00 | value outside min 50.00 x 75.00 pref 377.00 x 75.00
font 40 parts of null: button cell 'null' min 54.00 x 75.00 pref 54.00 x 75.00 padding Insets [top=13.3, right=26.7, bottom=13.3, left=26.7] | arrow-button min 87.00 x 54.00 pref 87.00 x 54.00 padding Insets [top=20.0, right=26.7, bottom=20.0, left=33.3]
font 40 parts of One: button cell 'One' min 92.14 x 75.00 pref 135.45 x 75.00 padding Insets [top=13.3, right=26.7, bottom=13.3, left=26.7] | arrow-button min 87.00 x 54.00 pref 87.00 x 54.00 padding Insets [top=20.0, right=26.7, bottom=20.0, left=33.3]
font 40 parts of Three: button cell 'Three' min 92.14 x 75.00 pref 169.45 x 75.00 padding Insets [top=13.3, right=26.7, bottom=13.3, left=26.7] | arrow-button min 87.00 x 54.00 pref 87.00 x 54.00 padding Insets [top=20.0, right=26.7, bottom=20.0, left=33.3]
font 40 parts of One: button cell 'One' min 92.14 x 75.00 pref 135.45 x 75.00 padding Insets [top=13.3, right=26.7, bottom=13.3, left=26.7] | arrow-button min 87.00 x 54.00 pref 87.00 x 54.00 padding Insets [top=20.0, right=26.7, bottom=20.0, left=33.3]
)fx";
    using cnaui::collections::FXCollections;
    using Combo = cnaui::scene::control::ComboBox<std::string>;
    using cnaui::scene::layout::Region;
    const auto combo = [](const char* value, std::vector<std::string> items) {
        auto c = std::make_shared<Combo>(FXCollections::observableArrayList<std::string>(std::move(items)));
        if (value != nullptr)
            c->setValue(value);
        return c;
    };
    const auto n = [](double v) {
        char text[32];
        std::snprintf(text, sizeof text, "%.2f", v + 1e-9);
        return std::string(text);
    };
    const auto m = [&n](const Region& r) { return "min " + n(r.minWidth(-1)) + " x " + n(r.minHeight(-1)) + " pref " + n(r.prefWidth(-1)) + " x " + n(r.prefHeight(-1)); };
    auto root = std::make_shared<cnaui::scene::layout::VBox>();
    root->setFillWidth(false);
    std::vector<std::function<std::string()>> later;
    for (const int size : {9, 13, 20, 40})
    {
        auto box = std::make_shared<cnaui::scene::layout::VBox>();
        box->setFillWidth(false);
        box->setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: " + std::to_string(size) + "px;");
        root->getChildren().add(box);
        const std::vector<std::string> three{"One", "Two", "Three"};
        auto empty = combo(nullptr, {}), none = combo(nullptr, three), one = combo("One", three), threeValue = combo("Three", three);
        auto wide = combo("One", {"One", "A rather long item"}), shortItems = combo("a", {"a", "b"}), longValue = combo("A rather long item", {"a", "A rather long item"});
        auto outside = combo("Not an item", {"a", "b"});
        for (const auto& c : {empty, none, one, threeValue, wide, shortItems, longValue, outside})
            box->getChildren().add(c);
        const std::string font = "font " + std::to_string(size);
        later.emplace_back([=] {
            std::string text = font + " empty " + m(*empty) + " | no value " + m(*none) + " | One " + m(*one) + " | Three " + m(*threeValue) + "\n";
            text += font + " wide item " + m(*wide) + " | short items " + m(*shortItems) + " | long value " + m(*longValue) + " | value outside " + m(*outside) + "\n";
            for (const auto& c : {empty, one, threeValue, wide})
            {
                const Region* cell = nullptr;
                for (const auto& child : c->getChildrenUnmodifiable())
                    if (child->getStyleClass().contains("list-cell") && child->isManaged())
                        cell = dynamic_cast<const Region*>(child.get());
                const auto& button = dynamic_cast<const Region&>(*c->lookup(".arrow-button"));
                const auto* labeled = dynamic_cast<const cnaui::scene::control::Labeled*>(cell);
                const std::string shown = labeled == nullptr || labeled->getText().empty() ? "null" : labeled->getText();
                text += font + " parts of " + (c->getValue().empty() ? std::string("null") : c->getValue()) + ": button cell '" + shown + "' " + m(*cell) + " padding " +
                        cell->getPadding().toString() + " | arrow-button " + m(button) + " padding " + button.getPadding().toString() + "\n";
            }
            return text;
        });
    }
    show(root, 900, 2000);
    frame();
    std::string log;
    for (const auto& line : later)
        log += line();
    EXPECT_EQ(log, javafx);
}

// JavaFX 21, tools/javafx-probes/ColorPickerLab.java (colorpicker-fx.txt): a colour picker is as wide as its button and
// its label would be with the longest name that it shows, "Dark Magenta", whatever colour it has; it names 30 colours of
// javafx.scene.paint.Color, and every other colour, or a named one that is not opaque, by its red, green and blue.
TEST_F(PublicSkins, ColorPickerLikeJavaFX)
{
    const char* const javafx = R"fx(font 9 min 12.00 x 12.00 pref 104.50 x 19.00 | #123456 min 12.00 x 12.00 pref 104.50 x 19.00 | label min 37.58 x 19.00 pref 55.17 x 19.00 padding Insets [top=3.0, right=6.0, bottom=3.0, left=6.0] | arrow-button min 12.00 x 12.00 pref 12.00 x 12.00 padding Insets [top=4.5, right=6.0, bottom=4.5, left=0.0]
font 10 min 13.70 x 14.00 pref 115.55 x 20.00 | #123456 min 13.70 x 14.00 pref 115.55 x 20.00 | label min 40.54 x 20.00 pref 60.08 x 20.00 padding Insets [top=3.3, right=6.7, bottom=3.3, left=6.7] | arrow-button min 13.70 x 14.00 pref 13.70 x 14.00 padding Insets [top=5.0, right=6.7, bottom=5.0, left=0.0]
font 11 min 15.30 x 15.00 pref 123.61 x 22.00 | #123456 min 15.30 x 15.00 pref 123.61 x 22.00 | label min 41.49 x 22.00 pref 62.98 x 22.00 padding Insets [top=3.7, right=7.3, bottom=3.7, left=7.3] | arrow-button min 15.30 x 15.00 pref 15.30 x 15.00 padding Insets [top=5.5, right=7.3, bottom=5.5, left=0.0]
font 12 min 16.00 x 16.00 pref 133.66 x 23.00 | #123456 min 16.00 x 16.00 pref 133.66 x 23.00 | label min 44.44 x 23.00 pref 67.89 x 23.00 padding Insets [top=4.0, right=8.0, bottom=4.0, left=8.0] | arrow-button min 16.00 x 16.00 pref 16.00 x 16.00 padding Insets [top=6.0, right=8.0, bottom=6.0, left=0.0]
font 13 min 17.70 x 18.00 pref 144.72 x 24.00 | #123456 min 17.70 x 18.00 pref 144.72 x 24.00 | label min 47.40 x 24.00 pref 72.80 x 24.00 padding Insets [top=4.3, right=8.7, bottom=4.3, left=8.7] | arrow-button min 17.70 x 18.00 pref 17.70 x 18.00 padding Insets [top=6.5, right=8.7, bottom=6.5, left=0.0]
font 14 min 19.30 x 19.00 pref 152.77 x 28.00 | #123456 min 19.30 x 19.00 pref 152.77 x 28.00 | label min 48.35 x 28.00 pref 75.71 x 28.00 padding Insets [top=4.7, right=9.3, bottom=4.7, left=9.3] | arrow-button min 19.30 x 19.00 pref 19.30 x 19.00 padding Insets [top=7.0, right=9.3, bottom=7.0, left=0.0]
font 16 min 21.70 x 22.00 pref 173.88 x 30.00 | #123456 min 21.70 x 22.00 pref 173.88 x 30.00 | label min 54.26 x 30.00 pref 85.52 x 30.00 padding Insets [top=5.3, right=10.7, bottom=5.3, left=10.7] | arrow-button min 21.70 x 22.00 pref 21.70 x 22.00 padding Insets [top=8.0, right=10.7, bottom=8.0, left=0.0]
font 20 min 27.30 x 27.00 pref 211.10 x 39.00 | #123456 min 27.30 x 27.00 pref 211.10 x 39.00 | label min 62.07 x 39.00 pref 101.15 x 39.00 padding Insets [top=6.7, right=13.3, bottom=6.7, left=13.3] | arrow-button min 27.30 x 27.00 pref 27.30 x 27.00 padding Insets [top=10.0, right=13.3, bottom=10.0, left=0.0]
)fx";
    using namespace cnaui::scene::control;
    using cnaui::scene::layout::Region;
    using cnaui::scene::paint::Color;
    const auto n = [](double v) {
        char text[32];
        std::snprintf(text, sizeof text, "%.2f", v + 1e-9);
        return std::string(text);
    };
    const auto m = [&n](const Region& r) { return "min " + n(r.minWidth(-1)) + " x " + n(r.minHeight(-1)) + " pref " + n(r.prefWidth(-1)) + " x " + n(r.prefHeight(-1)); };
    auto root = std::make_shared<cnaui::scene::layout::VBox>();
    root->setFillWidth(false);
    std::vector<std::function<std::string()>> later;
    for (const int size : {9, 10, 11, 12, 13, 14, 16, 20})
    {
        auto box = std::make_shared<cnaui::scene::layout::VBox>();
        box->setFillWidth(false);
        box->setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: " + std::to_string(size) + "px;");
        auto white = std::make_shared<ColorPicker>(), other = std::make_shared<ColorPicker>(Color::web("#123456"));
        box->getChildren().addAll({white, other});
        root->getChildren().add(box);
        later.emplace_back([=] {
            const auto& label = dynamic_cast<const Region&>(*white->lookup(".color-picker-label"));
            const auto& button = dynamic_cast<const Region&>(*white->lookup(".arrow-button"));
            return "font " + std::to_string(size) + " " + m(*white) + " | #123456 " + m(*other) + " | label " + m(label) + " padding " + label.getPadding().toString() +
                   " | arrow-button " + m(button) + " padding " + button.getPadding().toString() + "\n";
        });
    }
    auto named = std::make_shared<ColorPicker>();
    root->getChildren().add(named);
    show(root, 900, 900);
    frame();
    std::string log;
    for (const auto& line : later)
        log += line();
    EXPECT_EQ(log, javafx);

    struct Named
    {
        const char* name;
        Color color;
        const char* text;
    };
    const Named all[] = {
        {"TRANSPARENT", Color::TRANSPARENT, "Transparent"},
        {"ALICEBLUE", Color::ALICEBLUE, "#f0f8ff"},
        {"ANTIQUEWHITE", Color::ANTIQUEWHITE, "#faebd7"},
        {"AQUA", Color::AQUA, "Cyan"},
        {"AQUAMARINE", Color::AQUAMARINE, "#7fffd4"},
        {"AZURE", Color::AZURE, "#f0ffff"},
        {"BEIGE", Color::BEIGE, "#f5f5dc"},
        {"BISQUE", Color::BISQUE, "#ffe4c4"},
        {"BLACK", Color::BLACK, "Black"},
        {"BLANCHEDALMOND", Color::BLANCHEDALMOND, "#ffebcd"},
        {"BLUE", Color::BLUE, "Blue"},
        {"BLUEVIOLET", Color::BLUEVIOLET, "#8a2be2"},
        {"BROWN", Color::BROWN, "#a52a2a"},
        {"BURLYWOOD", Color::BURLYWOOD, "#deb887"},
        {"CADETBLUE", Color::CADETBLUE, "#5f9ea0"},
        {"CHARTREUSE", Color::CHARTREUSE, "#7fff00"},
        {"CHOCOLATE", Color::CHOCOLATE, "#d2691e"},
        {"CORAL", Color::CORAL, "#ff7f50"},
        {"CORNFLOWERBLUE", Color::CORNFLOWERBLUE, "#6495ed"},
        {"CORNSILK", Color::CORNSILK, "#fff8dc"},
        {"CRIMSON", Color::CRIMSON, "#dc143c"},
        {"CYAN", Color::CYAN, "Cyan"},
        {"DARKBLUE", Color::DARKBLUE, "Dark Blue"},
        {"DARKCYAN", Color::DARKCYAN, "Dark Cyan"},
        {"DARKGOLDENROD", Color::DARKGOLDENROD, "#b8860b"},
        {"DARKGRAY", Color::DARKGRAY, "Dark Gray"},
        {"DARKGREEN", Color::DARKGREEN, "Dark Green"},
        {"DARKGREY", Color::DARKGREY, "Dark Gray"},
        {"DARKKHAKI", Color::DARKKHAKI, "#bdb76b"},
        {"DARKMAGENTA", Color::DARKMAGENTA, "Dark Magenta"},
        {"DARKOLIVEGREEN", Color::DARKOLIVEGREEN, "#556b2f"},
        {"DARKORANGE", Color::DARKORANGE, "#ff8c00"},
        {"DARKORCHID", Color::DARKORCHID, "#9932cc"},
        {"DARKRED", Color::DARKRED, "Dark Red"},
        {"DARKSALMON", Color::DARKSALMON, "#e9967a"},
        {"DARKSEAGREEN", Color::DARKSEAGREEN, "#8fbc8f"},
        {"DARKSLATEBLUE", Color::DARKSLATEBLUE, "#483d8b"},
        {"DARKSLATEGRAY", Color::DARKSLATEGRAY, "#2f4f4f"},
        {"DARKSLATEGREY", Color::DARKSLATEGREY, "#2f4f4f"},
        {"DARKTURQUOISE", Color::DARKTURQUOISE, "#00ced1"},
        {"DARKVIOLET", Color::DARKVIOLET, "#9400d3"},
        {"DEEPPINK", Color::DEEPPINK, "#ff1493"},
        {"DEEPSKYBLUE", Color::DEEPSKYBLUE, "#00bfff"},
        {"DIMGRAY", Color::DIMGRAY, "#696969"},
        {"DIMGREY", Color::DIMGREY, "#696969"},
        {"DODGERBLUE", Color::DODGERBLUE, "#1e90ff"},
        {"FIREBRICK", Color::FIREBRICK, "#b22222"},
        {"FLORALWHITE", Color::FLORALWHITE, "#fffaf0"},
        {"FORESTGREEN", Color::FORESTGREEN, "#228b22"},
        {"FUCHSIA", Color::FUCHSIA, "Magenta"},
        {"GAINSBORO", Color::GAINSBORO, "#dcdcdc"},
        {"GHOSTWHITE", Color::GHOSTWHITE, "#f8f8ff"},
        {"GOLD", Color::GOLD, "#ffd700"},
        {"GOLDENROD", Color::GOLDENROD, "#daa520"},
        {"GRAY", Color::GRAY, "Gray"},
        {"GREEN", Color::GREEN, "Green"},
        {"GREENYELLOW", Color::GREENYELLOW, "#adff2f"},
        {"GREY", Color::GREY, "Gray"},
        {"HONEYDEW", Color::HONEYDEW, "#f0fff0"},
        {"HOTPINK", Color::HOTPINK, "#ff69b4"},
        {"INDIANRED", Color::INDIANRED, "#cd5c5c"},
        {"INDIGO", Color::INDIGO, "#4b0082"},
        {"IVORY", Color::IVORY, "#fffff0"},
        {"KHAKI", Color::KHAKI, "#f0e68c"},
        {"LAVENDER", Color::LAVENDER, "#e6e6fa"},
        {"LAVENDERBLUSH", Color::LAVENDERBLUSH, "#fff0f5"},
        {"LAWNGREEN", Color::LAWNGREEN, "#7cfc00"},
        {"LEMONCHIFFON", Color::LEMONCHIFFON, "#fffacd"},
        {"LIGHTBLUE", Color::LIGHTBLUE, "Light Blue"},
        {"LIGHTCORAL", Color::LIGHTCORAL, "#f08080"},
        {"LIGHTCYAN", Color::LIGHTCYAN, "Light Cyan"},
        {"LIGHTGOLDENRODYELLOW", Color::LIGHTGOLDENRODYELLOW, "#fafad2"},
        {"LIGHTGRAY", Color::LIGHTGRAY, "Light Gray"},
        {"LIGHTGREEN", Color::LIGHTGREEN, "Light Green"},
        {"LIGHTGREY", Color::LIGHTGREY, "Light Gray"},
        {"LIGHTPINK", Color::LIGHTPINK, "#ffb6c1"},
        {"LIGHTSALMON", Color::LIGHTSALMON, "#ffa07a"},
        {"LIGHTSEAGREEN", Color::LIGHTSEAGREEN, "#20b2aa"},
        {"LIGHTSKYBLUE", Color::LIGHTSKYBLUE, "#87cefa"},
        {"LIGHTSLATEGRAY", Color::LIGHTSLATEGRAY, "#778899"},
        {"LIGHTSLATEGREY", Color::LIGHTSLATEGREY, "#778899"},
        {"LIGHTSTEELBLUE", Color::LIGHTSTEELBLUE, "#b0c4de"},
        {"LIGHTYELLOW", Color::LIGHTYELLOW, "Light Yellow"},
        {"LIME", Color::LIME, "Lime"},
        {"LIMEGREEN", Color::LIMEGREEN, "#32cd32"},
        {"LINEN", Color::LINEN, "#faf0e6"},
        {"MAGENTA", Color::MAGENTA, "Magenta"},
        {"MAROON", Color::MAROON, "Maroon"},
        {"MEDIUMAQUAMARINE", Color::MEDIUMAQUAMARINE, "#66cdaa"},
        {"MEDIUMBLUE", Color::MEDIUMBLUE, "Medium Blue"},
        {"MEDIUMORCHID", Color::MEDIUMORCHID, "#ba55d3"},
        {"MEDIUMPURPLE", Color::MEDIUMPURPLE, "#9370db"},
        {"MEDIUMSEAGREEN", Color::MEDIUMSEAGREEN, "#3cb371"},
        {"MEDIUMSLATEBLUE", Color::MEDIUMSLATEBLUE, "#7b68ee"},
        {"MEDIUMSPRINGGREEN", Color::MEDIUMSPRINGGREEN, "#00fa9a"},
        {"MEDIUMTURQUOISE", Color::MEDIUMTURQUOISE, "#48d1cc"},
        {"MEDIUMVIOLETRED", Color::MEDIUMVIOLETRED, "#c71585"},
        {"MIDNIGHTBLUE", Color::MIDNIGHTBLUE, "#191970"},
        {"MINTCREAM", Color::MINTCREAM, "#f5fffa"},
        {"MISTYROSE", Color::MISTYROSE, "#ffe4e1"},
        {"MOCCASIN", Color::MOCCASIN, "#ffe4b5"},
        {"NAVAJOWHITE", Color::NAVAJOWHITE, "#ffdead"},
        {"NAVY", Color::NAVY, "Navy"},
        {"OLDLACE", Color::OLDLACE, "#fdf5e6"},
        {"OLIVE", Color::OLIVE, "Olive"},
        {"OLIVEDRAB", Color::OLIVEDRAB, "#6b8e23"},
        {"ORANGE", Color::ORANGE, "Orange"},
        {"ORANGERED", Color::ORANGERED, "#ff4500"},
        {"ORCHID", Color::ORCHID, "#da70d6"},
        {"PALEGOLDENROD", Color::PALEGOLDENROD, "#eee8aa"},
        {"PALEGREEN", Color::PALEGREEN, "#98fb98"},
        {"PALETURQUOISE", Color::PALETURQUOISE, "#afeeee"},
        {"PALEVIOLETRED", Color::PALEVIOLETRED, "#db7093"},
        {"PAPAYAWHIP", Color::PAPAYAWHIP, "#ffefd5"},
        {"PEACHPUFF", Color::PEACHPUFF, "#ffdab9"},
        {"PERU", Color::PERU, "#cd853f"},
        {"PINK", Color::PINK, "Pink"},
        {"PLUM", Color::PLUM, "#dda0dd"},
        {"POWDERBLUE", Color::POWDERBLUE, "#b0e0e6"},
        {"PURPLE", Color::PURPLE, "Purple"},
        {"RED", Color::RED, "Red"},
        {"ROSYBROWN", Color::ROSYBROWN, "#bc8f8f"},
        {"ROYALBLUE", Color::ROYALBLUE, "#4169e1"},
        {"SADDLEBROWN", Color::SADDLEBROWN, "#8b4513"},
        {"SALMON", Color::SALMON, "#fa8072"},
        {"SANDYBROWN", Color::SANDYBROWN, "#f4a460"},
        {"SEAGREEN", Color::SEAGREEN, "#2e8b57"},
        {"SEASHELL", Color::SEASHELL, "#fff5ee"},
        {"SIENNA", Color::SIENNA, "#a0522d"},
        {"SILVER", Color::SILVER, "#c0c0c0"},
        {"SKYBLUE", Color::SKYBLUE, "#87ceeb"},
        {"SLATEBLUE", Color::SLATEBLUE, "#6a5acd"},
        {"SLATEGRAY", Color::SLATEGRAY, "#708090"},
        {"SLATEGREY", Color::SLATEGREY, "#708090"},
        {"SNOW", Color::SNOW, "#fffafa"},
        {"SPRINGGREEN", Color::SPRINGGREEN, "#00ff7f"},
        {"STEELBLUE", Color::STEELBLUE, "#4682b4"},
        {"TAN", Color::TAN, "#d2b48c"},
        {"TEAL", Color::TEAL, "Teal"},
        {"THISTLE", Color::THISTLE, "#d8bfd8"},
        {"TOMATO", Color::TOMATO, "#ff6347"},
        {"TURQUOISE", Color::TURQUOISE, "#40e0d0"},
        {"VIOLET", Color::VIOLET, "#ee82ee"},
        {"WHEAT", Color::WHEAT, "#f5deb3"},
        {"WHITE", Color::WHITE, "White"},
        {"WHITESMOKE", Color::WHITESMOKE, "#f5f5f5"},
        {"YELLOW", Color::YELLOW, "Yellow"},
        {"YELLOWGREEN", Color::YELLOWGREEN, "#9acd32"},
        {"#8b008b80", Color::web("#8b008b80"), "#8b008b"},
        {"#12345600", Color::web("#12345600"), "#123456"},
        {"#123456", Color::web("#123456"), "#123456"},
        {"#ff0000fe", Color::web("#ff0000fe"), "#ff0000"},
    };
    const auto& label = dynamic_cast<const Label&>(*named->lookup(".color-picker-label"));
    for (const auto& [name, color, text] : all)
    {
        named->setValue(color);
        frame();
        EXPECT_EQ(label.getText(), text) << name;
    }
}

// JavaFX 21, tools/javafx-probes/DatePickerLab.java (datepicker-fx.txt, at 9 to 20 pixels): a date picker is its editor as
// it is and its button with the padding in whole pixels and the calendar, whose padding is in whole pixels too. CNAUI
// writes dates as 2026-12-23 where JavaFX in the locale en_US writes 12/23/2026 (differences.md, Dates).
TEST_F(PublicSkins, DatePickerLikeJavaFX)
{
    const char* const javafx = R"fx(font 9 '' columns 12: min 50.00 x 17.00 pref 135.79 x 17.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 10.00 x 17.00 pref 116.79 x 17.00 padding Insets [top=3.0, right=5.2, bottom=3.0, left=5.2] | arrow-button min 19.00 x 13.00 pref 19.00 x 13.00 padding Insets [top=3.0, right=6.0, bottom=3.0, left=6.0] | arrow min 7.00 x 7.00 pref 7.00 x 7.00
font 9 '2026-12-23' columns 12: min 50.00 x 17.00 pref 135.79 x 17.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 10.00 x 17.00 pref 116.79 x 17.00 padding Insets [top=3.0, right=5.2, bottom=3.0, left=5.2] | arrow-button min 19.00 x 13.00 pref 19.00 x 13.00 padding Insets [top=3.0, right=6.0, bottom=3.0, left=6.0] | arrow min 7.00 x 7.00 pref 7.00 x 7.00
font 9 '' columns 5: min 50.00 x 17.00 pref 73.49 x 17.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 10.00 x 17.00 pref 54.49 x 17.00 padding Insets [top=3.0, right=5.2, bottom=3.0, left=5.2] | arrow-button min 19.00 x 13.00 pref 19.00 x 13.00 padding Insets [top=3.0, right=6.0, bottom=3.0, left=6.0] | arrow min 7.00 x 7.00 pref 7.00 x 7.00
font 10 '' columns 12: min 50.00 x 20.00 pref 151.65 x 20.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 12.00 x 20.00 pref 130.65 x 20.00 padding Insets [top=3.3, right=5.8, bottom=3.3, left=5.8] | arrow-button min 20.40 x 13.60 pref 20.40 x 13.60 padding Insets [top=3.3, right=6.7, bottom=3.3, left=6.7] | arrow min 7.00 x 7.00 pref 7.00 x 7.00
font 10 '2026-12-23' columns 12: min 50.00 x 20.00 pref 151.65 x 20.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 12.00 x 20.00 pref 130.65 x 20.00 padding Insets [top=3.3, right=5.8, bottom=3.3, left=5.8] | arrow-button min 20.40 x 13.60 pref 20.40 x 13.60 padding Insets [top=3.3, right=6.7, bottom=3.3, left=6.7] | arrow min 7.00 x 7.00 pref 7.00 x 7.00
font 10 '' columns 5: min 50.00 x 20.00 pref 82.44 x 20.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 12.00 x 20.00 pref 61.44 x 20.00 padding Insets [top=3.3, right=5.8, bottom=3.3, left=5.8] | arrow-button min 20.40 x 13.60 pref 20.40 x 13.60 padding Insets [top=3.3, right=6.7, bottom=3.3, left=6.7] | arrow min 7.00 x 7.00 pref 7.00 x 7.00
font 11 '' columns 12: min 50.00 x 22.00 pref 165.52 x 22.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 12.00 x 22.00 pref 142.52 x 22.00 padding Insets [top=3.7, right=6.4, bottom=3.7, left=6.4] | arrow-button min 23.60 x 16.40 pref 23.60 x 16.40 padding Insets [top=3.7, right=7.3, bottom=3.7, left=7.3] | arrow min 9.00 x 9.00 pref 9.00 x 9.00
font 11 '2026-12-23' columns 12: min 50.00 x 22.00 pref 165.52 x 22.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 12.00 x 22.00 pref 142.52 x 22.00 padding Insets [top=3.7, right=6.4, bottom=3.7, left=6.4] | arrow-button min 23.60 x 16.40 pref 23.60 x 16.40 padding Insets [top=3.7, right=7.3, bottom=3.7, left=7.3] | arrow min 9.00 x 9.00 pref 9.00 x 9.00
font 11 '' columns 5: min 50.00 x 22.00 pref 89.38 x 22.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 12.00 x 22.00 pref 66.38 x 22.00 padding Insets [top=3.7, right=6.4, bottom=3.7, left=6.4] | arrow-button min 23.60 x 16.40 pref 23.60 x 16.40 padding Insets [top=3.7, right=7.3, bottom=3.7, left=7.3] | arrow min 9.00 x 9.00 pref 9.00 x 9.00
font 12 '' columns 12: min 50.00 x 23.00 pref 181.38 x 23.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 14.00 x 23.00 pref 156.38 x 23.00 padding Insets [top=4.0, right=7.0, bottom=4.0, left=7.0] | arrow-button min 25.00 x 17.00 pref 25.00 x 17.00 padding Insets [top=4.0, right=8.0, bottom=4.0, left=8.0] | arrow min 9.00 x 9.00 pref 9.00 x 9.00
font 12 '2026-12-23' columns 12: min 50.00 x 23.00 pref 181.38 x 23.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 14.00 x 23.00 pref 156.38 x 23.00 padding Insets [top=4.0, right=7.0, bottom=4.0, left=7.0] | arrow-button min 25.00 x 17.00 pref 25.00 x 17.00 padding Insets [top=4.0, right=8.0, bottom=4.0, left=8.0] | arrow min 9.00 x 9.00 pref 9.00 x 9.00
font 12 '' columns 5: min 50.00 x 23.00 pref 98.33 x 23.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 14.00 x 23.00 pref 73.33 x 23.00 padding Insets [top=4.0, right=7.0, bottom=4.0, left=7.0] | arrow-button min 25.00 x 17.00 pref 25.00 x 17.00 padding Insets [top=4.0, right=8.0, bottom=4.0, left=8.0] | arrow min 9.00 x 9.00 pref 9.00 x 9.00
font 13 '' columns 12: min 50.00 x 24.00 pref 197.25 x 24.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 16.00 x 24.00 pref 170.25 x 24.00 padding Insets [top=4.3, right=7.6, bottom=4.3, left=7.6] | arrow-button min 26.40 x 17.60 pref 26.40 x 17.60 padding Insets [top=4.3, right=8.7, bottom=4.3, left=8.7] | arrow min 9.00 x 9.00 pref 9.00 x 9.00
font 13 '2026-12-23' columns 12: min 50.00 x 24.00 pref 197.25 x 24.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 16.00 x 24.00 pref 170.25 x 24.00 padding Insets [top=4.3, right=7.6, bottom=4.3, left=7.6] | arrow-button min 26.40 x 17.60 pref 26.40 x 17.60 padding Insets [top=4.3, right=8.7, bottom=4.3, left=8.7] | arrow min 9.00 x 9.00 pref 9.00 x 9.00
font 13 '' columns 5: min 50.00 x 24.00 pref 107.27 x 24.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 16.00 x 24.00 pref 80.27 x 24.00 padding Insets [top=4.3, right=7.6, bottom=4.3, left=7.6] | arrow-button min 26.40 x 17.60 pref 26.40 x 17.60 padding Insets [top=4.3, right=8.7, bottom=4.3, left=8.7] | arrow min 9.00 x 9.00 pref 9.00 x 9.00
font 14 '' columns 12: min 50.00 x 28.00 pref 211.11 x 28.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 16.00 x 28.00 pref 182.11 x 28.00 padding Insets [top=4.7, right=8.2, bottom=4.7, left=8.2] | arrow-button min 29.60 x 20.40 pref 29.60 x 20.40 padding Insets [top=4.7, right=9.3, bottom=4.7, left=9.3] | arrow min 11.00 x 11.00 pref 11.00 x 11.00
font 14 '2026-12-23' columns 12: min 50.00 x 28.00 pref 211.11 x 28.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 16.00 x 28.00 pref 182.11 x 28.00 padding Insets [top=4.7, right=8.2, bottom=4.7, left=8.2] | arrow-button min 29.60 x 20.40 pref 29.60 x 20.40 padding Insets [top=4.7, right=9.3, bottom=4.7, left=9.3] | arrow min 11.00 x 11.00 pref 11.00 x 11.00
font 14 '' columns 5: min 50.00 x 28.00 pref 114.21 x 28.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 16.00 x 28.00 pref 85.21 x 28.00 padding Insets [top=4.7, right=8.2, bottom=4.7, left=8.2] | arrow-button min 29.60 x 20.40 pref 29.60 x 20.40 padding Insets [top=4.7, right=9.3, bottom=4.7, left=9.3] | arrow min 11.00 x 11.00 pref 11.00 x 11.00
font 16 '' columns 12: min 50.00 x 30.00 pref 241.84 x 30.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 18.00 x 30.00 pref 207.84 x 30.00 padding Insets [top=5.3, right=9.3, bottom=5.3, left=9.3] | arrow-button min 33.40 x 22.60 pref 33.40 x 22.60 padding Insets [top=5.3, right=10.7, bottom=5.3, left=10.7] | arrow min 12.00 x 12.00 pref 12.00 x 12.00
font 16 '2026-12-23' columns 12: min 50.00 x 30.00 pref 241.84 x 30.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 18.00 x 30.00 pref 207.84 x 30.00 padding Insets [top=5.3, right=9.3, bottom=5.3, left=9.3] | arrow-button min 33.40 x 22.60 pref 33.40 x 22.60 padding Insets [top=5.3, right=10.7, bottom=5.3, left=10.7] | arrow min 12.00 x 12.00 pref 12.00 x 12.00
font 16 '' columns 5: min 50.00 x 30.00 pref 131.10 x 30.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 18.00 x 30.00 pref 97.10 x 30.00 padding Insets [top=5.3, right=9.3, bottom=5.3, left=9.3] | arrow-button min 33.40 x 22.60 pref 33.40 x 22.60 padding Insets [top=5.3, right=10.7, bottom=5.3, left=10.7] | arrow min 12.00 x 12.00 pref 12.00 x 12.00
font 20 '' columns 12: min 50.00 x 39.00 pref 302.30 x 39.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 24.00 x 39.00 pref 261.30 x 39.00 padding Insets [top=6.7, right=11.7, bottom=6.7, left=11.7] | arrow-button min 41.60 x 28.40 pref 41.60 x 28.40 padding Insets [top=6.7, right=13.3, bottom=6.7, left=13.3] | arrow min 15.00 x 15.00 pref 15.00 x 15.00
font 20 '2026-12-23' columns 12: min 50.00 x 39.00 pref 302.30 x 39.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 24.00 x 39.00 pref 261.30 x 39.00 padding Insets [top=6.7, right=11.7, bottom=6.7, left=11.7] | arrow-button min 41.60 x 28.40 pref 41.60 x 28.40 padding Insets [top=6.7, right=13.3, bottom=6.7, left=13.3] | arrow min 15.00 x 15.00 pref 15.00 x 15.00
font 20 '' columns 5: min 50.00 x 39.00 pref 163.88 x 39.00 padding Insets [top=0.0, right=0.0, bottom=0.0, left=0.0] | editor min 24.00 x 39.00 pref 122.88 x 39.00 padding Insets [top=6.7, right=11.7, bottom=6.7, left=11.7] | arrow-button min 41.60 x 28.40 pref 41.60 x 28.40 padding Insets [top=6.7, right=13.3, bottom=6.7, left=13.3] | arrow min 15.00 x 15.00 pref 15.00 x 15.00
)fx";
    using namespace cnaui::scene::control;
    using cnaui::scene::layout::Region;
    const auto n = [](double v) {
        char text[32];
        std::snprintf(text, sizeof text, "%.2f", v + 1e-9);
        return std::string(text);
    };
    const auto m = [&n](const Region& r) { return "min " + n(r.minWidth(-1)) + " x " + n(r.minHeight(-1)) + " pref " + n(r.prefWidth(-1)) + " x " + n(r.prefHeight(-1)); };
    auto root = std::make_shared<cnaui::scene::layout::VBox>();
    root->setFillWidth(false);
    std::vector<std::function<std::string()>> later;
    for (const int size : {9, 10, 11, 12, 13, 14, 16, 20})
    {
        auto box = std::make_shared<cnaui::scene::layout::VBox>();
        box->setFillWidth(false);
        box->setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: " + std::to_string(size) + "px;");
        auto empty = std::make_shared<DatePicker>(), dated = std::make_shared<DatePicker>(DatePicker::LocalDate{std::chrono::year{2026}, std::chrono::month{12}, std::chrono::day{23}}), columns = std::make_shared<DatePicker>();
        columns->getEditor()->setPrefColumnCount(5);
        box->getChildren().addAll({empty, dated, columns});
        root->getChildren().add(box);
        later.emplace_back([=] {
            std::string text;
            for (const auto& d : {empty, dated, columns})
            {
                const auto& editor = *d->getEditor();
                const auto& button = dynamic_cast<const Region&>(*d->lookup(".arrow-button"));
                const auto& arrow = dynamic_cast<const Region&>(*d->lookup(".arrow"));
                text += "font " + std::to_string(size) + " '" + editor.getText() + "' columns " + std::to_string(editor.getPrefColumnCount()) + ": " + m(*d) + " padding " +
                        d->getPadding().toString() + " | editor " + m(editor) + " padding " + editor.getPadding().toString() + " | arrow-button " + m(button) + " padding " +
                        button.getPadding().toString() + " | arrow " + m(arrow) + "\n";
            }
            return text;
        });
    }
    show(root, 900, 900);
    frame();
    std::string log;
    for (const auto& line : later)
        log += line();
    EXPECT_EQ(log, javafx);
}

// JavaFX 21, tools/javafx-probes/TableMinLab.java (tablemin-fx.txt, the sizes of the tables): a table can become as small
// as its insets and its header, which is as wide as its hidden button for the columns; while the placeholder shows, as
// that and a pixel more in each direction.
TEST_F(PublicSkins, TableMinimumLikeJavaFX)
{
    const char* const javafx = R"fx(font 9 no columns, empty: min 12.00 x 38.00 pref 247.21 x 400.00
font 9 no columns, items: min 12.00 x 38.00 pref 247.21 x 400.00
font 9 one column, empty: min 12.00 x 32.00 pref 247.21 x 400.00
font 9 one column, items: min 10.00 x 20.00 pref 247.21 x 400.00
font 9 two columns, items: min 10.00 x 20.00 pref 247.21 x 400.00
font 9 own placeholder: min 12.00 x 32.00 pref 247.21 x 400.00
font 9 no placeholder: min 12.00 x 32.00 pref 247.21 x 400.00
font 13 no columns, empty: min 16.00 x 43.00 pref 247.21 x 400.00
font 13 no columns, items: min 16.00 x 43.00 pref 247.21 x 400.00
font 13 one column, empty: min 16.00 x 45.00 pref 247.21 x 400.00
font 13 one column, items: min 14.00 x 28.00 pref 247.21 x 400.00
font 13 two columns, items: min 14.00 x 28.00 pref 247.21 x 400.00
font 13 own placeholder: min 16.00 x 45.00 pref 247.21 x 400.00
font 13 no placeholder: min 16.00 x 45.00 pref 247.21 x 400.00
font 20 no columns, empty: min 23.00 x 52.00 pref 247.21 x 400.00
font 20 no columns, items: min 23.00 x 52.00 pref 247.21 x 400.00
font 20 one column, empty: min 23.00 x 68.00 pref 247.21 x 400.00
font 20 one column, items: min 19.00 x 42.00 pref 247.21 x 400.00
font 20 two columns, items: min 19.00 x 42.00 pref 247.21 x 400.00
font 20 own placeholder: min 23.00 x 68.00 pref 247.21 x 400.00
font 20 no placeholder: min 23.00 x 68.00 pref 247.21 x 400.00
)fx";
    using namespace cnaui::scene::control;
    using cnaui::collections::FXCollections;
    using cnaui::scene::layout::Region;
    const auto n = [](double v) {
        char text[32];
        std::snprintf(text, sizeof text, "%.2f", v + 1e-9);
        return std::string(text);
    };
    const auto m = [&n](const Region& r) { return "min " + n(r.minWidth(-1)) + " x " + n(r.minHeight(-1)) + " pref " + n(r.prefWidth(-1)) + " x " + n(r.prefHeight(-1)); };
    const auto table = [](int columns, std::vector<std::string> items) {
        auto t = std::make_shared<TableView<std::string>>(FXCollections::observableArrayList<std::string>(std::move(items)));
        for (int i = 0; i < columns; ++i)
        {
            auto c = std::make_shared<TableColumn<std::string, std::string>>(i == 0 ? "First" : "A longer heading");
            c->setCellValueFactory([](auto& data) { return data.getValue(); });
            t->getColumns().add(c);
        }
        return t;
    };
    auto root = std::make_shared<cnaui::scene::layout::VBox>();
    root->setFillWidth(false);
    std::vector<std::pair<std::string, std::shared_ptr<TableView<std::string>>>> all;
    for (const int size : {9, 13, 20})
    {
        auto box = std::make_shared<cnaui::scene::layout::VBox>();
        box->setFillWidth(false);
        box->setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: " + std::to_string(size) + "px;");
        const std::string font = "font " + std::to_string(size) + " ";
        auto placeholder = table(1, {});
        placeholder->setPlaceholder(std::make_shared<Label>("Nothing here at all"));
        auto none = table(1, {});
        none->setPlaceholder(nullptr);
        for (auto [name, t] : std::vector<std::pair<std::string, std::shared_ptr<TableView<std::string>>>>{
                 {"no columns, empty", table(0, {})}, {"no columns, items", table(0, {"a", "b"})}, {"one column, empty", table(1, {})},
                 {"one column, items", table(1, {"a", "b"})}, {"two columns, items", table(2, {"a", "b"})}, {"own placeholder", placeholder}, {"no placeholder", none}})
        {
            box->getChildren().add(t);
            all.emplace_back(font + name, t);
        }
        root->getChildren().add(box);
    }
    show(root, 900, 3000);
    frame();
    std::string log;
    for (const auto& [name, t] : all)
        log += name + ": " + m(*t) + "\n";
    EXPECT_EQ(log, javafx);
}

TEST_F(PublicSkins, DISABLED_PrintDefaultSizes)
{
    const auto c = measuredControls();
    auto box = std::make_shared<cnaui::scene::layout::VBox>();
    for (const auto& [name, control] : c)
        box->getChildren().add(control);
    show(box, 600, 3000);
    frame();
    for (const auto& [name, k] : c)
        std::printf("%-34s pref %7.2f x %7.2f  min %7.2f x %7.2f\n", name.c_str(), k->prefWidth(-1), k->prefHeight(-1), k->minWidth(-1), k->minHeight(-1));
}

// Every size that ProbeSizes.java measured, to a hundredth of a pixel; the sizes that differ are named with what they are
// here, so that a change of them shows.
TEST_F(PublicSkins, SizesOfJavaFX)
{
    const auto c = measuredControls();
    auto box = std::make_shared<cnaui::scene::layout::VBox>();
    for (const auto& [name, control] : c)
        box->getChildren().add(control);
    show(box, 600, 3000);
    frame();
    // name -> {preferred width and height, minimal width and height} here, where one of them is not that of JavaFX
    const std::map<std::string, std::array<double, 4>> different{
        // as large as the dots unturned; JavaFX tells the size of the ring as it is turned at the time (IndicatorSegmentsLab)
        {"ProgressIndicator indeterminate", {51.96, 52.5, 0.0, 0.0}},
    };
    int exact = 0;
    for (const auto& [name, k] : c)
    {
        const std::string all = SIZES_OF_JAVAFX;
        const auto at = all.find("\n" + name + " ");
        ASSERT_NE(at, std::string::npos) << name;
        double fx[4] = {};
        ASSERT_EQ(std::sscanf(all.c_str() + at + 35, " pref %lf x %lf min %lf x %lf", &fx[0], &fx[1], &fx[2], &fx[3]), 4) << name;
        const double ours[4] = {k->prefWidth(-1), k->prefHeight(-1), k->minWidth(-1), k->minHeight(-1)};
        const auto known = different.find(name);
        for (int i = 0; i < 4; ++i)
            EXPECT_NEAR(ours[i], known != different.end() ? known->second[static_cast<std::size_t>(i)] : fx[i], 0.011)
                << name << (i < 2 ? " preferred " : " minimal ") << (i % 2 == 0 ? "width" : "height") << ", JavaFX has " << fx[i];
        exact += known == different.end() ? 1 : 0;
    }
    EXPECT_GE(exact, 38);
}

#include <set>

#include "CNAUI/scene/control/TreeTableView.hpp"

// Not a test: prints the style classes of the parts of every control in the format of
// tools/javafx-probes/StructureLab.java, to compare the two. Run it with --gtest_also_run_disabled_tests
// --gtest_filter=*PrintStructure.
TEST_F(PublicSkins, DISABLED_PrintStructure)
{
    using namespace cnaui::scene::control;
    using cnaui::collections::FXCollections;
    std::vector<std::pair<std::string, std::shared_ptr<Control>>> c;
    const auto put = [&](const char* name, std::shared_ptr<Control> control) { c.emplace_back(name, std::move(control)); };
    const auto strings = [] { return FXCollections::observableArrayList<std::string>("a", "b"); };
    put("Button", std::make_shared<cnaui::scene::control::Button>("b"));
    put("CheckBox", std::make_shared<CheckBox>("c"));
    put("RadioButton", std::make_shared<RadioButton>("r"));
    put("ToggleButton", std::make_shared<ToggleButton>("t"));
    put("Hyperlink", std::make_shared<Hyperlink>("h"));
    put("Label", std::make_shared<Label>("l"));
    put("TextField", std::make_shared<TextField>("t"));
    put("PasswordField", std::make_shared<PasswordField>());
    put("TextArea", std::make_shared<TextArea>("a"));
    auto combo = std::make_shared<ComboBox<std::string>>(strings());
    combo->setValue("a");
    put("ComboBox", combo);
    auto editable = std::make_shared<ComboBox<std::string>>(strings());
    editable->setEditable(true);
    put("ComboBox editable", editable);
    auto choice = std::make_shared<ChoiceBox<std::string>>(strings());
    choice->setValue("a");
    put("ChoiceBox", choice);
    put("Spinner", std::make_shared<Spinner<int>>(0, 5, 1));
    put("DatePicker", std::make_shared<DatePicker>());
    put("ColorPicker", std::make_shared<ColorPicker>());
    put("Slider", std::make_shared<Slider>());
    auto ticks = std::make_shared<Slider>();
    ticks->setShowTickMarks(true);
    ticks->setShowTickLabels(true);
    put("Slider with ticks", ticks);
    put("ProgressBar", std::make_shared<ProgressBar>(0.5));
    put("ProgressIndicator", std::make_shared<ProgressIndicator>(0.5));
    put("ProgressIndicator indeterminate", std::make_shared<ProgressIndicator>());
    put("ScrollBar", std::make_shared<ScrollBar>());
    auto scroll = std::make_shared<ScrollPane>(std::make_shared<Label>("content"));
    scroll->setPrefSize(50, 30);
    put("ScrollPane", scroll);
    auto list = std::make_shared<ListView<std::string>>(strings());
    list->setPrefHeight(80);
    put("ListView", list);
    auto table = std::make_shared<TableView<std::string>>(strings());
    auto column = std::make_shared<TableColumn<std::string, std::string>>("x");
    column->setCellValueFactory([](auto& data) { return data.getValue(); });
    table->getColumns().add(column);
    table->setPrefHeight(100);
    put("TableView", table);
    using Item = TreeItem<std::string>;
    auto root = std::make_shared<Item>("root");
    root->setExpanded(true);
    root->getChildren().add(std::make_shared<Item>("a"));
    auto tree = std::make_shared<TreeView<std::string>>(root);
    tree->setPrefHeight(80);
    put("TreeView", tree);
    auto root2 = std::make_shared<Item>("root");
    root2->setExpanded(true);
    root2->getChildren().add(std::make_shared<Item>("a"));
    auto treeTable = std::make_shared<TreeTableView<std::string>>(root2);
    auto c2 = std::make_shared<TreeTableColumn<std::string, std::string>>("x");
    c2->setCellValueFactory([](auto& data) { return data.getValue()->getValue(); });
    treeTable->getColumns().add(c2);
    treeTable->setPrefHeight(100);
    put("TreeTableView", treeTable);
    put("TabPane", std::make_shared<TabPane>(std::make_shared<Tab>("one", std::make_shared<Label>("1")), std::make_shared<Tab>("two", std::make_shared<Label>("2"))));
    put("TitledPane", std::make_shared<TitledPane>("t", std::make_shared<Label>("in")));
    put("Accordion", std::make_shared<Accordion>(std::make_shared<TitledPane>("t", std::make_shared<Label>("in"))));
    put("SplitPane", std::make_shared<SplitPane>(std::make_shared<Label>("a"), std::make_shared<Label>("b")));
    put("ToolBar", std::make_shared<ToolBar>(std::make_shared<cnaui::scene::control::Button>("b"), std::make_shared<Separator>()));
    put("MenuBar", std::make_shared<MenuBar>(std::make_shared<Menu>("File", nullptr, std::make_shared<MenuItem>("New"))));
    put("MenuButton", std::make_shared<MenuButton>("m", nullptr, std::make_shared<MenuItem>("i")));
    put("SplitMenuButton", std::make_shared<SplitMenuButton>(std::make_shared<MenuItem>("i")));
    put("Separator", std::make_shared<Separator>());
    put("Pagination", std::make_shared<Pagination>(3));
    auto bar = std::make_shared<ButtonBar>();
    bar->getButtons().add(std::make_shared<cnaui::scene::control::Button>("ok"));
    put("ButtonBar", bar);
    auto box = std::make_shared<cnaui::scene::layout::VBox>();
    for (const auto& [name, control] : c)
        box->getChildren().add(control);
    show(box, 400, 2400);
    frame();
    frame();
    const std::function<void(const Node&, std::string, std::set<std::string>&, int)> collect = [&](const Node& node, std::string path, std::set<std::string>& out, int depth) {
        if (depth > 0)
        {
            std::string own;
            for (const auto& name : node.getStyleClass())
                own += (own.empty() ? "" : ".") + name;
            if (own.empty())
                own = "(" + std::string(node.getTypeSelector()) + ")";
            path = path.empty() ? own : path + " > " + own;
            out.insert(path);
        }
        if (const auto* parent = dynamic_cast<const Parent*>(&node))
            for (const auto& child : parent->getChildrenUnmodifiable())
                collect(*child, path, out, depth + 1);
    };
    for (const auto& [name, control] : c)
    {
        std::set<std::string> paths;
        collect(*control, "", paths, 0);
        std::string classes;
        for (const auto& each : control->getStyleClass())
            classes += (classes.empty() ? "" : ".") + each;
        std::printf("## %s [%s]\n", name.c_str(), classes.c_str());
        for (const auto& path : paths)
            std::printf("  %s\n", path.c_str());
    }
}

// Selectors that a style sheet written for JavaFX uses for the inner parts of controls; the structure was read from
// JavaFX 21 with tools/javafx-probes/StructureLab.java.
TEST_F(PublicSkins, SelectorsOfJavaFXFindTheParts)
{
    using namespace cnaui::scene::control;
    auto tabs = std::make_shared<TabPane>();
    for (int i = 0; i < 12; ++i)
        tabs->getTabs().add(std::make_shared<Tab>("A long title " + std::to_string(i), std::make_shared<Label>("content")));
    auto bar = std::make_shared<MenuBar>();
    bar->getMenus().addAll(std::make_shared<Menu>("File"), std::make_shared<Menu>("Edit"));
    auto buttons = std::make_shared<ButtonBar>();
    buttons->getButtons().addAll(std::make_shared<cnaui::scene::control::Button>("OK"), std::make_shared<cnaui::scene::control::Button>("Cancel"));
    auto list = std::make_shared<ListView<std::string>>();
    for (int i = 0; i < 30; ++i)
        list->getItems().add("A row that is far wider than the list " + std::to_string(i));
    list->setPrefSize(120, 100);
    list->setMaxSize(120, 100); // so that both bars are needed
    auto table = std::make_shared<TableView<std::string>>();
    table->getColumns().add(std::make_shared<TableColumn<std::string, std::string>>("Column"));
    table->setPrefHeight(80);
    auto root = std::make_shared<cnaui::scene::layout::VBox>(bar, tabs, buttons, list, table);
    show(root, 400, 500);
    frame();
    for (const char* selector : {
             ".tab-pane > .tab-header-area > .headers-region > .tab > .tab-container > .tab-label",
             ".tab-pane > .tab-header-area > .headers-region > .tab > .tab-container > .tab-close-button",
             ".tab-pane > .tab-header-area > .headers-region > .tab > .tab-container > .focus-indicator",
             ".tab-pane > .tab-header-area > .control-buttons-tab > .container > .tab-down-button > .arrow",
             ".tab-pane > .tab-header-area > .tab-header-background",
             ".menu-bar > .container > .menu-button",
             ".menu-bar > .container > .menu",
             ".button-bar > .container > .button",
             ".list-view > .virtual-flow > .corner",
             ".list-view > .virtual-flow > .clipped-container > .sheet > .list-cell",
             ".table-view > .column-header-background > .nested-column-header > .column-header",
         })
        EXPECT_NE(root->lookup(selector), nullptr) << selector;
    // The corner is there where both bars are.
    const auto corner = list->lookup(".corner");
    ASSERT_NE(corner, nullptr);
    EXPECT_TRUE(corner->isVisible());
    EXPECT_GT(corner->getLayoutBounds().getWidth(), 5);
    EXPECT_NEAR(corner->getLayoutX() + corner->getLayoutBounds().getWidth(), list->getWidth() - 2, 1.01); // inside the frame of the list
    // A tab's label is no .label, so that a rule for labels leaves the tabs alone.
    EXPECT_FALSE(root->lookup(".tab-label")->getStyleClass().contains("label"));
    // The buttons of a bar keep the size the bar gives them.
    EXPECT_GE(root->lookup(".button-bar > .container > .button")->getLayoutBounds().getWidth(), 70);
}

// JavaFX 21, tools/javafx-probes/EmptyLabel2Lab-fx.txt: a label with an empty text and a graphic prefers the size of the graphic
// and keeps a line as its least height; a layout gives it the larger of the two, so a legend item is a line high.
TEST_F(PublicSkins, EmptyLabelsWithAGraphicLikeJavaFX)
{
    using namespace cnaui::scene::control;
    using cnaui::scene::layout::Region;
    const auto box = [](double size) {
        auto r = std::make_shared<Region>();
        r->setPrefSize(size, size);
        r->setMinSize(size, size);
        r->setMaxSize(size, size);
        return r;
    };
    auto withTen = std::make_shared<Label>("", box(10)), textAndTen = std::make_shared<Label>("A", box(10)), withNothing = std::make_shared<Label>("", box(0)),
         graphicOnly = std::make_shared<Label>("", box(10));
    graphicOnly->setContentDisplay(ContentDisplay::GRAPHIC_ONLY);
    auto root = std::make_shared<cnaui::scene::layout::VBox>();
    for (const auto& c : std::vector<std::shared_ptr<Control>>{withTen, textAndTen, withNothing, graphicOnly})
        root->getChildren().add(c);
    show(root, 300, 400);
    const auto m = [](const Region& r) { return std::format("{:.2f}x{:.2f} min {:.2f}x{:.2f}", r.prefWidth(-1), r.prefHeight(-1), r.minWidth(-1), r.minHeight(-1)); };
    EXPECT_EQ(m(*withTen), "10.00x10.00 min 10.00x15.13");
    EXPECT_EQ(m(*textAndTen), "22.89x16.00 min 22.89x16.00");
    EXPECT_EQ(m(*withNothing), "0.00x0.00 min 0.00x15.13");
    EXPECT_EQ(m(*graphicOnly), "10.00x10.00 min 10.00x15.13");
}

// JavaFX 21, tools/javafx-probes/EllipsisWidth2Lab-fx.txt: a text cut to its ellipsis shows only where there are 2 more than
// its width; a text that is not cut needs no more than its width. DejaVu Sans 13 and 20.
TEST_F(PublicSkins, ACutTextWantsTwoBesideItLikeJavaFX)
{
    using cnaui::scene::control::Label;
    const auto shown = [this](const std::string& text, double size, double width) {
        auto label = std::make_shared<Label>(text);
        label->setSnapToPixel(false);
        label->setStyle(std::format("-fx-font-family: 'DejaVu Sans'; -fx-font-size: {}px;", size));
        label->setMinWidth(width);
        label->setPrefWidth(width);
        label->setMaxWidth(width);
        auto root = std::make_shared<cnaui::scene::layout::VBox>(label);
        root->setSnapToPixel(false);
        show(root, 300, 100);
        const auto* node = dynamic_cast<cnaui::scene::text::Text*>(label->lookup(".text").get());
        return node != nullptr ? node->getText() : std::string("?");
    };
    // the narrowest width at which JavaFX shows each cut, and a tenth less
    const std::vector<std::tuple<std::string, double, double, std::string, std::string>> javafx{
        {"CLOSED_HAND", 13, 83.8, "CLOSED_H...", "CLOSED_..."},   {"CLOSED_HAND", 13, 74.0, "CLOSED_...", "CLOSED..."},
        {"CLOSED_HAND", 13, 92.6, "CLOSED_HA...", "CLOSED_H..."}, {"CLOSED_HAND", 13, 98.0, "CLOSED_HAND", "CLOSED_HA..."},
        {"CLOSED_HAND", 20, 127.7, "CLOSED_H...", "CLOSED_..."},  {"Hello, wide world", 13, 86.2, "Hello, wide...", "Hello, wid..."},
        {"Hello, wide world", 20, 48.5, "He...", "H..."}};
    for (const auto& [text, size, width, at, below] : javafx)
    {
        EXPECT_EQ(shown(text, size, width), at) << text << " " << size << " at " << width;
        EXPECT_EQ(shown(text, size, width - 0.1), below) << text << " " << size << " at " << width - 0.1;
    }
}

// JavaFX 21, tools/javafx-probes/MenuButtonLabelLab-fx.txt: the text of a menu button is in a label of its own with the padding
// that makes the room before the arrow; the label mirrors what the program sets on the button, not what a style sheet gives
// it, and a style sheet reaches it as `.menu-button > .label`.
TEST_F(PublicSkins, AMenuButtonHoldsALabelLikeJavaFX)
{
    using namespace cnaui::scene::control;
    using cnaui::scene::paint::Color;
    auto plain = std::make_shared<MenuButton>("Menu");
    auto red = std::make_shared<MenuButton>("Red");
    red->setStyle("-fx-text-fill: red;");
    auto sheet = std::make_shared<MenuButton>("Sheet");
    sheet->getStyleClass().add("blue");
    auto big = std::make_shared<MenuButton>("Big");
    big->setStyle("-fx-font-size: 20px;");
    auto wide = std::make_shared<MenuButton>("Wide");
    wide->setPrefWidth(150);
    wide->setAlignment(cnaui::geometry::Pos::CENTER_RIGHT);
    auto code = std::make_shared<MenuButton>("Code");
    code->setTextFill(Color::GREEN);
    code->setUnderline(true);
    code->setGraphicTextGap(10);
    code->setEllipsisString("~");
    auto split = std::make_shared<SplitMenuButton>();
    split->setText("Split");
    auto root = std::make_shared<cnaui::scene::layout::VBox>(plain, red, sheet, big, wide, code, split);
    root->getStylesheets().add("data:text/css,.blue > .label { -fx-text-fill: blue; }");
    show(root, 400, 400);
    const auto box = [](const cnaui::scene::Node& node) {
        const auto b = node.getBoundsInParent();
        return std::format("{:.2f},{:.2f} {:.2f}x{:.2f}", b.getMinX(), b.getMinY(), b.getWidth(), b.getHeight());
    };
    const auto parts = [&](const std::shared_ptr<MenuButton>& button) {
        const auto label = std::dynamic_pointer_cast<Label>(button->lookup(".label"));
        const auto arrow = button->lookup(".arrow-button");
        EXPECT_TRUE(label && arrow);
        return std::format("button {:.0f}x{:.0f} label {} arrow {}", button->getWidth(), button->getHeight(), label ? box(*label) : "?", arrow ? box(*arrow) : "?");
    };
    EXPECT_EQ(parts(plain), "button 72x24 label 0.00,0.00 54.00x24.00 arrow 54.00,0.00 18.00x24.00");
    EXPECT_EQ(parts(big), "button 86x39 label 0.00,0.00 58.00x39.00 arrow 58.00,0.00 28.00x39.00");
    EXPECT_EQ(parts(wide), "button 150x24 label 0.00,0.00 132.00x24.00 arrow 132.00,0.00 18.00x24.00");
    EXPECT_EQ(parts(split), "button 74x24 label 0.00,0.00 47.00x24.00 arrow 47.00,0.00 27.00x24.00");
    const auto label = [](const std::shared_ptr<MenuButton>& button) { return std::dynamic_pointer_cast<Label>(button->lookup(".label")); };
    EXPECT_EQ(label(plain)->getPadding().toString(), "Insets [top=4.3, right=8.7, bottom=4.3, left=8.7]");
    EXPECT_EQ(plain->getPadding().toString(), "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]");
    EXPECT_NE(label(red)->getTextFill(), cnaui::scene::paint::Paint(Color::RED)); // a style sheet's fill of the button stays away
    EXPECT_EQ(label(sheet)->getTextFill(), cnaui::scene::paint::Paint(Color::BLUE));
    EXPECT_EQ(label(code)->getTextFill(), cnaui::scene::paint::Paint(Color::GREEN)); // the program's is mirrored
    EXPECT_TRUE(label(code)->isUnderline());
    EXPECT_EQ(label(code)->getGraphicTextGap(), 10);
    EXPECT_EQ(label(code)->getEllipsisString(), "~");
    EXPECT_EQ(label(wide)->getAlignment(), cnaui::geometry::Pos::CENTER_RIGHT);
    EXPECT_EQ(label(plain)->getAlignment(), cnaui::geometry::Pos::CENTER_LEFT); // the button's CENTER comes from a style sheet
    EXPECT_EQ(plain->getAlignment(), cnaui::geometry::Pos::CENTER);
}

// JavaFX 21, tools/javafx-probes/TitledTitleLab-fx.txt: the title of a titled pane holds the arrow button and the text itself, as
// `.titled-pane > .title > .text` reaches it; the text follows the arrow, or the middle of the whole title when centred; a pane
// that cannot collapse has no arrow button; the fill of the pane's text is the text's.
TEST_F(PublicSkins, TheTitleOfATitledPaneHoldsItsTextLikeJavaFX)
{
    using namespace cnaui::scene::control;
    using cnaui::scene::paint::Color;
    const auto content = [] { return std::make_shared<Label>("content"); };
    auto plain = std::make_shared<TitledPane>("Options", content());
    auto centred = std::make_shared<TitledPane>("Centred", content());
    centred->setAlignment(cnaui::geometry::Pos::CENTER);
    auto graphic = std::make_shared<TitledPane>("Graphic", content());
    graphic->setGraphic(std::make_shared<cnaui::scene::shape::Rectangle>(10, 10));
    auto fixed = std::make_shared<TitledPane>("Fixed", content());
    fixed->setCollapsible(false);
    auto red = std::make_shared<TitledPane>("Red", content());
    red->setStyle("-fx-text-fill: red;");
    show(std::make_shared<cnaui::scene::layout::VBox>(plain, centred, graphic, fixed, red), 300, 600);
    const auto box = [](const cnaui::scene::Node& node) {
        const auto b = node.getBoundsInParent();
        return std::format("{:.0f},{:.0f} {:.0f}x{:.0f}", b.getMinX(), b.getMinY(), b.getWidth(), b.getHeight());
    };
    const auto title = [&](const std::shared_ptr<TitledPane>& pane) {
        const auto region = pane->lookup(".title");
        std::string text = region ? box(*region) : "?";
        if (region)
            for (const auto& child : region->childNodes())
            {
            {
                text += " | " + (child->getStyleClass().isEmpty() ? std::string("()") : child->getStyleClass().get(0));
                // the text by where it starts and its baseline: CNAUI places a text by its top, JavaFX by its baseline
                if (const auto* t = dynamic_cast<const cnaui::scene::text::Text*>(child.get()))
                    text += std::format(" '{}' at {:.0f} baseline {:.2f}", t->getText(), t->getBoundsInParent().getMinX(), t->getBoundsInParent().getMinY() + t->getBaselineOffset());
                else if (const auto* r = dynamic_cast<const cnaui::scene::layout::Region*>(child.get()))
                    text += std::format(" {:.0f},{:.0f} {:.0f}x{:.0f}", r->getLayoutX(), r->getLayoutY(), r->getWidth(), r->getHeight());
                else
                    text += " " + box(*child);
            }
            }
        return text;
    };
    EXPECT_EQ(title(plain), "0,0 300x24 | arrow-button 10,9 17x7 | text 'Options' at 27 baseline 17.00");
    EXPECT_EQ(title(centred), "0,0 300x24 | arrow-button 10,9 17x7 | text 'Centred' at 124 baseline 17.00");
    EXPECT_EQ(title(graphic), "0,0 300x24 | arrow-button 10,9 17x7 | () 27,7 10x10 | text 'Graphic' at 41 baseline 17.00");
    EXPECT_EQ(title(fixed), "0,0 300x24 | text 'Fixed' at 10 baseline 17.00");
    const auto* fill = dynamic_cast<const cnaui::scene::text::Text*>(red->lookup(".title > .text").get());
    ASSERT_NE(fill, nullptr);
    EXPECT_EQ(fill->getFill(), cnaui::scene::paint::Paint(Color::RED));
}

// JavaFX 21, tools/javafx-probes/IndicatorPartsLab, IndicatorSizeLab, IndicatorTickLab and IndicatorSpinLab: the parts of a
// progress indicator and where they are; a circle as large as the paddings of its parts together, the pie within the
// circle's padding, the tick in the square within the pie's padding, the text 2 below the circle where there is room for it.
TEST_F(PublicSkins, AProgressIndicatorHasThePartsOfJavaFX)
{
    using namespace cnaui::scene::control;
    const auto make = [](double progress, double width = -1, double height = -1) {
        auto indicator = std::make_shared<ProgressIndicator>(progress);
        if (width < 0)
            return std::pair<std::shared_ptr<ProgressIndicator>, cnaui::scene::NodePtr>{indicator, indicator};
        indicator->setMaxSize(cnaui::scene::layout::Region::MAX_VALUE, cnaui::scene::layout::Region::MAX_VALUE);
        auto box = std::make_shared<cnaui::scene::layout::StackPane>(indicator);
        box->setMinSize(width, height);
        box->setPrefSize(width, height);
        box->setMaxSize(width, height);
        return std::pair<std::shared_ptr<ProgressIndicator>, cnaui::scene::NodePtr>{indicator, box};
    };
    const auto zero = make(0), part = make(0.4), done = make(1), big = make(0.4), preferred = make(0.4);
    big.first->setStyle("-fx-font-size: 20px;");
    preferred.first->setPrefSize(100, 100);
    const auto room40 = make(1, 40, 60), room100 = make(1, 100, 100), wide = make(1, 100, 41), narrow = make(0.4, 26, 60), fits = make(0.4, 27, 60);
    const auto unknown = make(-1), unknown40 = make(-1, 40, 60);
    auto root = std::make_shared<cnaui::scene::layout::HBox>();
    for (const auto& one : {zero, part, done, big, preferred, room40, room100, wide, narrow, fits, unknown, unknown40})
        root->getChildren().add(one.second);
    show(root, 1000, 200);
    const auto box = [](const cnaui::scene::Node* node) {
        if (node == nullptr)
            return std::string("?");
        const auto b = node->getBoundsInParent();
        return std::format("{:.0f},{:.0f} {:.0f}x{:.0f}", b.getMinX(), b.getMinY(), b.getWidth(), b.getHeight());
    };
    const auto parts = [&](const std::shared_ptr<ProgressIndicator>& indicator) {
        const auto* text = indicator->lookup(".percentage").get();
        return std::format("{:.0f}x{:.0f} | indicator {} | progress {} | tick {}{} | text {} at {:.0f},{:.0f}{}", indicator->getWidth(), indicator->getHeight(), box(indicator->lookup(".indicator").get()),
                           box(indicator->lookup(".progress").get()), box(indicator->lookup(".tick").get()), indicator->lookup(".tick")->isVisible() ? "" : " hidden",
                           dynamic_cast<const cnaui::scene::text::Text*>(text)->getText(), text->getLayoutX(), text->getLayoutY(), text->isVisible() ? "" : " hidden");
    };
    EXPECT_EQ(parts(zero.first), "32x41 | indicator 4,0 24x24 | progress 6,2 20x20 | tick 9,5 14x14 hidden | text 0% at 7,26");
    EXPECT_EQ(parts(part.first), "32x41 | indicator 4,0 24x24 | progress 6,2 20x20 | tick 9,5 14x14 hidden | text 40% at 3,26");
    EXPECT_EQ(parts(done.first), "32x41 | indicator 4,0 24x24 | progress 6,2 20x20 | tick 9,5 14x14 | text Done at 0,26");
    EXPECT_EQ(parts(big.first), "49x62 | indicator 7,0 36x36 | progress 10,3 30x30 | tick 15,8 20x20 hidden | text 40% at 5,38");
    EXPECT_EQ(parts(preferred.first), "32x41 | indicator 4,0 24x24 | progress 6,2 20x20 | tick 9,5 14x14 hidden | text 40% at 3,26"); // no larger than it wants
    EXPECT_EQ(parts(room40.first), "40x60 | indicator 0,0 40x40 | progress 2,2 36x36 | tick 7,7 26x26 | text Done at 4,42");
    EXPECT_EQ(parts(room100.first), "100x100 | indicator 9,0 82x82 | progress 11,2 78x78 | tick 23,14 54x54 | text Done at 34,84");
    EXPECT_EQ(parts(wide.first), "100x41 | indicator 38,0 24x24 | progress 40,2 20x20 | tick 43,5 14x14 | text Done at 34,26");
    EXPECT_FALSE(narrow.first->lookup(".percentage")->isVisible()); // 40% is 26.45 wide
    EXPECT_TRUE(fits.first->lookup(".percentage")->isVisible());
    // the pie goes clockwise from the top
    const auto* pie = dynamic_cast<const cnaui::scene::layout::Region*>(part.first->lookup(".progress").get());
    ASSERT_NE(pie, nullptr);
    const auto* arc = dynamic_cast<const cnaui::scene::shape::Arc*>(pie->getShape().get());
    ASSERT_NE(arc, nullptr);
    EXPECT_EQ(std::format("{} {} {}", arc->getStartAngle(), arc->getLength(), arc->getRadiusX()), "90 -144 10");
    // -fx-progress-color colours the pie and the dots, as in JavaFX
    part.first->setStyle("-fx-progress-color: red;");
    unknown.first->setStyle("-fx-progress-color: red;");
    root->applyCss();
    EXPECT_EQ(pie->getBackground().getFills().at(0).fill, cnaui::scene::paint::Paint(cnaui::scene::paint::Color::RED));
    const auto* segment = dynamic_cast<const cnaui::scene::layout::Region*>(unknown.first->lookup(".segment3").get());
    ASSERT_NE(segment, nullptr);
    EXPECT_EQ(segment->getBackground().getFills().at(0).fill, cnaui::scene::paint::Paint(cnaui::scene::paint::Color::RED));

    // Unknown progress: a ring of twelve dots scaled to the room, the first 30 degrees above the right.
    const auto ring = [&](const std::shared_ptr<ProgressIndicator>& indicator) {
        const auto spinner = indicator->lookup(".spinner");
        const auto& paths = spinner->childNodes().at(0);
        const auto* dot = indicator->lookup(".segment0").get();
        const auto b = paths->getLayoutBounds();
        return std::format("{:.0f}x{:.0f} | ring at {:.2f},{:.2f} {:.2f}x{:.2f} | segment0 at {:.2f},{:.2f}", indicator->getWidth(), indicator->getHeight(), paths->getLayoutX(), paths->getLayoutY(), b.getWidth(),
                           b.getHeight(), dot->getLayoutX(), dot->getLayoutY());
    };
    // as large as the dots unturned, 51.96 by 52.5; JavaFX tells the size of the ring as it is turned at the time
    EXPECT_EQ(ring(unknown.first), "52x53 | ring at 0.00,0.23 52.00x52.54 | segment0 at 42.01,11.76");
    EXPECT_EQ(ring(unknown40.first), "40x60 | ring at 0.00,9.79 40.00x40.41 | segment0 at 32.32,9.04");
    // no background, although the part has the class of a Spinner
    const auto* spinner = dynamic_cast<const cnaui::scene::layout::Region*>(unknown.first->lookup(".spinner").get());
    ASSERT_NE(spinner, nullptr);
    for (const auto& fill : spinner->getBackground().getFills())
        EXPECT_EQ(fill.fill, cnaui::scene::paint::Paint(cnaui::scene::paint::Color::TRANSPARENT));
    EXPECT_EQ(unknown.first->lookup(".determinate-indicator"), nullptr);
    EXPECT_EQ(done.first->lookup(".spinner"), nullptr);
}

// JavaFX 21, tools/javafx-probes/IndicatorSpinLab-fx.txt: the ring turns counterclockwise once in 3.9 seconds, its brightest
// dot moves on clockwise every tenth of a second, and every dot behind it is dimmer by 0.8 / 11.
TEST_F(PublicSkins, TheSpinnerTurnsLikeJavaFX)
{
    using namespace cnaui::scene::control;
    auto indicator = std::make_shared<ProgressIndicator>();
    show(indicator, 100, 100);
    auto& ui = cnaui::detail::UiThread::instance();
    const auto start = cnaui::detail::UiThread::Clock::now();
    const auto at = [&](double seconds) {
        ui.pump(start + std::chrono::duration_cast<cnaui::detail::UiThread::Clock::duration>(std::chrono::duration<double>(seconds)));
        const auto& paths = indicator->lookup(".spinner")->childNodes().at(0);
        std::string text = std::format("rotate {:.2f}", paths->getRotate());
        for (int i = 0; i < 12; ++i)
            text += std::format(" {:.3f}", indicator->lookup(std::format(".segment{}", i))->getOpacity());
        return text;
    };
    // the times are in the middle of the steps, as the animation starts with a frame of the fixture
    const auto early = at(0.25), late = at(1.35);
    EXPECT_EQ(early.substr(early.find(' ', 7)), " 0.855 0.782 0.709 0.636 0.564 0.491 0.418 0.345 0.273 0.200 1.000 0.927");
    EXPECT_EQ(late.substr(late.find(' ', 7)), " 0.927 0.855 0.782 0.709 0.636 0.564 0.491 0.418 0.345 0.273 0.200 1.000");
    const auto rotation = [](const std::string& text) { return std::stod(text.substr(7)); };
    EXPECT_NEAR(std::fmod(rotation(early) - rotation(late) + 360, 360), 1.1 * 360 / 3.9, 0.01);
}

// JavaFX 21, tools/javafx-probes/EmptyTextNodeLab-fx.txt: an empty text beside a graphic has no text node; without a graphic it
// has one; a text that is emptied later goes.
TEST_F(PublicSkins, AnEmptyTextBesideAGraphicHasNoNodeLikeJavaFX)
{
    using namespace cnaui::scene::control;
    const auto children = [](const Labeled& labeled) {
        std::string text;
        for (const auto& child : labeled.childNodes())
            text += child->getStyleClass().isEmpty() ? std::string("() ") : child->getStyleClass().get(0) + " ";
        return text;
    };
    auto empty = std::make_shared<Label>("");
    auto graphic = std::make_shared<Button>("", std::make_shared<cnaui::scene::shape::Rectangle>(8, 8));
    auto later = std::make_shared<Button>("text", std::make_shared<cnaui::scene::shape::Rectangle>(8, 8));
    show(std::make_shared<cnaui::scene::layout::VBox>(empty, graphic, later), 200, 200);
    EXPECT_EQ(children(*empty), "text ");
    EXPECT_EQ(children(*graphic), "() ");
    EXPECT_EQ(children(*later), "() text ");
    later->setText("");
    EXPECT_EQ(children(*later), "() ");
    later->setText("back");
    EXPECT_EQ(children(*later), "() text ");
}

// JavaFX 21, tools/javafx-probes/PaginationCssLab-fx.txt: what the style sheet properties of a pagination's skin do. Hidden
// arrows keep their room; the page information goes below or above the buttons, or to a side with the buttons in the middle of
// the whole width; hidden, it leaves the buttons in the middle; the number buttons tell their number in a tooltip; the gap lies
// between the arrows and the numbers. 5 pages, the second shown.
TEST_F(PublicSkins, ThePropertiesOfAPaginationsSkinLikeJavaFX)
{
    using namespace cnaui::scene::control;
    const std::vector<std::string> styles{"", "-fx-arrows-visible: false;", "-fx-page-information-visible: false;", "-fx-page-information-alignment: top;",
                                          "-fx-page-information-alignment: left;", "-fx-page-information-alignment: right;", "-fx-tooltip-visible: false;",
                                          "-fx-arrow-button-gap: 20;"};
    auto root = std::make_shared<cnaui::scene::layout::VBox>();
    std::vector<std::shared_ptr<Pagination>> all;
    for (const auto& style : styles)
    {
        auto pagination = std::make_shared<Pagination>(5, 1);
        pagination->setStyle(style);
        pagination->setPageFactory([](int) { return std::make_shared<cnaui::scene::layout::Region>(); });
        pagination->setMaxSize(cnaui::scene::layout::Region::USE_PREF_SIZE, cnaui::scene::layout::Region::USE_PREF_SIZE);
        root->getChildren().add(pagination);
        all.push_back(pagination);
    }
    show(root, 400, 600);
    const auto box = [](const cnaui::scene::NodePtr& node) {
        const auto* region = dynamic_cast<const cnaui::scene::layout::Region*>(node.get());
        return std::format("{:.0f},{:.0f} {:.0f}x{:.0f}{}", node->getLayoutX(), node->getLayoutY(), region->getWidth(), region->getHeight(), node->isVisible() ? "" : " hidden");
    };
    const auto parts = [&](const std::shared_ptr<Pagination>& p) {
        const auto controls = p->lookup(".control-box");
        const auto& buttons = controls->childNodes();
        std::string tooltips;
        for (std::size_t i = 1; i + 1 < buttons.size(); ++i)
            if (const auto* number = dynamic_cast<const ToggleButton*>(buttons[i].get()); number != nullptr && number->getTooltip())
                tooltips += number->getTooltip()->getText();
        return std::format("{:.0f}x{:.0f} min {:.0f} | box {} | left {} | first {:.0f} | right {} | info {} | tooltips {}", p->getWidth(), p->getHeight(), p->minWidth(-1), box(controls), box(buttons.front()),
                           buttons[1]->getLayoutX(), box(buttons.back()), box(p->lookup(".page-information")), tooltips);
    };
    EXPECT_EQ(parts(all[0]), "166x46 min 70 | box 0,0 166x27 | left 0,5 22x22 | first 24 | right 144,5 22x22 | info 74,27 18x19 | tooltips 12345");
    EXPECT_EQ(parts(all[1]), "166x46 min 70 | box 0,0 166x27 | left 0,5 22x22 hidden | first 24 | right 144,5 22x22 hidden | info 74,27 18x19 | tooltips 12345");
    EXPECT_EQ(parts(all[2]).substr(0, 33), "166x46 min 70 | box 0,10 166x27 |");
    EXPECT_FALSE(all[2]->lookup(".page-information")->isVisible());
    EXPECT_EQ(parts(all[3]), "166x46 min 70 | box 0,19 166x27 | left 0,5 22x22 | first 24 | right 144,5 22x22 | info 74,0 18x19 | tooltips 12345");
    EXPECT_EQ(parts(all[4]), "184x27 min 88 | box 9,0 166x27 | left 0,5 22x22 | first 24 | right 144,5 22x22 | info 0,4 18x19 | tooltips 12345");
    EXPECT_EQ(parts(all[5]), "184x27 min 88 | box 9,0 166x27 | left 0,5 22x22 | first 24 | right 144,5 22x22 | info 166,4 18x19 | tooltips 12345");
    EXPECT_EQ(parts(all[6]), "166x46 min 70 | box 0,0 166x27 | left 0,5 22x22 | first 24 | right 144,5 22x22 | info 74,27 18x19 | tooltips ");
    EXPECT_EQ(parts(all[7]), "206x46 min 110 | box 0,0 206x27 | left 0,5 22x22 | first 44 | right 184,5 22x22 | info 94,27 18x19 | tooltips 12345");
}

// JavaFX 21, tools/javafx-probes/IndicatorSegmentsLab-fx.txt: fewer segments take the first places of the ring and make it
// smaller, more have no place; without spinning nothing moves and every dot is bright; with 8 dots each behind the brightest is
// dimmer by 0.8 / 7.
TEST_F(PublicSkins, TheSegmentsOfASpinnerLikeJavaFX)
{
    using namespace cnaui::scene::control;
    const std::vector<std::string> styles{"-fx-indeterminate-segment-count: 8;", "-fx-indeterminate-segment-count: 5;", "-fx-indeterminate-segment-count: 16;",
                                          "-fx-spin-enabled: false;"};
    auto root = std::make_shared<cnaui::scene::layout::HBox>();
    std::vector<std::shared_ptr<ProgressIndicator>> all;
    for (const auto& style : styles)
    {
        auto indicator = std::make_shared<ProgressIndicator>();
        indicator->setStyle(style);
        root->getChildren().add(indicator);
        all.push_back(indicator);
    }
    show(root, 400, 100);
    const auto ring = [](const std::shared_ptr<ProgressIndicator>& indicator) {
        const auto& paths = indicator->lookup(".spinner")->childNodes().at(0);
        std::string text = std::format("segments {}", paths->childNodes().size());
        for (const auto& segment : paths->childNodes())
            if (const auto* region = dynamic_cast<const cnaui::scene::layout::Region*>(segment.get()); region->getWidth() == 0)
                text += " " + segment->getStyleClass().get(1) + " empty";
        return text;
    };
    EXPECT_EQ(ring(all[0]), "segments 8");
    EXPECT_EQ(ring(all[1]), "segments 5");
    EXPECT_EQ(ring(all[2]), "segments 16 segment12 empty segment13 empty segment14 empty segment15 empty");
    // the extents of the dots unturned, to a hundredth: CNAUI's dots are circles of its own
    for (const auto& [index, width, height] : std::vector<std::tuple<int, double, double>>{{0, 48.94, 49.48}, {1, 48.94, 18.74}, {2, 51.96, 52.5}})
    {
        EXPECT_NEAR(all[static_cast<std::size_t>(index)]->prefWidth(-1), width, 0.02);
        EXPECT_NEAR(all[static_cast<std::size_t>(index)]->prefHeight(-1), height, 0.02);
    }
    auto& ui = cnaui::detail::UiThread::instance();
    const auto start = cnaui::detail::UiThread::Clock::now();
    for (const double seconds : {0.0, 0.25, 0.35})
        ui.pump(start + std::chrono::duration_cast<cnaui::detail::UiThread::Clock::duration>(std::chrono::duration<double>(seconds)));
    const auto motion = [](const std::shared_ptr<ProgressIndicator>& indicator) {
        const auto& paths = indicator->lookup(".spinner")->childNodes().at(0);
        std::string text = std::format("rotate {}", paths->getRotate() == 0 ? 0 : 1);
        std::vector<double> opacities;
        for (const auto& segment : paths->childNodes())
            opacities.push_back(segment->getOpacity());
        std::ranges::sort(opacities);
        for (const double opacity : opacities)
            text += std::format(" {:.3f}", opacity);
        return text;
    };
    EXPECT_EQ(motion(all[3]), "rotate 0 1.000 1.000 1.000 1.000 1.000 1.000 1.000 1.000 1.000 1.000 1.000 1.000");
    EXPECT_EQ(motion(all[0]), "rotate 1 0.200 0.314 0.429 0.543 0.657 0.771 0.886 1.000");
}

// JavaFX 21, tools/javafx-probes/ColorPickerCssLab-fx.txt: without its label a colour picker shows the colour alone and is as
// small as that; the rectangle of the colour takes the size and the place that style sheets give it, its frame 1 larger.
TEST_F(PublicSkins, ThePropertiesOfAColorPickersSkinLikeJavaFX)
{
    using namespace cnaui::scene::control;
    const std::vector<std::string> styles{"", "-fx-color-label-visible: false;", "-fx-color-rect-width: 30; -fx-color-rect-height: 6;", "-fx-color-rect-x: 4; -fx-color-rect-y: 3;"};
    auto root = std::make_shared<cnaui::scene::layout::VBox>();
    std::vector<std::shared_ptr<ColorPicker>> all;
    for (const auto& style : styles)
    {
        auto picker = std::make_shared<ColorPicker>(cnaui::scene::paint::Color::CORAL);
        picker->setStyle(style);
        picker->setMaxSize(cnaui::scene::layout::Region::USE_PREF_SIZE, cnaui::scene::layout::Region::USE_PREF_SIZE);
        root->getChildren().add(picker);
        all.push_back(picker);
    }
    show(root, 400, 300);
    const auto parts = [](const std::shared_ptr<ColorPicker>& picker) {
        const auto* label = dynamic_cast<const Label*>(picker->lookup(".color-picker-label").get());
        const auto* box = dynamic_cast<const cnaui::scene::layout::Region*>(picker->lookup(".picker-color").get());
        const auto* rect = dynamic_cast<const cnaui::scene::shape::Rectangle*>(picker->lookup(".picker-color-rect").get());
        return std::format("{:.2f}x{:.0f} | text '{}' | box {:.0f},{:.0f} {:.0f}x{:.0f} | rect {:.0f},{:.0f} {:.0f}x{:.0f}", picker->prefWidth(-1), picker->prefHeight(-1), label->getText(), box->getLayoutX(), box->getLayoutY(),
                           box->getWidth(), box->getHeight(), rect->getX(), rect->getY(), rect->getWidth(), rect->getHeight());
    };
    EXPECT_EQ(parts(all[0]), "144.72x24 | text '#ff7f50' | box 9,6 13x13 | rect 0,0 12x12");
    EXPECT_EQ(parts(all[1]), "49.00x21 | text '' | box 9,4 13x13 | rect 0,0 12x12");
    EXPECT_EQ(parts(all[2]), "162.72x24 | text '#ff7f50' | box 9,9 31x7 | rect 0,0 30x6");
    EXPECT_EQ(parts(all[3]), "144.72x24 | text '#ff7f50' | box 9,6 13x13 | rect 4,3 12x12");
}

// JavaFX 21, tools/javafx-probes/BarAnimationLab-fx.txt: the bar of an unknown progress is 60 long and goes from beyond the
// start of a track of 200 to beyond its end in 2 seconds, starting slowly, then comes back mirrored; within the track without
// escaping; starting again without flipping; in the time that style sheets give.
TEST_F(PublicSkins, TheBarOfAnUnknownProgressMovesLikeJavaFX)
{
    using namespace cnaui::scene::control;
    const std::vector<std::string> styles{"", "-fx-indeterminate-bar-length: 40;", "-fx-indeterminate-bar-escape: false;", "-fx-indeterminate-bar-flip: false;",
                                          "-fx-indeterminate-bar-animation-time: 1;"};
    auto root = std::make_shared<cnaui::scene::layout::VBox>();
    std::vector<std::shared_ptr<ProgressBar>> all;
    for (const auto& style : styles)
    {
        auto bar = std::make_shared<ProgressBar>();
        bar->setPrefWidth(200);
        bar->setStyle(style);
        bar->setMaxWidth(cnaui::scene::layout::Region::USE_PREF_SIZE);
        root->getChildren().add(bar);
        all.push_back(bar);
    }
    show(root, 300, 200);
    auto& ui = cnaui::detail::UiThread::instance();
    const auto start = cnaui::detail::UiThread::Clock::now();
    const auto at = [&](double seconds) { ui.pump(start + std::chrono::duration_cast<cnaui::detail::UiThread::Clock::duration>(std::chrono::duration<double>(seconds))); };
    const auto bar = [](const std::shared_ptr<ProgressBar>& progress) {
        const auto& node = progress->lookup(".bar");
        const auto* region = dynamic_cast<const cnaui::scene::layout::Region*>(node.get());
        return std::tuple{region->getWidth(), node->getTranslateX(), node->getScaleX(), node->getClip() != nullptr};
    };
    at(0);
    // a frame of the fixture may start the animation 16 ms earlier, which moves a bar by at most 3
    at(0.5);
    const auto [width, x, scale, clipped] = bar(all[0]);
    EXPECT_EQ(width, 60);
    EXPECT_NEAR(x, -34.6, 3); // -60 + 260 * 1.5625 * 0.25²
    EXPECT_EQ(scale, -1);
    EXPECT_TRUE(clipped);
    EXPECT_NEAR(std::get<1>(bar(all[1])), -40 + 240 * 0.0977, 3);
    EXPECT_EQ(std::get<0>(bar(all[1])), 40);
    EXPECT_NEAR(std::get<1>(bar(all[2])), 140 * 0.0977, 3);
    EXPECT_NEAR(std::get<1>(bar(all[4])), -60 + 260 * 0.375, 6); // halfway in a second, twice as fast
    at(1.5);
    EXPECT_NEAR(std::get<1>(bar(all[0])), -60 + 260 * 0.6875, 3);
    at(2.5); // coming back mirrored, or starting again
    EXPECT_NEAR(std::get<1>(bar(all[0])), -60 + 260 * 0.6875, 3);
    EXPECT_EQ(std::get<2>(bar(all[0])), 1);
    EXPECT_NEAR(std::get<1>(bar(all[3])), -60 + 260 * 0.0977, 3);
    EXPECT_EQ(std::get<2>(bar(all[3])), -1);
}

// JavaFX 21, tools/javafx-probes/MenuBarArrowLab-fx.txt: the title of a menu in a bar holds its label and after it an arrow
// button as narrow as nothing, which makes the title 27 high.
TEST_F(PublicSkins, TheTitlesOfAMenuBarLikeJavaFX)
{
    using namespace cnaui::scene::control;
    auto bar = std::make_shared<MenuBar>();
    bar->getMenus().addAll(std::make_shared<Menu>("File"), std::make_shared<Menu>("Edit"));
    show(std::make_shared<cnaui::scene::layout::VBox>(bar), 300, 100);
    const auto title = [&](int index) {
        const auto& titles = bar->lookup(".container")->childNodes();
        const auto& node = titles.at(static_cast<std::size_t>(index));
        const auto box = [](const cnaui::scene::NodePtr& part) {
            const auto* region = dynamic_cast<const cnaui::scene::layout::Region*>(part.get());
            return std::format("{} {:.0f},{:.0f} {:.0f}x{:.0f}", part->getStyleClass().get(0), part->getLayoutX(), part->getLayoutY(), region->getWidth(), region->getHeight());
        };
        std::string text = box(node);
        for (const auto& part : node->childNodes())
            text += " | " + box(part);
        return text;
    };
    EXPECT_EQ(title(0), "menu-button 0,0 41x27 | label 9,4 23x19 | arrow-button 32,4 0x19");
    EXPECT_EQ(title(1), "menu-button 43,0 44x27 | label 9,4 26x19 | arrow-button 35,4 0x19");
}

// JavaFX 21, tools/javafx-probes/TabAnimationLab-fx.txt and TabGrowLab-fx.txt: in a pane on the screen the header of a new tab
// grows steadily to its width in 150 ms, in whole pixels, cut to the width it has; the header of a closed tab keeps its place while it shrinks away, steadily, in 150 ms;
// with NONE both come and go at once.
TEST_F(PublicSkins, TabHeadersGrowAndShrinkLikeJavaFX)
{
    using namespace cnaui::scene::control;
    auto grow = std::make_shared<TabPane>();
    grow->getTabs().addAll(std::make_shared<Tab>("One"), std::make_shared<Tab>("Two"));
    auto none = std::make_shared<TabPane>();
    none->getTabs().addAll(std::make_shared<Tab>("One"), std::make_shared<Tab>("Two"));
    none->setStyle("-fx-open-tab-animation: none; -fx-close-tab-animation: none;");
    show(std::make_shared<cnaui::scene::layout::VBox>(grow, none), 400, 300);
    const auto headers = [](const std::shared_ptr<TabPane>& pane) {
        std::vector<const cnaui::scene::layout::Region*> result;
        for (const auto& node : pane->lookup(".tab-header-area")->lookupAll(".tab"))
            result.push_back(dynamic_cast<const cnaui::scene::layout::Region*>(node.get()));
        return result;
    };
    const double full = headers(grow).at(1)->getWidth(); // "Two"
    const auto pump = [this](double seconds) { frame(std::chrono::milliseconds(static_cast<int>(seconds * 1000))); };
    grow->getTabs().add(std::make_shared<Tab>("Two"));
    none->getTabs().add(std::make_shared<Tab>("Two"));
    pump(0);
    EXPECT_EQ(headers(grow).at(2)->getWidth(), 0);
    EXPECT_NEAR(headers(none).at(2)->getWidth(), full, 0.01);
    pump(0.075);
    EXPECT_EQ(headers(grow).at(2)->getWidth(), std::ceil(full * 0.5)); // half way, steadily, in whole pixels (TabGrowLab)
    const auto* cut = dynamic_cast<const cnaui::scene::shape::Rectangle*>(headers(grow).at(2)->getClip().get());
    ASSERT_NE(cut, nullptr);
    EXPECT_EQ(cut->getWidth(), headers(grow).at(2)->getWidth());
    pump(0.1);
    EXPECT_NEAR(headers(grow).at(2)->getWidth(), full, 0.01);
    // closing the second tab: its header stays where it was and shrinks
    grow->getTabs().remove(grow->getTabs().get(1));
    none->getTabs().remove(none->getTabs().get(1));
    pump(0);
    EXPECT_EQ(headers(grow).size(), 3u);
    EXPECT_EQ(headers(none).size(), 2u);
    pump(0.075);
    EXPECT_NEAR(headers(grow).at(1)->getWidth(), full * 0.5, 1);
    EXPECT_TRUE(headers(grow).at(1)->isMouseTransparent());
    pump(0.1);
    EXPECT_EQ(headers(grow).size(), 2u);
}

// JavaFX 21, tools/javafx-probes/TextOriginLab-fx.txt: the text node of a labelled control is placed by its baseline, its
// layoutY the baseline: 13 with a font of 13, 20 with 20; 25 in the middle of a label 40 high, 37 at its bottom; 27 below a
// graphic of 10.
TEST_F(PublicSkins, TheTextOfALabelIsPlacedByItsBaselineLikeJavaFX)
{
    using namespace cnaui::scene::control;
    auto plain = std::make_shared<Label>("Options"), big = std::make_shared<Label>("Options");
    big->setStyle("-fx-font-size: 20px;");
    auto top = std::make_shared<Label>("Top"), middle = std::make_shared<Label>("Middle"), bottom = std::make_shared<Label>("Bottom"), baseline = std::make_shared<Label>("Base");
    const std::vector<std::pair<std::shared_ptr<Label>, cnaui::geometry::Pos>> tall{
        {top, cnaui::geometry::Pos::TOP_LEFT}, {middle, cnaui::geometry::Pos::CENTER_LEFT}, {bottom, cnaui::geometry::Pos::BOTTOM_LEFT}, {baseline, cnaui::geometry::Pos::BASELINE_LEFT}};
    for (const auto& [label, pos] : tall)
    {
        label->setMinHeight(40);
        label->setPrefHeight(40);
        label->setAlignment(pos);
    }
    auto graphic = std::make_shared<Label>("Below", std::make_shared<cnaui::scene::shape::Rectangle>(10, 10));
    graphic->setContentDisplay(ContentDisplay::TOP);
    show(std::make_shared<cnaui::scene::layout::VBox>(plain, big, top, middle, bottom, baseline, graphic), 300, 500);
    const auto at = [](const std::shared_ptr<Label>& label) {
        const auto* text = dynamic_cast<const cnaui::scene::text::Text*>(label->lookup(".text").get());
        return std::format("{} {:.0f},{:.0f}", text->getTextOrigin() == cnaui::geometry::VPos::BASELINE ? "BASELINE" : "other", text->getLayoutX(), text->getLayoutY());
    };
    EXPECT_EQ(at(plain), "BASELINE 0,13");
    EXPECT_EQ(at(big), "BASELINE 0,20");
    EXPECT_EQ(at(top), "BASELINE 0,13");
    EXPECT_EQ(at(middle), "BASELINE 0,25");
    EXPECT_EQ(at(bottom), "BASELINE 0,37");
    EXPECT_EQ(at(baseline), "BASELINE 0,25");
    EXPECT_EQ(at(graphic), "BASELINE 0,27");
}

// A label cut with OverrunStyle CLIP shows the top of its line: the clip of its text, which is placed by its baseline, covers
// the text from its top (seen in samples/, page Label, where only the descenders were left).
TEST_F(PublicSkins, AClippedLabelShowsItsWholeLine)
{
    auto label = std::make_shared<cnaui::scene::control::Label>("The quick brown fox jumps over the lazy dog");
    label->setTextOverrun(cnaui::scene::control::OverrunStyle::CLIP);
    label->setPrefWidth(100);
    show(std::make_shared<cnaui::scene::layout::VBox>(label), 300, 100);
    const auto* text = dynamic_cast<const cnaui::scene::text::Text*>(label->lookup(".text").get());
    ASSERT_NE(text, nullptr);
    ASSERT_NE(text->getClip(), nullptr);
    const auto clip = text->getClip()->getBoundsInParent(), line = text->getLayoutBounds();
    EXPECT_LE(clip.getMinY(), line.getMinY());
    EXPECT_GE(clip.getMaxY(), line.getMaxY());
    EXPECT_LE(clip.getWidth(), 100);
}

// JavaFX 21, tools/javafx-probes/OverrunLab-fx.txt: the text that each OverrunStyle leaves of a sentence in labels 190, 120 and
// 80 wide, with DejaVu Sans of 13 pixels.
TEST_F(PublicSkins, TheOverrunStylesCutTheTextLikeJavaFX)
{
    using cnaui::scene::control::OverrunStyle;
    const std::string sentence = "The quick brown fox jumps over the lazy dog";
    const double widths[] = {190, 120, 80};
    auto box = std::make_shared<cnaui::scene::layout::VBox>();
    box->setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
    std::vector<std::shared_ptr<cnaui::scene::control::Label>> labels;
    for (int style = 1; style <= 6; ++style)
        for (const double width : widths)
        {
            auto label = std::make_shared<cnaui::scene::control::Label>(sentence);
            label->setTextOverrun(static_cast<OverrunStyle>(style));
            label->setMinWidth(width);
            label->setPrefWidth(width);
            label->setMaxWidth(width);
            box->getChildren().add(label);
            labels.push_back(label);
        }
    show(box, 400, 900);
    const std::vector<std::string> expected{"The quick brown fox jump...", "The quick brow...", "The quick...", "The quick brown fox jumps...", "The quick...", "The quick...",
                                            "The quick bro... the lazy dog", "The quic...azy dog", "The q... dog", "The quick...the lazy dog", "The...dog", "The...dog",
                                            "...ox jumps over the lazy dog", "...ver the lazy dog", "...e lazy dog", "...jumps over the lazy dog", "...the lazy dog", "...lazy dog"};
    for (std::size_t i = 0; i < labels.size(); ++i)
    {
        const auto* text = dynamic_cast<const cnaui::scene::text::Text*>(labels[i]->lookup(".text").get());
        ASSERT_NE(text, nullptr);
        EXPECT_EQ(text->getText(), expected[i]) << "style " << i / 3 + 1 << " width " << widths[i % 3];
    }
}

// JavaFX 21, tools/javafx-probes/CssHexTitledLab-fx.txt: the content of a TitledPane has no padding and a border of 1 at the right,
// the bottom and the left; a label in it keeps its size and stands in the middle (98 in a pane 300 wide, 108,55 in a content of
// 300 by 126). Seen on the page TitledPane of samples/, where CNAUI put it at the top left.
TEST_F(PublicSkins, TheContentOfATitledPaneLikeJavaFX)
{
    auto inside = std::make_shared<cnaui::scene::control::Label>("collapsible false");
    auto pane = std::make_shared<cnaui::scene::control::TitledPane>("Title", inside);
    auto root = std::make_shared<cnaui::scene::layout::VBox>(pane);
    root->setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
    show(root, 300, 300);
    const auto* content = dynamic_cast<const cnaui::scene::layout::Region*>(pane->lookup(".content").get());
    ASSERT_NE(content, nullptr);
    EXPECT_EQ(content->getPadding(), cnaui::geometry::Insets(0));
    EXPECT_EQ(content->getInsets(), cnaui::geometry::Insets(0, 1, 1, 1));
    EXPECT_EQ(inside->getLayoutX(), 98);
    EXPECT_EQ(inside->getLayoutY(), 0);
    // in a pane higher than its content, the content stands in the middle both ways
    auto tall = std::make_shared<cnaui::scene::control::Label>("in a tall pane");
    auto high = std::make_shared<cnaui::scene::control::TitledPane>("High", tall);
    high->setPrefHeight(150);
    root->getChildren().add(high);
    frame();
    const auto* highContent = dynamic_cast<const cnaui::scene::layout::Region*>(high->lookup(".content").get());
    ASSERT_NE(highContent, nullptr);
    EXPECT_EQ(highContent->getWidth(), 300);
    EXPECT_EQ(highContent->getHeight(), 126);
    EXPECT_EQ(tall->getLayoutX(), 108);
    EXPECT_EQ(tall->getLayoutY(), 55);
}

// JavaFX 21, tools/javafx-probes/SkinTreeLab-fx.txt: the parts of some skins as CSS selectors reach them.
TEST_F(PublicSkins, PartsThatSelectorsReachLikeJavaFX)
{
    using namespace cnaui::scene::control;
    auto titled = std::make_shared<TitledPane>("Title", std::make_shared<Label>("content"));
    auto menu = std::make_shared<MenuButton>("Menu");
    menu->getItems().add(std::make_shared<MenuItem>("one"));
    auto progress = std::make_shared<ProgressIndicator>(0.4);
    auto spinner = std::make_shared<ProgressIndicator>(-1);
    auto spin = std::make_shared<Spinner<int>>(0, 9, 3);
    auto root = std::make_shared<cnaui::scene::layout::VBox>(titled, menu, progress, spinner, spin);
    show(root, 300, 600);
    frame();
    for (const char* selector : {
             ".titled-pane > .title > .arrow-button > .arrow",
             ".titled-pane > .title > .text",
             ".titled-pane > .content > .label > .text",
             ".menu-button > .label > .text",
             ".menu-button > .arrow-button > .arrow",
             ".progress-indicator > .determinate-indicator > .indicator",
             ".progress-indicator > .determinate-indicator > .progress",
             ".progress-indicator > .determinate-indicator > .text.percentage",
             ".progress-indicator > .determinate-indicator > .tick",
             ".progress-indicator > .spinner .segment.segment0",
             ".progress-indicator > .spinner .segment.segment11",
             ".spinner > .increment-arrow-button > .increment-arrow",
             ".spinner > .decrement-arrow-button > .decrement-arrow",
             ".spinner > .text-input.text-field",
         })
        EXPECT_NE(root->lookup(selector), nullptr) << selector;
    EXPECT_EQ(titled->lookup(".arrow-button")->getId(), "arrowRegion");
    EXPECT_EQ(titled->lookup(".arrow")->getId(), "arrow");
}

// JavaFX 21, tools/javafx-probes/SmallControlsLab-fx.txt: a fired hyperlink is visited, with the pseudo class; fire() of a split menu
// button acts without showing its menu; a password field neither cuts nor copies; a button bar orders its buttons by their data
// as the button order of Linux says, L_HE+UNYACBXIO_R.
TEST_F(PublicSkins, SmallControlsLikeJavaFX)
{
    using namespace cnaui::scene::control;
    auto link = std::make_shared<Hyperlink>("link");
    int actions = 0;
    link->setOnAction([&](auto&) { ++actions; });
    auto split = std::make_shared<SplitMenuButton>();
    split->setText("split");
    split->getItems().addAll(std::make_shared<MenuItem>("one"), std::make_shared<MenuItem>("two"));
    int splitActions = 0;
    split->setOnAction([&](auto&) { ++splitActions; });
    auto password = std::make_shared<PasswordField>();
    password->setText("secret");
    auto bar = std::make_shared<ButtonBar>();
    const std::pair<const char*, ButtonBar::ButtonData> buttons[] = {
        {"Help", ButtonBar::ButtonData::HELP}, {"Apply", ButtonBar::ButtonData::APPLY}, {"Cancel", ButtonBar::ButtonData::CANCEL_CLOSE}, {"OK", ButtonBar::ButtonData::OK_DONE},
        {"Yes", ButtonBar::ButtonData::YES}, {"No", ButtonBar::ButtonData::NO}, {"Back", ButtonBar::ButtonData::BACK_PREVIOUS}, {"Next", ButtonBar::ButtonData::NEXT_FORWARD},
        {"Finish", ButtonBar::ButtonData::FINISH}, {"Other", ButtonBar::ButtonData::OTHER}, {"Left", ButtonBar::ButtonData::LEFT}, {"Right", ButtonBar::ButtonData::RIGHT},
        {"Big gap", ButtonBar::ButtonData::BIG_GAP}};
    for (const auto& [name, data] : buttons)
    {
        auto b = std::make_shared<cnaui::scene::control::Button>(name);
        ButtonBar::setButtonData(b, data);
        bar->getButtons().add(b);
    }
    auto root = std::make_shared<cnaui::scene::layout::VBox>(link, split, password, bar);
    show(root, 900, 300);
    frame();
    const auto visited = [&] {
        for (const auto& state : link->getPseudoClassStates())
            if (state.getPseudoClassName() == "visited")
                return true;
        return false;
    };
    EXPECT_FALSE(link->isVisited());
    EXPECT_FALSE(visited());
    link->fire();
    EXPECT_TRUE(link->isVisited());
    EXPECT_TRUE(visited());
    EXPECT_EQ(actions, 1);
    link->setVisited(false);
    EXPECT_FALSE(visited());
    split->fire();
    EXPECT_EQ(splitActions, 1);
    EXPECT_FALSE(split->isShowing());
    split->show();
    EXPECT_TRUE(split->isShowing());
    EXPECT_EQ(splitActions, 1);
    split->hide();
    EXPECT_FALSE(split->isShowing());
    password->selectAll();
    password->cut();
    EXPECT_EQ(password->getText(), "secret");
    std::vector<std::pair<double, std::string>> placed;
    const auto container = bar->lookup(".container");
    ASSERT_NE(container, nullptr);
    for (const auto& node : dynamic_cast<cnaui::scene::Parent&>(*container).getChildrenUnmodifiable())
    {
        const auto* b = dynamic_cast<const cnaui::scene::control::Button*>(node.get());
        placed.emplace_back(node->getLayoutX(), (b != nullptr ? " " + b->getText() : std::string(" _")) + std::format("@{:.1f}+{:.1f}", node->getLayoutX(), node->getLayoutBounds().getWidth()));
    }
    std::ranges::stable_sort(placed, {}, &std::pair<double, std::string>::first);
    std::string order;
    for (const auto& [x, name] : placed)
        order += name;
    EXPECT_EQ(bar->getButtonOrder(), "L_HE+UNYACBXIO_R");
    // JavaFX puts a region in each gap; CNAUI leaves the room empty, so only the buttons are compared.
    EXPECT_EQ(order, " Left@0.0+85.0 Help@115.0+85.0 Other@230.0+85.0 Big gap@325.0+85.0 No@420.0+85.0 Yes@515.0+85.0 Apply@610.0+85.0"
                     " Cancel@705.0+85.0 Back@800.0+85.0 Next@895.0+85.0 Finish@990.0+85.0 OK@1085.0+85.0 Right@1200.0+85.0");
}

// JavaFX 21, tools/javafx-probes/ButtonBarGapLab-fx.txt: the gaps of a button bar with the Linux order: gaps next to each other are one,
// gaps at the end go and at the start unless big, a big gap takes what is left, and without one the buttons stand in the middle.
TEST_F(PublicSkins, ButtonBarGapsLikeJavaFX)
{
    using namespace cnaui::scene::control;
    using D = ButtonBar::ButtonData;
    const struct
    {
        std::vector<std::pair<const char*, D>> buttons;
        const char* expected;
    } cases[] = {
        {{{"OK_DONE", D::OK_DONE}}, "pref 95: OK_DONE@615+85"},
        {{{"OK_DONE", D::OK_DONE}, {"CANCEL_CLOSE", D::CANCEL_CLOSE}}, "pref 258: CANCEL_CLOSE@462+114 OK_DONE@586+114"},
        {{{"LEFT", D::LEFT}, {"OK_DONE", D::OK_DONE}}, "pref 200: LEFT@0+85 OK_DONE@615+85"},
        {{{"HELP", D::HELP}, {"OK_DONE", D::OK_DONE}}, "pref 200: HELP@0+85 OK_DONE@615+85"},
        {{{"OK_DONE", D::OK_DONE}, {"RIGHT", D::RIGHT}}, "pref 220: OK_DONE@500+85 RIGHT@615+85"},
        {{{"LEFT", D::LEFT}, {"RIGHT", D::RIGHT}}, "pref 200: LEFT@0+85 RIGHT@615+85"},
        {{{"LEFT", D::LEFT}, {"HELP", D::HELP}}, "pref 200: LEFT@250+85 HELP@365+85"},
        {{{"BIG_GAP", D::BIG_GAP}, {"OK_DONE", D::OK_DONE}}, "pref 200: BIG_GAP@520+85 OK_DONE@615+85"},
        {{{"OTHER", D::OTHER}}, "pref 95: OTHER@615+85"},
        {{{"HELP", D::HELP}}, "pref 85: HELP@308+85"},
        {{{"LEFT", D::LEFT}}, "pref 85: LEFT@308+85"},
        {{{"SMALL_GAP", D::SMALL_GAP}, {"OK_DONE", D::OK_DONE}}, "pref 206: SMALL_GAP@514+88 OK_DONE@612+88"},
        {{{"HELP", D::HELP}, {"OTHER", D::OTHER}, {"OK_DONE", D::OK_DONE}}, "pref 295: HELP@0+85 OTHER@520+85 OK_DONE@615+85"},
    };
    auto root = std::make_shared<cnaui::scene::layout::VBox>();
    std::vector<std::shared_ptr<ButtonBar>> bars;
    for (const auto& c : cases)
    {
        auto bar = std::make_shared<ButtonBar>(ButtonBar::BUTTON_ORDER_LINUX);
        bar->setMinWidth(700);
        bar->setMaxWidth(700);
        for (const auto& [name, data] : c.buttons)
        {
            auto b = std::make_shared<cnaui::scene::control::Button>(name);
            ButtonBar::setButtonData(b, data);
            bar->getButtons().add(b);
        }
        bars.push_back(bar);
        root->getChildren().add(bar);
    }
    show(root, 720, 700);
    frame();
    for (std::size_t i = 0; i < bars.size(); ++i)
    {
        std::string line = std::format("pref {:.0f}:", bars[i]->prefWidth(-1));
        std::vector<std::pair<double, std::string>> placed;
        for (const auto& b : bars[i]->getButtons())
            placed.emplace_back(b->getLayoutX(), std::format(" {}@{:.0f}+{:.0f}", dynamic_cast<cnaui::scene::control::Button&>(*b).getText(), b->getLayoutX(), b->getLayoutBounds().getWidth()));
        std::ranges::stable_sort(placed, {}, &std::pair<double, std::string>::first);
        for (const auto& [x, text] : placed)
            line += text;
        EXPECT_EQ(line, cases[i].expected);
    }
}

// JavaFX 21, tools/javafx-probes/AccordionPagingLab-fx.txt: the expanded pane of an accordion, step by step, and the current page of a
// pagination as its page count and indicator count change.
TEST_F(PublicSkins, AccordionAndPaginationLikeJavaFX)
{
    using namespace cnaui::scene::control;
    auto a = std::make_shared<TitledPane>("a", std::make_shared<Label>("A"));
    auto b = std::make_shared<TitledPane>("b", std::make_shared<Label>("B"));
    auto c = std::make_shared<TitledPane>("c", std::make_shared<Label>("C"));
    a->setExpanded(true);
    b->setExpanded(true);
    auto accordion = std::make_shared<Accordion>(a, b);
    auto pages = std::make_shared<Pagination>(5, 2);
    show(std::make_shared<cnaui::scene::layout::VBox>(accordion, pages), 400, 500);
    frame();
    std::string log;
    const auto step = [&](const std::string& what, const std::function<void()>& action) {
        action();
        frame();
        const auto expanded = accordion->getExpandedPane();
        log += std::format("{} -> expanded {}, a {} b {} c {}\n", what, expanded ? expanded->getText() : "null", a->isExpanded(), b->isExpanded(), c->isExpanded());
    };
    const auto page = [&](const std::string& what, const std::function<void()>& action) {
        action();
        frame();
        log += std::format("{} -> count {}, current {}, max indicators {}\n", what, pages->getPageCount(), pages->getCurrentPageIndex(), pages->getMaxPageIndicatorCount());
    };
    step("made with a and b expanded", [] {});
    step("b.setExpanded(true)", [&] { b->setExpanded(true); });
    step("a.setExpanded(true)", [&] { a->setExpanded(true); });
    step("a.setExpanded(false)", [&] { a->setExpanded(false); });
    step("setExpandedPane(b)", [&] { accordion->setExpandedPane(b); });
    step("setExpandedPane(c), c not in it", [&] { accordion->setExpandedPane(c); });
    step("add c expanded", [&] { c->setExpanded(true); accordion->getPanes().add(c); });
    step("remove c", [&] { accordion->getPanes().remove(c); });
    step("setExpandedPane(null)", [&] { accordion->setExpandedPane(nullptr); });
    step("b.setExpanded(true), remove b", [&] { b->setExpanded(true); accordion->getPanes().remove(b); });
    step("add b back, setExpandedPane(b)", [&] { accordion->getPanes().add(b); accordion->setExpandedPane(b); });
    step("setExpandedPane(a)", [&] { accordion->setExpandedPane(a); });
    step("setExpandedPane(null)", [&] { accordion->setExpandedPane(nullptr); });
    step("setExpandedPane(b), b.setExpanded(false)", [&] { accordion->setExpandedPane(b); b->setExpanded(false); });
    page("made (5, 2)", [] {});
    page("setCurrentPageIndex(4)", [&] { pages->setCurrentPageIndex(4); });
    page("setCurrentPageIndex(9)", [&] { pages->setCurrentPageIndex(9); });
    page("setCurrentPageIndex(-3)", [&] { pages->setCurrentPageIndex(-3); });
    page("setCurrentPageIndex(3), setPageCount(2)", [&] { pages->setCurrentPageIndex(3); pages->setPageCount(2); });
    page("setPageCount(0)", [&] { pages->setPageCount(0); });
    page("setPageCount(-4)", [&] { pages->setPageCount(-4); });
    page("setPageCount(INDETERMINATE), setCurrentPageIndex(50)", [&] { pages->setPageCount(Pagination::INDETERMINATE); pages->setCurrentPageIndex(50); });
    page("setMaxPageIndicatorCount(0)", [&] { pages->setMaxPageIndicatorCount(0); });
    page("setMaxPageIndicatorCount(30)", [&] { pages->setMaxPageIndicatorCount(30); });
    EXPECT_EQ(log, "made with a and b expanded -> expanded null, a false b false c true\n"
                   "b.setExpanded(true) -> expanded b, a false b true c true\n"
                   "a.setExpanded(true) -> expanded a, a true b false c true\n"
                   "a.setExpanded(false) -> expanded null, a false b false c true\n"
                   "setExpandedPane(b) -> expanded b, a false b true c true\n"
                   "setExpandedPane(c), c not in it -> expanded c, a false b true c true\n"
                   "add c expanded -> expanded c, a false b true c true\n"
                   "remove c -> expanded null, a false b true c false\n"
                   "setExpandedPane(null) -> expanded null, a false b true c false\n"
                   "b.setExpanded(true), remove b -> expanded null, a false b true c false\n"
                   "add b back, setExpandedPane(b) -> expanded b, a false b true c false\n"
                   "setExpandedPane(a) -> expanded a, a true b false c false\n"
                   "setExpandedPane(null) -> expanded null, a false b false c false\n"
                   "setExpandedPane(b), b.setExpanded(false) -> expanded null, a false b false c false\n"
                   "made (5, 2) -> count 5, current 2, max indicators 10\n"
                   "setCurrentPageIndex(4) -> count 5, current 4, max indicators 10\n"
                   "setCurrentPageIndex(9) -> count 5, current 4, max indicators 10\n"
                   "setCurrentPageIndex(-3) -> count 5, current 0, max indicators 10\n"
                   "setCurrentPageIndex(3), setPageCount(2) -> count 2, current 0, max indicators 10\n"
                   "setPageCount(0) -> count 2, current 0, max indicators 10\n"
                   "setPageCount(-4) -> count 2, current 0, max indicators 10\n"
                   "setPageCount(INDETERMINATE), setCurrentPageIndex(50) -> count 2147483647, current 50, max indicators 10\n"
                   "setMaxPageIndicatorCount(0) -> count 2147483647, current 0, max indicators 10\n"
                   "setMaxPageIndicatorCount(30) -> count 2147483647, current 0, max indicators 30\n");
}

// JavaFX 21, tools/javafx-probes/SplitTabLab-fx.txt: the divider positions of a split pane as items come and go and positions are set
// out of order or out of range; the selected tab of a tab pane as tabs are removed, added and selected.
TEST_F(PublicSkins, SplitPaneAndTabPaneLikeJavaFX)
{
    using namespace cnaui::scene::control;
    using cnaui::scene::layout::StackPane;
    auto split = std::make_shared<SplitPane>(std::make_shared<StackPane>(), std::make_shared<StackPane>(), std::make_shared<StackPane>());
    const auto tab = [](const char* name) { return std::make_shared<Tab>(name, std::make_shared<StackPane>()); };
    auto tabs = std::make_shared<TabPane>(tab("a"), tab("b"), tab("c"), tab("d"));
    show(std::make_shared<cnaui::scene::layout::VBox>(split, tabs), 400, 400);
    frame();
    std::string log;
    const auto s = [&](const std::string& what, const std::function<void()>& action) {
        action();
        frame();
        std::string positions;
        for (const double d : split->getDividerPositions())
            positions += std::format(" {:.3f}", d);
        log += what + " -> dividers" + positions + "\n";
    };
    const auto t = [&](const std::string& what, const std::function<void()>& action) {
        action();
        frame();
        const auto selected = tabs->getSelectionModel()->getSelectedItem();
        std::string names;
        for (const auto& each : tabs->getTabs())
            names += (names.empty() ? "" : ", ") + each->getText();
        log += std::format("{} -> selected {} {}, tabs [{}]\n", what, tabs->getSelectionModel()->getSelectedIndex(), selected ? selected->getText() : "null", names);
    };
    s("three items", [] {});
    s("setDividerPositions(0.7, 0.2)", [&] { split->setDividerPositions(0.7, 0.2); });
    s("setDividerPositions(0.1, 0.5)", [&] { split->setDividerPositions(0.1, 0.5); });
    s("setDividerPosition(5, 0.4)", [&] { split->setDividerPosition(5, 0.4); });
    s("setDividerPosition(0, 1.5)", [&] { split->setDividerPosition(0, 1.5); });
    s("setDividerPosition(1, -1)", [&] { split->setDividerPosition(1, -1); });
    s("setDividerPositions(0.2, 0.6), add an item at the end", [&] { split->setDividerPositions(0.2, 0.6); split->getItems().add(std::make_shared<StackPane>()); });
    s("add an item at 0", [&] { split->getItems().add(0, std::make_shared<StackPane>()); });
    s("remove item 1", [&] { split->getItems().removeAt(1); });
    s("remove the last item", [&] { split->getItems().removeAt(split->getItems().size() - 1); });
    s("setDividerPositions(0.3)", [&] { split->setDividerPositions(0.3); });
    s("setDividerPositions(0.3, 0.4, 0.9, 0.95)", [&] { split->setDividerPositions(0.3, 0.4, 0.9, 0.95); });
    t("four tabs", [] {});
    t("select(2)", [&] { tabs->getSelectionModel()->select(2); });
    t("remove c (selected)", [&] { tabs->getTabs().removeAt(2); });
    t("remove d (selected, last)", [&] { tabs->getTabs().removeAt(tabs->getTabs().size() - 1); });
    t("select(0), remove a", [&] { tabs->getSelectionModel()->select(0); tabs->getTabs().removeAt(0); });
    t("add e at 0", [&] { tabs->getTabs().add(0, tab("e")); });
    t("add f at the end", [&] { tabs->getTabs().add(tab("f")); });
    t("select(f), remove b", [&] { tabs->getSelectionModel()->select(tabs->getTabs().get(2)); tabs->getTabs().removeAt(1); });
    t("setAll(x, y)", [&] { tabs->getTabs().setAll(std::vector<std::shared_ptr<Tab>>{tab("x"), tab("y")}); });
    t("clear", [&] { tabs->getTabs().clear(); });
    t("add z", [&] { tabs->getTabs().add(tab("z")); });
    t("select(5)", [&] { tabs->getSelectionModel()->select(5); });
    t("clearSelection()", [&] { tabs->getSelectionModel()->clearSelection(); });
    // As JavaFX lays them out after each step; the divider at the place of a removed item starts again at the middle.
    EXPECT_EQ(log, "three items -> dividers 0.500 0.515\n"
                   "setDividerPositions(0.7, 0.2) -> dividers 0.500 0.515\n"
                   "setDividerPositions(0.1, 0.5) -> dividers 0.101 0.500\n"
                   "setDividerPosition(5, 0.4) -> dividers 0.101 0.500\n"
                   "setDividerPosition(0, 1.5) -> dividers 0.485 0.500\n"
                   "setDividerPosition(1, -1) -> dividers 0.485 0.500\n"
                   "setDividerPositions(0.2, 0.6), add an item at the end -> dividers 0.201 0.601 0.616\n"
                   "add an item at 0 -> dividers 0.201 0.601 0.616 0.631\n"
                   "remove item 1 -> dividers 0.201 0.500 0.616\n"
                   "remove the last item -> dividers 0.201 0.500\n"
                   "setDividerPositions(0.3) -> dividers 0.299 0.500\n"
                   "setDividerPositions(0.3, 0.4, 0.9, 0.95) -> dividers 0.299 0.399\n"
                   "four tabs -> selected 0 a, tabs [a, b, c, d]\n"
                   "select(2) -> selected 2 c, tabs [a, b, c, d]\n"
                   "remove c (selected) -> selected 1 b, tabs [a, b, d]\n"
                   "remove d (selected, last) -> selected 1 b, tabs [a, b]\n"
                   "select(0), remove a -> selected 0 b, tabs [b]\n"
                   "add e at 0 -> selected 1 b, tabs [e, b]\n"
                   "add f at the end -> selected 1 b, tabs [e, b, f]\n"
                   "select(f), remove b -> selected 1 f, tabs [e, f]\n"
                   "setAll(x, y) -> selected 0 x, tabs [x, y]\n"
                   "clear -> selected -1 null, tabs []\n"
                   "add z -> selected 0 z, tabs [z]\n"
                   "select(5) -> selected 0 z, tabs [z]\n"
                   "clearSelection() -> selected -1 null, tabs [z]\n");
}

// JavaFX 21, tools/javafx-probes/SplitRemoveLab2-fx.txt: removing one item of five (dividers at 0.1, 0.3, 0.5, 0.7) takes the last
// divider away and starts the divider at its place again at the middle. Removing the first item differs: JavaFX spreads the
// three dividers at the middle as 0.485, 0.500, 0.515, CNAUI as 0.500, 0.515, 0.530 (differences.md).
TEST_F(PublicSkins, ItemsLeaveASplitPaneOfFiveLikeJavaFX)
{
    using namespace cnaui::scene::control;
    using cnaui::scene::layout::StackPane;
    const auto make = [] {
        return std::make_shared<SplitPane>(std::make_shared<StackPane>(), std::make_shared<StackPane>(), std::make_shared<StackPane>(), std::make_shared<StackPane>(),
                                           std::make_shared<StackPane>());
    };
    std::vector<std::shared_ptr<SplitPane>> panes;
    auto root = std::make_shared<cnaui::scene::layout::VBox>();
    for (int i = 0; i < 6; ++i)
    {
        panes.push_back(make());
        root->getChildren().add(panes.back());
    }
    show(root, 400, 600);
    for (const auto& p : panes)
        p->setDividerPositions(0.1, 0.3, 0.5, 0.7);
    frame();
    const auto positions = [](const SplitPane& p) {
        std::string s;
        for (const double d : p.getDividerPositions())
            s += std::format(" {:.3f}", d);
        return s;
    };
    const char* expected[] = {" 0.500 0.515 0.530", " 0.101 0.500 0.515", " 0.101 0.299 0.500", " 0.101 0.299 0.500", " 0.101 0.299 0.500"};
    for (int i = 0; i < 5; ++i)
    {
        panes[static_cast<std::size_t>(i)]->getItems().removeAt(i);
        frame();
        EXPECT_EQ(positions(*panes[static_cast<std::size_t>(i)]), expected[i]) << "remove item " << i;
    }
    panes[5]->getItems().remove(1, 3);
    frame();
    EXPECT_EQ(positions(*panes[5]), " 0.101 0.500");
}

// JavaFX 21, tools/javafx-probes/TextEditLab-fx.txt: text, caret, anchor, selection and undo of a text field through the editing
// methods of TextInputControl, step by step. JavaFX throws IllegalArgumentException for deleteText(5, 2).
TEST_F(PublicSkins, TextEditingStepByStepLikeJavaFX)
{
    using cnaui::scene::control::TextField;
    auto f = std::make_shared<TextField>("hello brave new world");
    show(std::make_shared<cnaui::scene::layout::VBox>(f), 400, 100);
    frame();
    std::string log;
    const auto s = [&](const std::string& what, const std::function<void()>& action) {
        try
        {
            action();
        }
        catch (const std::invalid_argument&)
        {
            log += what + " -> IllegalArgumentException\n";
            return;
        }
        log += std::format("{} -> [{}] caret {} anchor {} selection {} [{}] undo {} redo {}\n", what, f->getText(), f->getCaretPosition(), f->getAnchor(),
                           f->getSelection().toString(), f->getSelectedText(), f->isUndoable(), f->isRedoable());
    };
    // The field has the focus here and so its text is selected; in the probe JavaFX's window had no focus yet.
    s("made", [&] { f->home(); });
    s("selectRange(6, 11)", [&] { f->selectRange(6, 11); });
    s("selectRange(11, 6)", [&] { f->selectRange(11, 6); });
    s("replaceSelection(\"bold\")", [&] { f->replaceSelection("bold"); });
    s("undo()", [&] { f->undo(); });
    s("redo()", [&] { f->redo(); });
    s("positionCaret(3)", [&] { f->positionCaret(3); });
    s("selectPositionCaret(8)", [&] { f->selectPositionCaret(8); });
    s("extendSelection(1)", [&] { f->extendSelection(1); });
    s("deleteText(0, 2)", [&] { f->deleteText(0, 2); });
    s("deletePreviousChar()", [&] { f->deletePreviousChar(); });
    s("deleteNextChar()", [&] { f->deleteNextChar(); });
    s("end(), backward()", [&] { f->end(); f->backward(); });
    s("previousWord()", [&] { f->previousWord(); });
    s("previousWord()", [&] { f->previousWord(); });
    s("nextWord()", [&] { f->nextWord(); });
    s("endOfNextWord()", [&] { f->endOfNextWord(); });
    s("selectPreviousWord()", [&] { f->selectPreviousWord(); });
    s("selectHome()", [&] { f->selectHome(); });
    s("selectEnd()", [&] { f->selectEnd(); });
    s("deselect()", [&] { f->deselect(); });
    s("insertText(0, \">> \")", [&] { f->insertText(0, ">> "); });
    s("appendText(\"!\")", [&] { f->appendText("!"); });
    s("replaceText(0, 3, \"\")", [&] { f->replaceText(0, 3, ""); });
    s("selectRange(-5, 100)", [&] { f->selectRange(-5, 100); });
    s("positionCaret(100)", [&] { f->positionCaret(100); });
    s("deleteText(5, 2)", [&] { f->deleteText(5, 2); });
    s("selectAll(), clear()", [&] { f->selectAll(); f->clear(); });
    s("undo()", [&] { f->undo(); });
    s("undo(), undo()", [&] { f->undo(); f->undo(); });
    s("setText(\"a b\")", [&] { f->setText("a b"); });
    s("undo()", [&] { f->undo(); });
    s("selectNextWord()", [&] { f->home(); f->selectNextWord(); });
    s("selectEndOfNextWord()", [&] { f->selectEndOfNextWord(); });
    s("selectBackward()", [&] { f->selectBackward(); });
    s("selectForward(), selectForward()", [&] { f->selectForward(); f->selectForward(); });
    EXPECT_EQ(log, R"(made -> [hello brave new world] caret 0 anchor 0 selection 0, 0 [] undo false redo false
selectRange(6, 11) -> [hello brave new world] caret 11 anchor 6 selection 6, 11 [brave] undo false redo false
selectRange(11, 6) -> [hello brave new world] caret 6 anchor 11 selection 6, 11 [brave] undo false redo false
replaceSelection("bold") -> [hello bold new world] caret 10 anchor 10 selection 10, 10 [] undo true redo false
undo() -> [hello brave new world] caret 11 anchor 6 selection 6, 11 [brave] undo false redo true
redo() -> [hello bold new world] caret 10 anchor 10 selection 10, 10 [] undo true redo false
positionCaret(3) -> [hello bold new world] caret 3 anchor 3 selection 3, 3 [] undo true redo false
selectPositionCaret(8) -> [hello bold new world] caret 8 anchor 3 selection 3, 8 [lo bo] undo true redo false
extendSelection(1) -> [hello bold new world] caret 1 anchor 8 selection 1, 8 [ello bo] undo true redo false
deleteText(0, 2) -> [llo bold new world] caret 0 anchor 0 selection 0, 0 [] undo true redo false
deletePreviousChar() -> [llo bold new world] caret 0 anchor 0 selection 0, 0 [] undo true redo false
deleteNextChar() -> [lo bold new world] caret 0 anchor 0 selection 0, 0 [] undo true redo false
end(), backward() -> [lo bold new world] caret 16 anchor 16 selection 16, 16 [] undo true redo false
previousWord() -> [lo bold new world] caret 12 anchor 12 selection 12, 12 [] undo true redo false
previousWord() -> [lo bold new world] caret 8 anchor 8 selection 8, 8 [] undo true redo false
nextWord() -> [lo bold new world] caret 12 anchor 12 selection 12, 12 [] undo true redo false
endOfNextWord() -> [lo bold new world] caret 17 anchor 17 selection 17, 17 [] undo true redo false
selectPreviousWord() -> [lo bold new world] caret 12 anchor 17 selection 12, 17 [world] undo true redo false
selectHome() -> [lo bold new world] caret 0 anchor 17 selection 0, 17 [lo bold new world] undo true redo false
selectEnd() -> [lo bold new world] caret 17 anchor 17 selection 17, 17 [] undo true redo false
deselect() -> [lo bold new world] caret 17 anchor 17 selection 17, 17 [] undo true redo false
insertText(0, ">> ") -> [>> lo bold new world] caret 3 anchor 3 selection 3, 3 [] undo true redo false
appendText("!") -> [>> lo bold new world!] caret 21 anchor 21 selection 21, 21 [] undo true redo false
replaceText(0, 3, "") -> [lo bold new world!] caret 0 anchor 0 selection 0, 0 [] undo true redo false
selectRange(-5, 100) -> [lo bold new world!] caret 18 anchor 0 selection 0, 18 [lo bold new world!] undo true redo false
positionCaret(100) -> [lo bold new world!] caret 18 anchor 18 selection 18, 18 [] undo true redo false
deleteText(5, 2) -> IllegalArgumentException
selectAll(), clear() -> [] caret 0 anchor 0 selection 0, 0 [] undo false redo false
undo() -> [] caret 0 anchor 0 selection 0, 0 [] undo false redo false
undo(), undo() -> [] caret 0 anchor 0 selection 0, 0 [] undo false redo false
setText("a b") -> [a b] caret 0 anchor 0 selection 0, 0 [] undo false redo false
undo() -> [a b] caret 0 anchor 0 selection 0, 0 [] undo false redo false
selectNextWord() -> [a b] caret 2 anchor 0 selection 0, 2 [a ] undo false redo false
selectEndOfNextWord() -> [a b] caret 3 anchor 0 selection 0, 3 [a b] undo false redo false
selectBackward() -> [a b] caret 2 anchor 0 selection 0, 2 [a ] undo false redo false
selectForward(), selectForward() -> [a b] caret 3 anchor 0 selection 0, 3 [a b] undo false redo false
)");
}

// JavaFX 21, tools/javafx-probes/FocusSelectLab-fx.txt: a text field that gains the focus selects all its text, with the caret at 0,
// wherever its caret was.
TEST_F(PublicSkins, AFieldSelectsItsTextOnFocusLikeJavaFX)
{
    using cnaui::scene::control::TextField;
    auto f = std::make_shared<TextField>("hello world");
    auto b = std::make_shared<cnaui::scene::control::Button>("b");
    auto g = std::make_shared<TextField>("second field");
    show(std::make_shared<cnaui::scene::layout::VBox>(f, b, g), 300, 200);
    frame();
    const auto state = [](const TextField& t) { return std::format("focused {}, caret {}, selection {}", t.isFocused(), t.getCaretPosition(), t.getSelection().toString()); };
    b->requestFocus();
    f->requestFocus();
    frame();
    EXPECT_EQ(state(*f), "focused true, caret 0, selection 0, 11");
    g->positionCaret(3);
    g->requestFocus();
    frame();
    EXPECT_EQ(state(*g), "focused true, caret 0, selection 0, 12");
    g->positionCaret(2);
    f->requestFocus();
    g->requestFocus();
    frame();
    EXPECT_EQ(state(*g), "focused true, caret 0, selection 0, 12");
}

// JavaFX 21, tools/javafx-probes/ComboValueLab-fx.txt: value and selection of a combo box and a choice box as values are set,
// selections made and items changed; JavaFX's null is the empty string here. The two differ in JavaFX: a combo box whose selected
// item goes selects the item before, a choice box keeps its value and selects nothing. The editor of a combo box that is not
// editable stays empty.
TEST_F(PublicSkins, ComboAndChoiceValuesLikeJavaFX)
{
    using namespace cnaui::scene::control;
    using cnaui::collections::FXCollections;
    auto c = std::make_shared<ComboBox<std::string>>(FXCollections::observableArrayList<std::string>("a", "b", "c", "d"));
    auto h = std::make_shared<ChoiceBox<std::string>>(FXCollections::observableArrayList<std::string>("a", "b", "c", "d"));
    show(std::make_shared<cnaui::scene::layout::VBox>(c, h), 300, 200);
    frame();
    std::string log;
    const auto text = [](const std::string& v) { return v.empty() ? std::string("null") : v; };
    const auto s = [&](const std::string& what, const std::function<void()>& action) {
        action();
        frame();
        log += std::format("{} -> combo value {} index {} item {} editor [{}]; choice value {} index {} item {}\n", what, text(c->getValue()),
                           c->getSelectionModel()->getSelectedIndex(), text(c->getSelectionModel()->getSelectedItem()), c->getEditor()->getText(), text(h->getValue()),
                           h->getSelectionModel()->getSelectedIndex(), text(h->getSelectionModel()->getSelectedItem()));
    };
    const auto both = [&](const std::string& what, const std::function<void(ComboBox<std::string>&)>& rc, const std::function<void(ChoiceBox<std::string>&)>& rh) {
        s(what, [&] { rc(*c); rh(*h); });
    };
    s("made", [] {});
    both("setValue(c)", [](auto& x) { x.setValue("c"); }, [](auto& x) { x.setValue("c"); });
    both("setValue(zz), not an item", [](auto& x) { x.setValue("zz"); }, [](auto& x) { x.setValue("zz"); });
    both("select(1)", [](auto& x) { x.getSelectionModel()->select(1); }, [](auto& x) { x.getSelectionModel()->select(1); });
    both("remove item 0", [](auto& x) { x.getItems().removeAt(0); }, [](auto& x) { x.getItems().removeAt(0); });
    both("insert x at 0", [](auto& x) { x.getItems().add(0, "x"); }, [](auto& x) { x.getItems().add(0, "x"); });
    both("remove the selected b", [](auto& x) { x.getItems().remove(std::string("b")); }, [](auto& x) { x.getItems().remove(std::string("b")); });
    both("select(d)", [](auto& x) { x.getSelectionModel()->select(std::string("d")); }, [](auto& x) { x.getSelectionModel()->select(std::string("d")); });
    // From here JavaFX's states depend on the oddities that ItemsChangeUnderAComboAndChoiceValueLikeJavaFX lists; the editable steps
    // start from the state JavaFX reached: no value, the items s.
    c->getItems().setAll(std::vector<std::string>{"s"});
    h->getItems().setAll(std::vector<std::string>{"s"});
    c->setValue("");
    h->setValue("");
    frame();
    s("combo setEditable(true)", [&] { c->setEditable(true); });
    s("combo setValue(t)", [&] { c->setValue("t"); });
    s("combo editor text u", [&] { c->getEditor()->setText("u"); });
    s("combo commitValue()", [&] { c->commitValue(); });
    s("combo editor text s, commitValue()", [&] { c->getEditor()->setText("s"); c->commitValue(); });
    s("combo cancelEdit()", [&] { c->getEditor()->setText("w"); c->cancelEdit(); });
    s("combo setEditable(false)", [&] { c->setEditable(false); });
    EXPECT_EQ(log, R"(made -> combo value null index -1 item null editor []; choice value null index -1 item null
setValue(c) -> combo value c index 2 item c editor []; choice value c index 2 item c
setValue(zz), not an item -> combo value zz index -1 item zz editor []; choice value zz index -1 item zz
select(1) -> combo value b index 1 item b editor []; choice value b index 1 item b
remove item 0 -> combo value b index 0 item b editor []; choice value b index 0 item b
insert x at 0 -> combo value b index 1 item b editor []; choice value b index 1 item b
remove the selected b -> combo value x index 0 item x editor []; choice value b index -1 item b
select(d) -> combo value d index 2 item d editor []; choice value d index 2 item d
combo setEditable(true) -> combo value null index -1 item null editor []; choice value null index -1 item null
combo setValue(t) -> combo value t index -1 item t editor [t]; choice value null index -1 item null
combo editor text u -> combo value t index -1 item t editor [u]; choice value null index -1 item null
combo commitValue() -> combo value u index -1 item u editor [u]; choice value null index -1 item null
combo editor text s, commitValue() -> combo value s index 0 item s editor [s]; choice value null index -1 item null
combo cancelEdit() -> combo value s index 0 item s editor [s]; choice value null index -1 item null
combo setEditable(false) -> combo value s index 0 item s editor [s]; choice value null index -1 item null
)");
}

// JavaFX 21, tools/javafx-probes/ComboItemsLab-fx.txt: what changes of the items of a combo box and a choice box do to the value c
// that is selected (a in one case).
TEST_F(PublicSkins, ItemsChangeUnderAComboAndChoiceValueLikeJavaFX)
{
    using namespace cnaui::scene::control;
    using cnaui::collections::FXCollections;
    using List = cnaui::collections::ObservableList<std::string>;
    auto root = std::make_shared<cnaui::scene::layout::VBox>();
    show(root, 300, 200);
    const auto text = [](const std::string& v) { return v.empty() ? std::string("null") : v; };
    const auto run = [&](const std::string& what, const std::function<void(List&)>& setup, const std::function<void(List&)>& change) {
        auto c = std::make_shared<ComboBox<std::string>>(FXCollections::observableArrayList<std::string>("a", "b", "c", "d"));
        auto h = std::make_shared<ChoiceBox<std::string>>(FXCollections::observableArrayList<std::string>("a", "b", "c", "d"));
        root->getChildren().setAll(std::vector<cnaui::scene::NodePtr>{c, h});
        c->setValue("c");
        h->setValue("c");
        setup(c->getItems());
        setup(h->getItems());
        if (what.starts_with("select a"))
        {
            c->setValue("a");
            h->setValue("a");
        }
        change(c->getItems());
        change(h->getItems());
        frame();
        return std::format("{} -> combo {} {} {}; choice {} {} {}", what, text(c->getValue()), c->getSelectionModel()->getSelectedIndex(), text(c->getSelectionModel()->getSelectedItem()),
                           text(h->getValue()), h->getSelectionModel()->getSelectedIndex(), text(h->getSelectionModel()->getSelectedItem()));
    };
    const auto none = [](List&) {};
    const auto str = [](const char* s) { return std::string(s); };
    std::vector<std::string> got;
    got.push_back(run("set(2, e), the selected c", none, [](List& l) { l.set(2, "e"); }));
    got.push_back(run("set(0, e), another item", none, [](List& l) { l.set(0, "e"); }));
    got.push_back(run("set(2, c), the same", none, [](List& l) { l.set(2, "c"); }));
    got.push_back(run("setAll(a, b, c, d), the same", none, [](List& l) { l.setAll(std::vector<std::string>{"a", "b", "c", "d"}); }));
    got.push_back(run("setAll(c), c first", none, [](List& l) { l.setAll(std::vector<std::string>{"c"}); }));
    got.push_back(run("setAll(x, y)", none, [](List& l) { l.setAll(std::vector<std::string>{"x", "y"}); }));
    got.push_back(run("remove(c)", none, [&](List& l) { l.remove(str("c")); }));
    got.push_back(run("remove(c), then a, b, d", none, [&](List& l) { l.remove(str("c")); l.remove(str("a")); l.remove(str("b")); l.remove(str("d")); }));
    got.push_back(run("remove(a), b, d, then c last", none, [&](List& l) { l.remove(str("a")); l.remove(str("b")); l.remove(str("d")); l.remove(str("c")); }));
    got.push_back(run("clear()", none, [](List& l) { l.clear(); }));
    got.push_back(run("select a, remove(a), the first", none, [&](List& l) { l.remove(str("a")); }));
    got.push_back(run("only c left, remove(c)", [&](List& l) { l.removeAll(std::vector<std::string>{"a", "b", "d"}); }, [&](List& l) { l.remove(str("c")); }));
    got.push_back(run("removeAll(a, b), c stays", none, [](List& l) { l.removeAll(std::vector<std::string>{"a", "b"}); }));
    got.push_back(run("remove(0, 3), c with them", none, [](List& l) { l.remove(0, 3); }));
    got.push_back(run("sort reversed", none, [](List& l) { FXCollections::reverse(l); }));
    got.push_back(run("add(0, z)", none, [](List& l) { l.add(0, "z"); }));
    std::string log;
    for (const auto& line : got)
        log += line + "\n";
    // As in JavaFX but for the lines marked: there JavaFX ends in states CNAUI does not take over (differences.md), such as a
    // selected index that shows another item or none, a value of null with a selected index, or a value that is dropped although
    // the items keep it.
    EXPECT_EQ(log, R"(set(2, e), the selected c -> combo e 2 e; choice c -1 c
set(0, e), another item -> combo c 2 c; choice c 2 c
set(2, c), the same -> combo c 2 c; choice c 2 c
setAll(a, b, c, d), the same -> combo c 2 c; choice c 2 c
setAll(c), c first -> combo c 0 c; choice c 0 c
setAll(x, y) -> combo c -1 null; choice c -1 c
remove(c) -> combo b 1 b; choice c -1 c
remove(c), then a, b, d -> combo null -1 null; choice c -1 c
remove(a), b, d, then c last -> combo null -1 null; choice null -1 null
clear() -> combo null -1 null; choice null -1 null
select a, remove(a), the first -> combo null -1 null; choice a -1 a
only c left, remove(c) -> combo null -1 null; choice null -1 null
removeAll(a, b), c stays -> combo c 0 c; choice c 0 c
remove(0, 3), c with them -> combo null -1 null; choice c -1 c
sort reversed -> combo c 1 c; choice c 1 c
add(0, z) -> combo c 3 c; choice c 3 c
)");
    // Lines that differ, with JavaFX's:
    //   set(2, e), the selected c -> combo c 2 c        (index 2 shows e)
    //   set(2, c), the same -> choice null -1 null      (the value goes although c is still there)
    //   setAll(a, b, c, d), the same -> combo null 2 null; choice null -1 null
    //   setAll(c), c first -> combo null 0 null; choice null -1 null
    //   setAll(x, y) -> combo c 2 c                     (index 2 of two items; selection2-fx.txt has c -1 null after other steps)
    //   sort reversed -> combo null 1 null; choice null -1 null
}

// JavaFX 21, tools/javafx-probes/ComboEditorLab-fx.txt: the editor of a combo box shows the value while it is editable and when it
// becomes so; other items keep a value that was not selected and select it if they have it.
TEST_F(PublicSkins, ComboEditorAndOtherItemsLikeJavaFX)
{
    using namespace cnaui::scene::control;
    using cnaui::collections::FXCollections;
    auto c = std::make_shared<ComboBox<std::string>>(FXCollections::observableArrayList<std::string>("a", "b", "c"));
    show(std::make_shared<cnaui::scene::layout::VBox>(c), 300, 200);
    c->setValue("b");
    frame();
    EXPECT_EQ(c->getEditor()->getText(), "");
    c->setEditable(true);
    frame();
    EXPECT_EQ(c->getEditor()->getText(), "b");
    c->setValue("c");
    frame();
    EXPECT_EQ(c->getEditor()->getText(), "c");
    c->setEditable(false);
    c->setValue("a");
    frame();
    EXPECT_EQ(c->getEditor()->getText(), "c");
    // JavaFX keeps "c" here when the box becomes editable again; CNAUI shows the value, as on the first time.
    c->setEditable(true);
    frame();
    EXPECT_EQ(c->getEditor()->getText(), "a");
    auto e = std::make_shared<ComboBox<std::string>>(FXCollections::observableArrayList<std::string>("a", "b", "c"));
    auto h = std::make_shared<ChoiceBox<std::string>>(FXCollections::observableArrayList<std::string>("a", "b", "c"));
    show(std::make_shared<cnaui::scene::layout::VBox>(e, h), 300, 200);
    const auto state = [&] { return std::format("combo {} {}; choice {} {}", e->getValue(), e->getSelectionModel()->getSelectedIndex(), h->getValue(), h->getSelectionModel()->getSelectedIndex()); };
    e->setValue("zz");
    h->setValue("zz");
    e->setItems(FXCollections::observableArrayList<std::string>("q", "r"));
    h->setItems(FXCollections::observableArrayList<std::string>("q", "r"));
    frame();
    EXPECT_EQ(state(), "combo zz -1; choice zz -1");
    e->setValue("zz");
    h->setValue("zz");
    e->setItems(FXCollections::observableArrayList<std::string>("zz", "r"));
    h->setItems(FXCollections::observableArrayList<std::string>("zz", "r"));
    frame();
    EXPECT_EQ(state(), "combo zz 0; choice zz 0");
    // ComboItemsLab: a selected value stays in a combo box if the other items have it and goes if not; a choice box drops it.
    e->setValue("r");
    h->setValue("r");
    e->setItems(FXCollections::observableArrayList<std::string>("q", "r"));
    h->setItems(FXCollections::observableArrayList<std::string>("q", "r"));
    frame();
    EXPECT_EQ(state(), "combo r 1; choice  -1");
    e->setItems(FXCollections::observableArrayList<std::string>("x", "y"));
    frame();
    EXPECT_EQ(state(), "combo  -1; choice  -1");
}

// JavaFX 21, tools/javafx-probes/SliderValueLab-fx.txt: the value of a slider and a scroll bar through values out of range,
// increments, adjustValue, snapping to ticks and changes of min and max under the value.
TEST_F(PublicSkins, SliderAndScrollBarValuesLikeJavaFX)
{
    using namespace cnaui::scene::control;
    auto s = std::make_shared<Slider>(0, 100, 50);
    auto b = std::make_shared<ScrollBar>();
    show(std::make_shared<cnaui::scene::layout::VBox>(s, b), 300, 100);
    frame();
    std::string log;
    const auto j = [](double v) { return cnaui::detail::javaText(v); };
    const auto st = [&](const std::string& what, const std::function<void()>& action) {
        action();
        frame();
        log += what + " -> slider " + j(s->getMin()) + ".." + j(s->getMax()) + " value " + j(s->getValue()) + "; scroll bar " + j(b->getMin()) + ".." + j(b->getMax()) + " value " + j(b->getValue()) + "\n";
    };
    const double nan = std::numeric_limits<double>::quiet_NaN();
    st("made", [] {});
    st("setValue(150)", [&] { s->setValue(150); b->setValue(150); });
    st("setValue(-20)", [&] { s->setValue(-20); b->setValue(-20); });
    st("setValue(NaN)", [&] { s->setValue(nan); b->setValue(nan); });
    st("setValue(33.3)", [&] { s->setValue(33.3); b->setValue(33.3); });
    st("increment()", [&] { s->increment(); b->increment(); });
    st("decrement() twice", [&] { s->decrement(); s->decrement(); b->decrement(); b->decrement(); });
    st("setBlockIncrement(30), increment()", [&] { s->setBlockIncrement(30); s->increment(); b->setUnitIncrement(30); b->increment(); });
    st("adjustValue(77.7)", [&] { s->adjustValue(77.7); b->adjustValue(0.777); });
    st("adjustValue(200)", [&] { s->adjustValue(200); b->adjustValue(2); });
    st("setMajorTickUnit(25), snap, setValue(40)", [&] { s->setMajorTickUnit(25); s->setMinorTickCount(0); s->setSnapToTicks(true); s->setValue(40); b->setValue(40); });
    st("adjustValue(40)", [&] { s->adjustValue(40); b->adjustValue(0.4); });
    st("increment() snapping", [&] { s->increment(); b->increment(); });
    st("setMinorTickCount(4), adjustValue(41)", [&] { s->setMinorTickCount(4); s->adjustValue(41); b->adjustValue(0.41); });
    st("setMax(30)", [&] { s->setMax(30); b->setMax(30); });
    st("setMin(50), above max", [&] { s->setMin(50); b->setMin(50); });
    st("setMax(80)", [&] { s->setMax(80); b->setMax(80); });
    st("setMin(0), setValue(10)", [&] { s->setMin(0); b->setMin(0); s->setValue(10); b->setValue(10); });
    st("setMin(20)", [&] { s->setMin(20); b->setMin(20); });
    EXPECT_EQ(log, R"(made -> slider 0.0..100.0 value 50.0; scroll bar 0.0..100.0 value 0.0
setValue(150) -> slider 0.0..100.0 value 100.0; scroll bar 0.0..100.0 value 150.0
setValue(-20) -> slider 0.0..100.0 value 0.0; scroll bar 0.0..100.0 value -20.0
setValue(NaN) -> slider 0.0..100.0 value NaN; scroll bar 0.0..100.0 value NaN
setValue(33.3) -> slider 0.0..100.0 value 33.3; scroll bar 0.0..100.0 value 33.3
increment() -> slider 0.0..100.0 value 43.3; scroll bar 0.0..100.0 value 34.3
decrement() twice -> slider 0.0..100.0 value 23.299999999999997; scroll bar 0.0..100.0 value 32.3
setBlockIncrement(30), increment() -> slider 0.0..100.0 value 53.3; scroll bar 0.0..100.0 value 62.3
adjustValue(77.7) -> slider 0.0..100.0 value 77.7; scroll bar 0.0..100.0 value 72.3
adjustValue(200) -> slider 0.0..100.0 value 100.0; scroll bar 0.0..100.0 value 82.3
setMajorTickUnit(25), snap, setValue(40) -> slider 0.0..100.0 value 40.0; scroll bar 0.0..100.0 value 40.0
adjustValue(40) -> slider 0.0..100.0 value 50.0; scroll bar 0.0..100.0 value 40.0
increment() snapping -> slider 0.0..100.0 value 75.0; scroll bar 0.0..100.0 value 70.0
setMinorTickCount(4), adjustValue(41) -> slider 0.0..100.0 value 40.0; scroll bar 0.0..100.0 value 60.0
setMax(30) -> slider 0.0..30.0 value 30.0; scroll bar 0.0..30.0 value 60.0
setMin(50), above max -> slider 50.0..50.0 value 50.0; scroll bar 50.0..30.0 value 60.0
setMax(80) -> slider 50.0..80.0 value 50.0; scroll bar 50.0..80.0 value 60.0
setMin(0), setValue(10) -> slider 0.0..80.0 value 10.0; scroll bar 0.0..80.0 value 10.0
setMin(20) -> slider 20.0..80.0 value 20.0; scroll bar 20.0..80.0 value 10.0
)");
}

// JavaFX 21, tools/javafx-probes/ListOpsLab-fx.txt: the change reports of an observable list for compound operations and the
// FXCollections helpers. JavaFX's subList(2, 5).clear() is remove(2, 5) here, which reports the same.
TEST(ObservableListLikeJavaFX, CompoundOperationsReportLikeJavaFX)
{
    using cnaui::collections::FXCollections;
    using List = cnaui::collections::ObservableList<std::string>;
    const auto join = [](const std::vector<std::string>& v) {
        std::string s = "[";
        for (std::size_t i = 0; i < v.size(); ++i)
            s += (i ? ", " : "") + v[i];
        return s + "]";
    };
    std::string all;
    const auto run = [&](const std::string& what, const std::function<void(List&)>& op) {
        auto l = FXCollections::observableArrayList<std::string>("a", "b", "c", "d", "e", "f");
        std::string log;
        auto watch = l->addListener([&](List::Change& c) {
            log += " {";
            while (c.next())
            {
                log += std::format(" [{},{})", c.getFrom(), c.getTo());
                if (c.wasPermutated())
                {
                    log += " perm";
                    for (int i = c.getFrom(); i < c.getTo(); ++i)
                        log += " " + std::to_string(c.getPermutation(i));
                }
                else if (c.wasUpdated())
                    log += " updated";
                else
                {
                    if (c.wasRemoved())
                        log += " removed " + join(c.getRemoved());
                    if (c.wasAdded())
                        log += " added " + join(c.getAddedSubList());
                }
            }
            log += " }";
        });
        op(*l);
        all += what + " -> " + join(l->asVector()) + log + "\n";
    };
    run("removeAll(b, d, e)", [](List& l) { l.removeAll("b", "d", "e"); });
    run("retainAll(a, c, f)", [](List& l) { l.retainAll("a", "c", "f"); });
    run("removeIf(b or c or f)", [](List& l) { l.removeIf([](const std::string& s) { return s == "b" || s == "c" || s == "f"; }); });
    run("addAll(2, x, y)", [](List& l) { l.addAll(2, std::vector<std::string>{"x", "y"}); });
    run("setAll(a, b, x)", [](List& l) { l.setAll(std::vector<std::string>{"a", "b", "x"}); });
    run("setAll(same)", [](List& l) { l.setAll(std::vector<std::string>{"a", "b", "c", "d", "e", "f"}); });
    run("set(1, b), same", [](List& l) { l.set(1, "b"); });
    run("remove(1, 4)", [](List& l) { l.remove(1, 4); });
    run("subList(2, 5).clear()", [](List& l) { l.remove(2, 5); });
    run("sort reversed", [](List& l) { l.sort(std::greater<>()); });
    run("sort, already sorted", [](List& l) { FXCollections::sort(l); });
    run("FXCollections.reverse", [](List& l) { FXCollections::reverse(l); });
    run("FXCollections.rotate(2)", [](List& l) { FXCollections::rotate(l, 2); });
    run("FXCollections.rotate(-1)", [](List& l) { FXCollections::rotate(l, -1); });
    run("FXCollections.fill(z)", [](List& l) { FXCollections::fill(l, std::string("z")); });
    run("FXCollections.replaceAll(c, z)", [](List& l) { FXCollections::replaceAll(l, std::string("c"), std::string("z")); });
    run("FXCollections.replaceAll(q, z), none", [](List& l) { FXCollections::replaceAll(l, std::string("q"), std::string("z")); });
    run("FXCollections.copy(x, y)", [](List& l) { FXCollections::copy(l, std::vector<std::string>{"x", "y"}); });
    run("replaceAll(upper)", [](List& l) { l.replaceAll([](const std::string& s) { return std::string(1, static_cast<char>(std::toupper(static_cast<unsigned char>(s[0])))); }); });
    run("clear()", [](List& l) { l.clear(); });
    run("removeAll(), nothing", [](List& l) { l.removeAll(std::vector<std::string>{}); });
    run("addAll(), nothing", [](List& l) { l.addAll(std::vector<std::string>{}); });
    EXPECT_EQ(all, R"(removeAll(b, d, e) -> [a, c, f] { [1,1) removed [b] [2,2) removed [d, e] }
retainAll(a, c, f) -> [a, c, f] { [1,1) removed [b] [2,2) removed [d, e] }
removeIf(b or c or f) -> [a, d, e] { [1,1) removed [b] } { [1,1) removed [c] } { [3,3) removed [f] }
addAll(2, x, y) -> [a, b, x, y, c, d, e, f] { [2,4) added [x, y] }
setAll(a, b, x) -> [a, b, x] { [0,3) removed [a, b, c, d, e, f] added [a, b, x] }
setAll(same) -> [a, b, c, d, e, f] { [0,6) removed [a, b, c, d, e, f] added [a, b, c, d, e, f] }
set(1, b), same -> [a, b, c, d, e, f] { [1,2) removed [b] added [b] }
remove(1, 4) -> [a, e, f] { [1,1) removed [b, c, d] }
subList(2, 5).clear() -> [a, b, f] { [2,2) removed [c, d, e] }
sort reversed -> [f, e, d, c, b, a] { [0,6) perm 5 4 3 2 1 0 }
sort, already sorted -> [a, b, c, d, e, f] { [0,6) perm 0 1 2 3 4 5 }
FXCollections.reverse -> [f, e, d, c, b, a] { [0,6) removed [a, b, c, d, e, f] added [f, e, d, c, b, a] }
FXCollections.rotate(2) -> [e, f, a, b, c, d] { [0,6) removed [a, b, c, d, e, f] added [e, f, a, b, c, d] }
FXCollections.rotate(-1) -> [b, c, d, e, f, a] { [0,6) removed [a, b, c, d, e, f] added [b, c, d, e, f, a] }
FXCollections.fill(z) -> [z, z, z, z, z, z] { [0,6) removed [a, b, c, d, e, f] added [z, z, z, z, z, z] }
FXCollections.replaceAll(c, z) -> [a, b, z, d, e, f] { [0,6) removed [a, b, c, d, e, f] added [a, b, z, d, e, f] }
FXCollections.replaceAll(q, z), none -> [a, b, c, d, e, f]
FXCollections.copy(x, y) -> [x, y, c, d, e, f] { [0,6) removed [a, b, c, d, e, f] added [x, y, c, d, e, f] }
replaceAll(upper) -> [A, B, C, D, E, F] { [0,1) removed [a] added [A] } { [1,2) removed [b] added [B] } { [2,3) removed [c] added [C] } { [3,4) removed [d] added [D] } { [4,5) removed [e] added [E] } { [5,6) removed [f] added [F] }
clear() -> [] { [0,0) removed [a, b, c, d, e, f] }
removeAll(), nothing -> [a, b, c, d, e, f]
addAll(), nothing -> [a, b, c, d, e, f]
)");
}

// JavaFX 21, tools/javafx-probes/ListEditLab-fx.txt: the editing index of a list and the edit events it fires through edit(), item
// changes and setEditable.
TEST_F(PublicSkins, ListEditingStepByStepLikeJavaFX)
{
    using namespace cnaui::scene::control;
    using cnaui::collections::FXCollections;
    using List = ListView<std::string>;
    auto l = std::make_shared<List>(FXCollections::observableArrayList<std::string>("a", "b", "c", "d"));
    l->setCellFactory(cell::TextFieldListCell<std::string>::forListView());
    std::string events;
    l->setOnEditStart([&](List::EditEvent& e) { events += std::format(" start({})", e.getIndex()); });
    l->setOnEditCommit([&](List::EditEvent& e) {
        events += std::format(" commit({},{})", e.getIndex(), e.getNewValue());
        l->getItems().set(e.getIndex(), e.getNewValue());
    });
    l->setOnEditCancel([&](List::EditEvent& e) { events += std::format(" cancel({})", e.getIndex()); });
    show(std::make_shared<cnaui::scene::layout::VBox>(l), 300, 300);
    frame();
    std::string log;
    const auto s = [&](const std::string& what, const std::function<void()>& action) {
        events.clear();
        action();
        frame();
        std::string items;
        for (const auto& each : l->getItems())
            items += (items.empty() ? "" : ", ") + each;
        log += std::format("{} -> editing {}, items [{}], events{}\n", what, l->getEditingIndex(), items, events);
    };
    s("made, not editable", [] {});
    s("edit(1), not editable", [&] { l->edit(1); });
    s("setEditable(true), edit(1)", [&] { l->setEditable(true); l->edit(1); });
    s("edit(1) again", [&] { l->edit(1); });
    s("edit(2)", [&] { l->edit(2); });
    s("edit(-1)", [&] { l->edit(-1); });
    s("edit(9)", [&] { l->edit(9); });
    s("edit(0), insert x at 0", [&] { l->edit(0); l->getItems().add(0, "x"); });
    s("remove item 1 (edited)", [&] { l->getItems().removeAt(1); });
    s("edit(2), setEditable(false)", [&] { l->edit(2); l->setEditable(false); });
    s("setEditable(true), edit(2), setItems(new)", [&] { l->setEditable(true); l->edit(2); l->setItems(FXCollections::observableArrayList<std::string>("p", "q", "r")); });
    s("edit(1), clear()", [&] { l->edit(1); l->getItems().clear(); });
    EXPECT_EQ(log, R"(made, not editable -> editing -1, items [a, b, c, d], events
edit(1), not editable -> editing -1, items [a, b, c, d], events
setEditable(true), edit(1) -> editing 1, items [a, b, c, d], events start(1)
edit(1) again -> editing 1, items [a, b, c, d], events
edit(2) -> editing 2, items [a, b, c, d], events cancel(1) start(2)
edit(-1) -> editing -1, items [a, b, c, d], events cancel(2)
edit(9) -> editing 9, items [a, b, c, d], events
edit(0), insert x at 0 -> editing -1, items [x, a, b, c, d], events start(0) cancel(0)
remove item 1 (edited) -> editing -1, items [x, b, c, d], events
edit(2), setEditable(false) -> editing 2, items [x, b, c, d], events start(2)
setEditable(true), edit(2), setItems(new) -> editing 2, items [p, q, r], events
edit(1), clear() -> editing -1, items [], events start(1) cancel(2) cancel(1)
)");
}

// JavaFX 21, tools/javafx-probes/TreeSelectLab-fx.txt: selection, focus, rows and levels of a tree view as branches collapse, expand,
// come and go.
TEST_F(PublicSkins, TreeSelectionThroughBranchesLikeJavaFX)
{
    using namespace cnaui::scene::control;
    using Item = TreeItem<std::string>;
    const auto item = [](const char* v, std::vector<std::shared_ptr<Item>> children = {}) {
        auto i = std::make_shared<Item>(v);
        for (auto& c : children)
            i->getChildren().add(c);
        i->setExpanded(true);
        return i;
    };
    auto a1 = item("a1"), a2 = item("a2"), a = item("a", {a1, a2}), b1 = item("b1"), b = item("b", {b1}), c = item("c"), root = item("root", {a, b, c});
    auto t = std::make_shared<TreeView<std::string>>(root);
    show(std::make_shared<cnaui::scene::layout::VBox>(t), 300, 400);
    frame();
    std::string log;
    const auto s = [&](const std::string& what, const std::function<void()>& action) {
        action();
        frame();
        const auto sel = t->getSelectionModel()->getSelectedItem();
        const auto foc = t->getFocusModel()->getFocusedItem();
        log += std::format("{} -> selected {} {}, focused {} {}, rows {}, row(a2) {}, row(b1) {}, level(a2) {}\n", what, t->getSelectionModel()->getSelectedIndex(),
                           sel ? sel->getValue() : "null", t->getFocusModel()->getFocusedIndex(), foc ? foc->getValue() : "null", t->getExpandedItemCount(), t->getRow(a2), t->getRow(b1),
                           TreeView<std::string>::getTreeItemLevel(a2));
    };
    s("made", [] {});
    s("select a2", [&] { t->getSelectionModel()->select(a2); });
    s("collapse a", [&] { a->setExpanded(false); });
    s("expand a", [&] { a->setExpanded(true); });
    s("select b1, collapse root", [&] { t->getSelectionModel()->select(b1); root->setExpanded(false); });
    s("expand root", [&] { root->setExpanded(true); });
    s("select c, remove a", [&] { t->getSelectionModel()->select(c); root->getChildren().remove(a); });
    s("add a back at 0", [&] { root->getChildren().add(0, a); });
    s("select b1, remove b", [&] { t->getSelectionModel()->select(b1); root->getChildren().remove(b); });
    s("select a1, a.getChildren().clear()", [&] { t->getSelectionModel()->select(a1); a->getChildren().clear(); });
    s("setShowRoot(false)", [&] { t->setShowRoot(false); });
    s("select(0)", [&] { t->getSelectionModel()->select(0); });
    s("setRoot(null)", [&] { t->setRoot(nullptr); });
    // As in JavaFX but for four lines (differences.md); JavaFX's:
    //   select c, remove a -> selected 5 null, focused 6 c            (the index stays, the item goes)
    //   add a back at 0 -> selected 5 null, focused 6 c
    //   select b1, remove b -> selected 4 c, focused 5 b1             (the focus stays at its number)
    //   select a1, a.getChildren().clear() -> selected 0 root, focused 0 root
    EXPECT_EQ(log, R"(made -> selected -1 null, focused 0 root, rows 7, row(a2) 3, row(b1) 5, level(a2) 2
select a2 -> selected 3 a2, focused 3 a2, rows 7, row(a2) 3, row(b1) 5, level(a2) 2
collapse a -> selected 1 a, focused 1 a, rows 5, row(a2) -1, row(b1) 3, level(a2) 2
expand a -> selected 1 a, focused 1 a, rows 7, row(a2) 3, row(b1) 5, level(a2) 2
select b1, collapse root -> selected 0 root, focused 0 root, rows 1, row(a2) -1, row(b1) -1, level(a2) 2
expand root -> selected 0 root, focused 0 root, rows 7, row(a2) 3, row(b1) 5, level(a2) 2
select c, remove a -> selected 3 c, focused 3 c, rows 4, row(a2) -1, row(b1) 2, level(a2) 1
add a back at 0 -> selected 6 c, focused 6 c, rows 7, row(a2) 3, row(b1) 5, level(a2) 2
select b1, remove b -> selected 4 c, focused 4 c, rows 5, row(a2) 3, row(b1) -1, level(a2) 2
select a1, a.getChildren().clear() -> selected 1 a, focused 1 a, rows 3, row(a2) -1, row(b1) -1, level(a2) 0
setShowRoot(false) -> selected 0 a, focused 0 a, rows 2, row(a2) -1, row(b1) -1, level(a2) 0
select(0) -> selected 0 a, focused 0 a, rows 2, row(a2) -1, row(b1) -1, level(a2) 0
setRoot(null) -> selected -1 null, focused -1 null, rows 0, row(a2) -1, row(b1) -1, level(a2) 0
)");
}

// JavaFX 21, tools/javafx-probes/TreeRemoveLab-fx.txt: where selection and focus go when items are removed around the selected item,
// each case on a fresh tree root(a(a1, a2), b(b1), c).
TEST_F(PublicSkins, TreeRemovalsMoveTheSelectionLikeJavaFX)
{
    using namespace cnaui::scene::control;
    using Item = TreeItem<std::string>;
    using Items = std::map<std::string, std::shared_ptr<Item>>;
    const auto item = [](const char* v, std::vector<std::shared_ptr<Item>> children = {}) {
        auto i = std::make_shared<Item>(v);
        for (auto& c : children)
            i->getChildren().add(c);
        i->setExpanded(true);
        return i;
    };
    auto box = std::make_shared<cnaui::scene::layout::VBox>();
    show(box, 300, 400);
    std::string log;
    const auto run = [&](const std::string& what, const std::string& select, const std::function<void(Items&)>& op) {
        auto a1 = item("a1"), a2 = item("a2"), a = item("a", {a1, a2}), b1 = item("b1"), b = item("b", {b1}), c = item("c"), root = item("root", {a, b, c});
        Items m{{"a1", a1}, {"a2", a2}, {"a", a}, {"b1", b1}, {"b", b}, {"c", c}, {"root", root}};
        auto t = std::make_shared<TreeView<std::string>>(root);
        box->getChildren().setAll(std::vector<cnaui::scene::NodePtr>{t});
        frame();
        t->getSelectionModel()->select(m[select]);
        op(m);
        frame();
        const auto sel = t->getSelectionModel()->getSelectedItem();
        const auto foc = t->getFocusModel()->getFocusedItem();
        log += std::format("{} -> selected {} {}, focused {} {}\n", what, t->getSelectionModel()->getSelectedIndex(), sel ? sel->getValue() : "null", t->getFocusModel()->getFocusedIndex(),
                           foc ? foc->getValue() : "null");
    };
    run("select b1, remove b", "b1", [](Items& m) { m["root"]->getChildren().remove(m["b"]); });
    run("select b1, remove b1", "b1", [](Items& m) { m["b"]->getChildren().remove(m["b1"]); });
    run("select a1, clear a's children", "a1", [](Items& m) { m["a"]->getChildren().clear(); });
    run("select a2, remove a1", "a2", [](Items& m) { m["a"]->getChildren().remove(m["a1"]); });
    run("select a1, remove a2", "a1", [](Items& m) { m["a"]->getChildren().remove(m["a2"]); });
    run("select c, remove a", "c", [](Items& m) { m["root"]->getChildren().remove(m["a"]); });
    run("select c, remove b", "c", [](Items& m) { m["root"]->getChildren().remove(m["b"]); });
    run("select a1, remove a", "a1", [](Items& m) { m["root"]->getChildren().remove(m["a"]); });
    run("select a, remove a", "a", [](Items& m) { m["root"]->getChildren().remove(m["a"]); });
    run("select c, remove c", "c", [](Items& m) { m["root"]->getChildren().remove(m["c"]); });
    run("select b, add x at 0", "b", [&](Items& m) { m["root"]->getChildren().add(0, item("x")); });
    run("select b1, add x to a", "b1", [&](Items& m) { m["a"]->getChildren().add(item("x")); });
    // The selection goes as in JavaFX: a removed item hands it to the row before, a removed branch to the row in its place. The
    // focus goes with the selection here; JavaFX leaves it at its number in five cases (focused 5 b1, 3 a2, 2 a1, 4 b, 5 b1), and in
    // two keeps the selected number for an item that is gone (select c, remove a or b -> selected 5 null). Clearing the children
    // of a selects the root in JavaFX and a here.
    EXPECT_EQ(log, R"(select b1, remove b -> selected 4 c, focused 4 c
select b1, remove b1 -> selected 4 b, focused 4 b
select a1, clear a's children -> selected 1 a, focused 1 a
select a2, remove a1 -> selected 2 a2, focused 2 a2
select a1, remove a2 -> selected 2 a1, focused 2 a1
select c, remove a -> selected 3 c, focused 3 c
select c, remove b -> selected 4 c, focused 4 c
select a1, remove a -> selected 1 b, focused 1 b
select a, remove a -> selected 0 root, focused 0 root
select c, remove c -> selected 5 b1, focused 5 b1
select b, add x at 0 -> selected 5 b, focused 5 b
select b1, add x to a -> selected 6 b1, focused 6 b1
)");
}

// JavaFX 21, tools/javafx-probes/SpinnerEditLab-fx.txt: the value and editor text of a spinner through steps, wrapping, commits of
// good and bad text, cancels and other value factories. NumberFormatException is std::invalid_argument here, IllegalStateException
// std::logic_error; JavaFX's null value is shown as null.
TEST_F(PublicSkins, SpinnerEditingStepByStepLikeJavaFX)
{
    using namespace cnaui::scene::control;
    auto s = std::make_shared<Spinner<int>>(0, 10, 5);
    show(std::make_shared<cnaui::scene::layout::VBox>(s), 300, 100);
    frame();
    std::string log;
    const auto value = [&] { return std::to_string(s->getValue()); };
    const auto st = [&](const std::string& what, const std::function<void()>& action) {
        std::string thrown;
        try
        {
            action();
            frame();
        }
        catch (const std::invalid_argument&)
        {
            thrown = "NumberFormatException; ";
        }
        catch (const std::logic_error& e)
        {
            thrown = std::string("IllegalStateException: ") + e.what() + "; ";
        }
        log += what + " -> " + thrown + "value " + value() + " editor [" + s->getEditor()->getText() + "]\n";
    };
    using Factory = SpinnerValueFactory<int>::IntegerSpinnerValueFactory;
    st("made", [] {});
    st("increment(3)", [&] { s->increment(3); });
    st("increment(5), past max", [&] { s->increment(5); });
    st("decrement(20)", [&] { s->decrement(20); });
    st("wrapAround, decrement()", [&] { s->getValueFactory()->setWrapAround(true); s->decrement(); });
    st("increment()", [&] { s->increment(); });
    st("increment(13)", [&] { s->increment(13); });
    st("decrement(25)", [&] { s->decrement(25); });
    st("editor text 7, not editable, commitValue()", [&] { s->getEditor()->setText("7"); s->commitValue(); });
    st("setEditable(true), editor 8, commitValue()", [&] { s->setEditable(true); s->getEditor()->setText("8"); s->commitValue(); });
    st("editor 42, commitValue()", [&] { s->getEditor()->setText("42"); s->commitValue(); });
    st("editor -3, commitValue()", [&] { s->getEditor()->setText("-3"); s->commitValue(); });
    st("editor abc, commitValue()", [&] { s->getEditor()->setText("abc"); s->commitValue(); });
    st("editor 6, cancelEdit()", [&] { s->getEditor()->setText("6"); s->cancelEdit(); });
    st("editor empty, commitValue()", [&] { s->getEditor()->setText(""); s->commitValue(); });
    st("getValueFactory().setValue(4)", [&] { s->getValueFactory()->setValue(4); });
    st("setValueFactory(1..3, 2)", [&] { s->setValueFactory(std::make_shared<Factory>(1, 3, 2)); });
    st("setMax(1) on the factory", [&] { std::dynamic_pointer_cast<Factory>(s->getValueFactory())->setMax(1); });
    st("setMin(5) on the factory", [&] { std::dynamic_pointer_cast<Factory>(s->getValueFactory())->setMin(5); });
    st("setValueFactory(null)", [&] { s->setValueFactory(nullptr); });
    st("increment() without a factory", [&] { s->increment(); });
    // As in JavaFX but for two lines (differences.md); JavaFX's:
    //   decrement(25) -> value 8 editor [8]                (its wrapping is not cyclic: SpinnerWrapLab)
    //   editor empty, commitValue() -> value null editor []  (an int has no null; the converter reads "" as 0)
    EXPECT_EQ(log, R"(made -> value 5 editor [5]
increment(3) -> value 8 editor [8]
increment(5), past max -> value 10 editor [10]
decrement(20) -> value 0 editor [0]
wrapAround, decrement() -> value 10 editor [10]
increment() -> value 0 editor [0]
increment(13) -> value 2 editor [2]
decrement(25) -> value 10 editor [10]
editor text 7, not editable, commitValue() -> value 10 editor [7]
setEditable(true), editor 8, commitValue() -> value 8 editor [8]
editor 42, commitValue() -> value 10 editor [10]
editor -3, commitValue() -> value 0 editor [0]
editor abc, commitValue() -> NumberFormatException; value 0 editor [abc]
editor 6, cancelEdit() -> value 0 editor [0]
editor empty, commitValue() -> value 0 editor [0]
getValueFactory().setValue(4) -> value 4 editor [4]
setValueFactory(1..3, 2) -> value 2 editor [2]
setMax(1) on the factory -> value 1 editor [1]
setMin(5) on the factory -> value 1 editor [1]
setValueFactory(null) -> value 1 editor [1]
increment() without a factory -> IllegalStateException: Can't increment Spinner with a null SpinnerValueFactory; value 1 editor [1]
)");
}

// JavaFX 21, tools/javafx-probes/MenuItemLab-fx.txt: fire() of radio and check items only sends the action (choosing them in a
// menu selects them), disabled items and menus still send it, and an item added to another menu leaves the first.
TEST_F(PublicSkins, MenuItemsFireAndMoveLikeJavaFX)
{
    using namespace cnaui::scene::control;
    auto g = std::make_shared<ToggleGroup>();
    auto r1 = std::make_shared<RadioMenuItem>("r1"), r2 = std::make_shared<RadioMenuItem>("r2"), r3 = std::make_shared<RadioMenuItem>("r3");
    r1->setToggleGroup(g);
    r2->setToggleGroup(g);
    auto chk = std::make_shared<CheckMenuItem>("check");
    auto plain = std::make_shared<MenuItem>("plain");
    std::string actions;
    for (const MenuItemPtr& i : std::vector<MenuItemPtr>{r1, r2, r3, chk, plain})
        i->setOnAction([&actions, raw = i.get()](cnaui::event::ActionEvent&) { actions += " " + raw->getText(); });
    auto m1 = std::make_shared<Menu>("m1", nullptr, r1, r2, r3, chk, plain);
    auto m2 = std::make_shared<Menu>("m2");
    show(std::make_shared<cnaui::scene::layout::VBox>(std::make_shared<MenuBar>(m1, m2)), 300, 200);
    frame();
    std::string log;
    const auto s = [&](const std::string& what, const std::function<void()>& action) {
        actions.clear();
        action();
        const auto* sel = dynamic_cast<MenuItem*>(g->getSelectedToggle());
        log += std::format("{} -> r1 {} r2 {} r3 {}, group {}, check {}, plain in {}, actions{}\n", what, r1->isSelected(), r2->isSelected(), r3->isSelected(), sel ? sel->getText() : "null",
                           chk->isSelected(), plain->getParentMenu() ? plain->getParentMenu()->getText() : "null", actions);
    };
    s("made", [] {});
    s("r1.fire()", [&] { r1->fire(); });
    s("r2.fire()", [&] { r2->fire(); });
    s("r2.fire() again", [&] { r2->fire(); });
    s("r3.fire(), no group", [&] { r3->fire(); });
    s("r3.fire() again", [&] { r3->fire(); });
    s("r1.setSelected(true)", [&] { r1->setSelected(true); });
    s("g.selectToggle(null)", [&] { g->selectToggle(nullptr); });
    s("chk.fire() twice", [&] { chk->fire(); chk->fire(); });
    s("chk.fire()", [&] { chk->fire(); });
    s("plain disabled, fire()", [&] { plain->setDisable(true); plain->fire(); });
    s("r2 disabled, fire()", [&] { r2->setDisable(true); r2->fire(); });
    s("m1 disabled, r1.fire(), chk.fire()", [&] { m1->setDisable(true); r1->fire(); chk->fire(); });
    s("m1 enabled, plain moved to m2", [&] { m1->setDisable(false); m2->getItems().add(plain); });
    s("m1 items has plain?", [&] { actions += m1->getItems().contains(plain) ? " true" : " false"; });
    s("r2 to another group, r2.fire()", [&] { r2->setDisable(false); r2->setToggleGroup(std::make_shared<ToggleGroup>()); r2->fire(); });
    EXPECT_EQ(log, R"(made -> r1 false r2 false r3 false, group null, check false, plain in m1, actions
r1.fire() -> r1 false r2 false r3 false, group null, check false, plain in m1, actions r1
r2.fire() -> r1 false r2 false r3 false, group null, check false, plain in m1, actions r2
r2.fire() again -> r1 false r2 false r3 false, group null, check false, plain in m1, actions r2
r3.fire(), no group -> r1 false r2 false r3 false, group null, check false, plain in m1, actions r3
r3.fire() again -> r1 false r2 false r3 false, group null, check false, plain in m1, actions r3
r1.setSelected(true) -> r1 true r2 false r3 false, group r1, check false, plain in m1, actions
g.selectToggle(null) -> r1 false r2 false r3 false, group null, check false, plain in m1, actions
chk.fire() twice -> r1 false r2 false r3 false, group null, check false, plain in m1, actions check check
chk.fire() -> r1 false r2 false r3 false, group null, check false, plain in m1, actions check
plain disabled, fire() -> r1 false r2 false r3 false, group null, check false, plain in m1, actions plain
r2 disabled, fire() -> r1 false r2 false r3 false, group null, check false, plain in m1, actions r2
m1 disabled, r1.fire(), chk.fire() -> r1 false r2 false r3 false, group null, check false, plain in m1, actions r1 check
m1 enabled, plain moved to m2 -> r1 false r2 false r3 false, group null, check false, plain in m2, actions
m1 items has plain? -> r1 false r2 false r3 false, group null, check false, plain in m2, actions false
r2 to another group, r2.fire() -> r1 false r2 false r3 false, group null, check false, plain in m2, actions r2
)");
}

// JavaFX 21, tools/javafx-probes/ScrollPaneValueLab-fx.txt: the values, ranges, viewport bounds and content size of a scroll pane
// through values out of range, ranges moved, content resized and fitting.
TEST_F(PublicSkins, ScrollPaneValuesLikeJavaFX)
{
    using namespace cnaui::scene::control;
    auto content = std::make_shared<cnaui::scene::layout::Region>();
    content->setPrefSize(400, 600);
    auto p = std::make_shared<ScrollPane>(content);
    p->setPrefSize(200, 150);
    p->setMaxSize(200, 150);
    show(std::make_shared<cnaui::scene::layout::VBox>(p), 300, 300);
    frame();
    std::string log;
    const auto j = [](double v) { return cnaui::detail::javaText(v); };
    const auto s = [&](const std::string& what, const std::function<void()>& action) {
        action();
        frame();
        const auto v = p->getViewportBounds();
        log += what + " -> h " + j(p->getHvalue()) + " in " + j(p->getHmin()) + ".." + j(p->getHmax()) + ", v " + j(p->getVvalue()) + " in " + j(p->getVmin()) + ".." + j(p->getVmax()) +
               ", viewport " + j(v.getMinX()) + "," + j(v.getMinY()) + " " + j(v.getWidth()) + "x" + j(v.getHeight()) + ", content " + j(content->getWidth()) + "x" + j(content->getHeight()) + "\n";
    };
    s("made", [] {});
    s("setVvalue(0.5)", [&] { p->setVvalue(0.5); });
    s("setVvalue(2)", [&] { p->setVvalue(2); });
    s("setVvalue(-1)", [&] { p->setVvalue(-1); });
    s("setHvalue(0.25), setVvalue(1)", [&] { p->setHvalue(0.25); p->setVvalue(1); });
    s("setVmax(10)", [&] { p->setVmax(10); });
    s("setVvalue(5)", [&] { p->setVvalue(5); });
    s("setVmin(8)", [&] { p->setVmin(8); });
    s("setVmin(20), above max", [&] { p->setVmin(20); });
    s("setVmin(0), setVmax(1), setVvalue(1)", [&] { p->setVmin(0); p->setVmax(1); p->setVvalue(1); });
    s("content 400x100", [&] { content->setPrefSize(400, 100); });
    s("content 400x600 again", [&] { content->setPrefSize(400, 600); });
    s("fitToWidth", [&] { p->setFitToWidth(true); });
    s("fitToHeight", [&] { p->setFitToHeight(true); });
    s("not fitting, content min 50x50 pref 100x100", [&] { p->setFitToWidth(false); p->setFitToHeight(false); content->setMinSize(50, 50); content->setPrefSize(100, 100); });
    s("fit both", [&] { p->setFitToWidth(true); p->setFitToHeight(true); });
    // The values, ranges and sizes are JavaFX's. The viewport bounds follow the values here at once; JavaFX moves them only when
    // the sizes or ranges change, and divides by the range without taking the least off (setVmin(8) gives -1864 there). After
    // fitting is switched off and on again JavaFX leaves the content 100x100; a pane that fits from the start gives it the
    // viewport's size, as here (ScrollPaneFitsContentLikeJavaFX).
    EXPECT_EQ(log, R"(made -> h 0.0 in 0.0..1.0, v 0.0 in 0.0..1.0, viewport 0.0,0.0 184.0x134.0, content 400.0x600.0
setVvalue(0.5) -> h 0.0 in 0.0..1.0, v 0.5 in 0.0..1.0, viewport 0.0,-233.0 184.0x134.0, content 400.0x600.0
setVvalue(2) -> h 0.0 in 0.0..1.0, v 1.0 in 0.0..1.0, viewport 0.0,-466.0 184.0x134.0, content 400.0x600.0
setVvalue(-1) -> h 0.0 in 0.0..1.0, v 0.0 in 0.0..1.0, viewport 0.0,0.0 184.0x134.0, content 400.0x600.0
setHvalue(0.25), setVvalue(1) -> h 0.25 in 0.0..1.0, v 1.0 in 0.0..1.0, viewport -54.0,-466.0 184.0x134.0, content 400.0x600.0
setVmax(10) -> h 0.25 in 0.0..1.0, v 1.0 in 0.0..10.0, viewport -54.0,-47.0 184.0x134.0, content 400.0x600.0
setVvalue(5) -> h 0.25 in 0.0..1.0, v 5.0 in 0.0..10.0, viewport -54.0,-233.0 184.0x134.0, content 400.0x600.0
setVmin(8) -> h 0.25 in 0.0..1.0, v 8.0 in 8.0..10.0, viewport -54.0,0.0 184.0x134.0, content 400.0x600.0
setVmin(20), above max -> h 0.25 in 0.0..1.0, v 20.0 in 20.0..10.0, viewport -54.0,0.0 184.0x134.0, content 400.0x600.0
setVmin(0), setVmax(1), setVvalue(1) -> h 0.25 in 0.0..1.0, v 1.0 in 0.0..1.0, viewport -54.0,-466.0 184.0x134.0, content 400.0x600.0
content 400x100 -> h 0.25 in 0.0..1.0, v 0.0 in 0.0..1.0, viewport -50.0,0.0 198.0x134.0, content 400.0x100.0
content 400x600 again -> h 0.25 in 0.0..1.0, v 0.0 in 0.0..1.0, viewport -54.0,0.0 184.0x134.0, content 400.0x600.0
fitToWidth -> h 0.0 in 0.0..1.0, v 0.0 in 0.0..1.0, viewport 0.0,0.0 184.0x148.0, content 184.0x600.0
fitToHeight -> h 0.0 in 0.0..1.0, v 0.0 in 0.0..1.0, viewport 0.0,0.0 198.0x148.0, content 198.0x148.0
not fitting, content min 50x50 pref 100x100 -> h 0.0 in 0.0..1.0, v 0.0 in 0.0..1.0, viewport 0.0,0.0 198.0x148.0, content 100.0x100.0
fit both -> h 0.0 in 0.0..1.0, v 0.0 in 0.0..1.0, viewport 0.0,0.0 198.0x148.0, content 198.0x148.0
)");
}

// JavaFX 21, tools/javafx-probes/ScrollFitLab-fx.txt: a scroll pane that fits its content gives it the viewport's size, within the
// content's least and greatest sizes.
TEST_F(PublicSkins, ScrollPaneFitsContentLikeJavaFX)
{
    using namespace cnaui::scene::control;
    using cnaui::scene::layout::Region;
    auto root = std::make_shared<cnaui::scene::layout::VBox>();
    std::vector<std::shared_ptr<Region>> contents;
    std::vector<std::shared_ptr<ScrollPane>> panes;
    const char* names[] = {"region pref 100x100", "region pref 100x100 max MAX", "region pref 100x100 max 150x120", "vbox pref 100x100", "region pref 400x600 max 300x500"};
    for (int i = 0; i < 5; ++i)
    {
        auto c = i == 3 ? std::make_shared<cnaui::scene::layout::VBox>() : std::make_shared<Region>();
        c->setPrefSize(i == 4 ? 400 : 100, i == 4 ? 600 : 100);
        if (i == 1)
            c->setMaxSize(Region::MAX_VALUE, Region::MAX_VALUE);
        if (i == 2)
            c->setMaxSize(150, 120);
        if (i == 4)
            c->setMaxSize(300, 500);
        auto p = std::make_shared<ScrollPane>(c);
        p->setPrefSize(200, 150);
        p->setMaxSize(200, 150);
        p->setFitToWidth(true);
        p->setFitToHeight(true);
        root->getChildren().add(p);
        contents.push_back(c);
        panes.push_back(p);
    }
    show(root, 300, 800);
    frame();
    std::string log;
    const auto j = [](double v) { return cnaui::detail::javaText(v); };
    for (std::size_t i = 0; i < 5; ++i)
        log += std::string(names[i]) + ", fit both -> content " + j(contents[i]->getWidth()) + "x" + j(contents[i]->getHeight()) + ", max " + j(contents[i]->maxWidth(-1)) + "x" +
               j(contents[i]->maxHeight(-1)) + ", viewport " + j(panes[i]->getViewportBounds().getWidth()) + "x" + j(panes[i]->getViewportBounds().getHeight()) + "\n";
    EXPECT_EQ(log, R"(region pref 100x100, fit both -> content 198.0x148.0, max 1.7976931348623157E308x1.7976931348623157E308, viewport 198.0x148.0
region pref 100x100 max MAX, fit both -> content 198.0x148.0, max 1.7976931348623157E308x1.7976931348623157E308, viewport 198.0x148.0
region pref 100x100 max 150x120, fit both -> content 150.0x120.0, max 150.0x120.0, viewport 198.0x148.0
vbox pref 100x100, fit both -> content 198.0x148.0, max 1.7976931348623157E308x1.7976931348623157E308, viewport 198.0x148.0
region pref 400x600 max 300x500, fit both -> content 198.0x148.0, max 300.0x500.0, viewport 198.0x148.0
)");
}

// JavaFX 21, tools/javafx-probes/TabEventsLab-fx.txt: the selection-changed and closed events of tabs, their tab pane and selected
// state as tabs are selected, added, removed and moved by code. Removing a tab by code does not close it.
TEST_F(PublicSkins, TabEventsLikeJavaFX)
{
    using namespace cnaui::scene::control;
    std::string events;
    const auto tab = [&](const std::string& name) {
        auto t = std::make_shared<Tab>(name, std::make_shared<cnaui::scene::layout::StackPane>());
        t->setOnSelectionChanged([&events, name, raw = t.get()](cnaui::event::Event&) { events += " sel(" + name + (raw->isSelected() ? "+" : "-") + ")"; });
        t->setOnClosed([&events, name](cnaui::event::Event&) { events += " closed(" + name + ")"; });
        t->setOnCloseRequest([&events, name](cnaui::event::Event&) { events += " request(" + name + ")"; });
        return t;
    };
    auto a = tab("a"), b = tab("b"), c = tab("c");
    auto p = std::make_shared<TabPane>();
    show(std::make_shared<cnaui::scene::layout::VBox>(p), 300, 200);
    frame();
    std::string log;
    const auto s = [&](const std::string& what, const std::function<void()>& action) {
        events.clear();
        action();
        frame();
        std::string state;
        for (const auto& t : {a, b, c})
            state += " " + t->getText() + (t->isSelected() ? "*" : "") + (t->getTabPane() == nullptr ? "/out" : "");
        log += what + " ->" + state + ", events" + events + "\n";
    };
    s("add a, b, c", [&] { p->getTabs().addAll(a, b, c); });
    s("select(c)", [&] { p->getSelectionModel()->select(c); });
    s("remove c (selected)", [&] { p->getTabs().remove(c); });
    s("add c back", [&] { p->getTabs().add(c); });
    s("select(0), remove a", [&] { p->getSelectionModel()->select(0); p->getTabs().remove(a); });
    s("move b to the end", [&] { p->getTabs().remove(b); p->getTabs().add(b); });
    s("setAll(a)", [&] { p->getTabs().setAll(std::vector<std::shared_ptr<Tab>>{a}); });
    s("clear()", [&] { p->getTabs().clear(); });
    s("add a, b", [&] { p->getTabs().addAll(a, b); });
    s("clearSelection()", [&] { p->getSelectionModel()->clearSelection(); });
    s("clearSelection(), select(b)", [&] { p->getSelectionModel()->clearSelection(); p->getSelectionModel()->select(b); });
    // As in JavaFX but for the last two lines (differences.md): there clearSelection() empties the selection model but leaves a
    // selected without telling ("a* b c/out, events"), and select(b) then makes two tabs selected ("a* b* c/out, events sel(b+)").
    EXPECT_EQ(log, R"(add a, b, c -> a* b c, events sel(a+)
select(c) -> a b c*, events sel(a-) sel(c+)
remove c (selected) -> a b* c/out, events sel(c-) sel(b+)
add c back -> a b* c, events
select(0), remove a -> a/out b* c, events sel(b-) sel(a+) sel(a-) sel(b+)
move b to the end -> a/out b c*, events sel(b-) sel(c+)
setAll(a) -> a* b/out c/out, events sel(c-) sel(a+)
clear() -> a/out b/out c/out, events sel(a-)
add a, b -> a* b c/out, events sel(a+)
clearSelection() -> a b c/out, events sel(a-)
clearSelection(), select(b) -> a b* c/out, events sel(b+)
)");
}

// JavaFX 21, tools/javafx-probes/ToggleGroupLab-fx.txt: the selected toggle of a group and the selected state of its buttons through
// fire(), setSelected, selectToggle with an outsider, and buttons leaving and joining the group.
TEST_F(PublicSkins, ToggleGroupStepByStepLikeJavaFX)
{
    using namespace cnaui::scene::control;
    auto g = std::make_shared<ToggleGroup>();
    std::string events;
    const auto name = [](Toggle* t) { return t ? dynamic_cast<Labeled&>(*t).getText() : std::string("null"); };
    auto watch = g->selectedToggleProperty().subscribe([&](Toggle* const& a, Toggle* const& b) { events += " " + name(a) + "->" + name(b); });
    auto t1 = std::make_shared<ToggleButton>("t1"), t2 = std::make_shared<ToggleButton>("t2");
    auto r1 = std::make_shared<RadioButton>("r1"), r2 = std::make_shared<RadioButton>("r2");
    for (Toggle* t : std::initializer_list<Toggle*>{t1.get(), t2.get(), r1.get(), r2.get()})
        t->setToggleGroup(g);
    show(std::make_shared<cnaui::scene::layout::VBox>(t1, t2, r1, r2), 300, 200);
    frame();
    std::string log;
    const auto s = [&](const std::string& what, const std::function<void()>& action) {
        events.clear();
        action();
        std::string toggles;
        for (Toggle* t : g->getToggles())
            toggles += (toggles.empty() ? "" : ", ") + name(t);
        log += std::format("{} -> group {}, t1 {} t2 {} r1 {} r2 {}, toggles [{}], events{}\n", what, name(g->getSelectedToggle()), t1->isSelected(), t2->isSelected(), r1->isSelected(),
                           r2->isSelected(), toggles, events);
    };
    s("made", [] {});
    s("t1.fire()", [&] { t1->fire(); });
    s("t1.fire() again", [&] { t1->fire(); });
    s("r1.fire()", [&] { r1->fire(); });
    s("r1.fire() again", [&] { r1->fire(); });
    s("t2.setSelected(true)", [&] { t2->setSelected(true); });
    s("t2.setSelected(false)", [&] { t2->setSelected(false); });
    s("r2.setSelected(true), r1.setSelected(true)", [&] { r2->setSelected(true); r1->setSelected(true); });
    auto outsider = std::make_shared<ToggleButton>("out");
    s("selectToggle(outsider)", [&] { g->selectToggle(outsider.get()); });
    s("outsider selected?", [&] { events += std::format(" {} {}", outsider->isSelected(), outsider->getToggleGroup() == g); });
    s("r1.setToggleGroup(null)", [&] { r1->setToggleGroup(nullptr); });
    s("r2.fire(), remove r2 from the toggles", [&] { r2->fire(); g->getToggles().remove(static_cast<Toggle*>(r2.get())); });
    s("r2 group?", [&] { events += std::string(" ") + (r2->getToggleGroup() ? "g" : "null") + " " + (r2->isSelected() ? "true" : "false"); });
    s("add r1 to the toggles, selected", [&] { r1->setSelected(true); g->getToggles().add(r1.get()); });
    s("t1 to another group", [&] { t1->setSelected(true); t1->setToggleGroup(std::make_shared<ToggleGroup>()); });
    s("selectToggle(null)", [&] { g->selectToggle(nullptr); });
    EXPECT_EQ(log, R"(made -> group null, t1 false t2 false r1 false r2 false, toggles [t1, t2, r1, r2], events
t1.fire() -> group t1, t1 true t2 false r1 false r2 false, toggles [t1, t2, r1, r2], events null->t1
t1.fire() again -> group null, t1 false t2 false r1 false r2 false, toggles [t1, t2, r1, r2], events t1->null
r1.fire() -> group r1, t1 false t2 false r1 true r2 false, toggles [t1, t2, r1, r2], events null->r1
r1.fire() again -> group r1, t1 false t2 false r1 true r2 false, toggles [t1, t2, r1, r2], events
t2.setSelected(true) -> group t2, t1 false t2 true r1 false r2 false, toggles [t1, t2, r1, r2], events r1->t2
t2.setSelected(false) -> group null, t1 false t2 false r1 false r2 false, toggles [t1, t2, r1, r2], events t2->null
r2.setSelected(true), r1.setSelected(true) -> group r1, t1 false t2 false r1 true r2 false, toggles [t1, t2, r1, r2], events null->r2 r2->r1
selectToggle(outsider) -> group r1, t1 false t2 false r1 true r2 false, toggles [t1, t2, r1, r2], events
outsider selected? -> group r1, t1 false t2 false r1 true r2 false, toggles [t1, t2, r1, r2], events false false
r1.setToggleGroup(null) -> group null, t1 false t2 false r1 true r2 false, toggles [t1, t2, r2], events r1->null
r2.fire(), remove r2 from the toggles -> group null, t1 false t2 false r1 true r2 false, toggles [t1, t2], events null->r2 r2->null
r2 group? -> group null, t1 false t2 false r1 true r2 false, toggles [t1, t2], events null false
add r1 to the toggles, selected -> group r1, t1 false t2 false r1 true r2 false, toggles [t1, t2, r1], events null->r1
t1 to another group -> group null, t1 true t2 false r1 false r2 false, toggles [t2, r1], events r1->t1 t1->null
selectToggle(null) -> group null, t1 true t2 false r1 false r2 false, toggles [t2, r1], events
)");
}

// JavaFX 21, tools/javafx-probes/DisabledLab-fx.txt: disable and disabled of nodes as parents are disabled and nodes move under
// disabled parents, the :disabled pseudo-class, and the focus, which leaves a node that is disabled or leaves the scene by the next
// pulse (the probe lets pulses pass between the steps).
TEST_F(PublicSkins, DisabledNodesLikeJavaFX)
{
    using namespace cnaui::scene::control;
    using cnaui::scene::layout::VBox;
    auto b1 = std::make_shared<Button>("b1"), b2 = std::make_shared<Button>("b2");
    auto f = std::make_shared<TextField>("f");
    auto inner = std::make_shared<VBox>(b1, b2);
    auto outer = std::make_shared<VBox>(inner, f);
    auto other = std::make_shared<VBox>();
    show(std::make_shared<VBox>(outer, other), 300, 300);
    frame();
    const auto st = [](const cnaui::scene::Node& n, const std::string& name) {
        const auto states = n.getPseudoClassStates();
        const bool pseudo = std::ranges::find(states, cnaui::css::PseudoClass::getPseudoClass("disabled")) != states.end();
        return name + "(" + (n.isDisable() ? "D" : "-") + (n.isDisabled() ? "d" : "-") + (pseudo ? ":" : "-") + ")";
    };
    std::string log;
    const auto s = [&](const std::string& what, const std::function<void()>& action) {
        action();
        frame();
        const auto* fo = other->getScene()->getFocusOwner(); // b1 leaves the scene in the last step
        const std::string focus = fo == b1.get() ? "b1" : fo == b2.get() ? "b2" : fo == f.get() ? "f" : fo == nullptr ? "null" : "other";
        log += what + " -> " + st(*outer, "outer") + " " + st(*inner, "inner") + " " + st(*b1, "b1") + " " + st(*b2, "b2") + " " + st(*f, "f") + " " + st(*other, "other") + ", focus " +
               focus + ", b1 focused " + (b1->isFocused() ? "true" : "false") + "\n";
    };
    s("made, b1 focused", [&] { b1->requestFocus(); });
    s("inner disabled", [&] { inner->setDisable(true); });
    s("b1.requestFocus() while disabled", [&] { b1->requestFocus(); });
    s("inner enabled, b1 focused, b1 disabled", [&] { inner->setDisable(false); b1->requestFocus(); b1->setDisable(true); });
    s("b1 enabled", [&] { b1->setDisable(false); });
    s("other disabled, b2 moved there", [&] { other->setDisable(true); other->getChildren().add(b2); });
    s("b2 moved back to inner", [&] { inner->getChildren().add(b2); });
    s("outer disabled, f focused before", [&] { f->requestFocus(); outer->setDisable(true); });
    s("b1 disabled too, outer enabled", [&] { b1->setDisable(true); outer->setDisable(false); });
    s("b1 enabled, b1 removed from inner", [&] { b1->setDisable(false); outer->setDisable(true); inner->getChildren().remove(b1); });
    EXPECT_EQ(log, R"(made, b1 focused -> outer(---) inner(---) b1(---) b2(---) f(---) other(---), focus b1, b1 focused true
inner disabled -> outer(---) inner(Dd:) b1(-d:) b2(-d:) f(---) other(---), focus f, b1 focused false
b1.requestFocus() while disabled -> outer(---) inner(Dd:) b1(-d:) b2(-d:) f(---) other(---), focus f, b1 focused false
inner enabled, b1 focused, b1 disabled -> outer(---) inner(---) b1(Dd:) b2(---) f(---) other(---), focus b2, b1 focused false
b1 enabled -> outer(---) inner(---) b1(---) b2(---) f(---) other(---), focus b2, b1 focused false
other disabled, b2 moved there -> outer(---) inner(---) b1(---) b2(-d:) f(---) other(Dd:), focus b1, b1 focused true
b2 moved back to inner -> outer(---) inner(---) b1(---) b2(---) f(---) other(Dd:), focus b1, b1 focused true
outer disabled, f focused before -> outer(Dd:) inner(-d:) b1(-d:) b2(-d:) f(-d:) other(Dd:), focus null, b1 focused false
b1 disabled too, outer enabled -> outer(---) inner(---) b1(Dd:) b2(---) f(---) other(Dd:), focus b2, b1 focused false
b1 enabled, b1 removed from inner -> outer(Dd:) inner(-d:) b1(---) b2(-d:) f(-d:) other(Dd:), focus null, b1 focused false
)");
}

// JavaFX 21, tools/javafx-probes/KeysOfControlsLab-fx.txt: what keys do to a slider, a spinner, radio buttons of a group, a toggle
// button, a pagination and a scroll pane that have the focus.
TEST_F(PublicSkins, KeysOfControlsLikeJavaFX)
{
    using namespace cnaui::scene::control;
    using cnaui::scene::input::KeyCode;
    auto slider = std::make_shared<Slider>(0, 100, 50);
    auto spinner = std::make_shared<Spinner<int>>(0, 10, 5);
    auto group = std::make_shared<ToggleGroup>();
    auto r1 = std::make_shared<RadioButton>("r1"), r2 = std::make_shared<RadioButton>("r2"), r3 = std::make_shared<RadioButton>("r3");
    for (const auto& r : {r1, r2, r3})
        r->setToggleGroup(group);
    r1->setSelected(true);
    auto toggle = std::make_shared<ToggleButton>("toggle");
    auto pages = std::make_shared<Pagination>(5, 0);
    pages->setPrefHeight(80);
    auto big = std::make_shared<cnaui::scene::layout::Region>();
    big->setPrefSize(600, 600);
    auto scroll = std::make_shared<ScrollPane>(big);
    scroll->setPrefSize(200, 100);
    auto root = std::make_shared<cnaui::scene::layout::VBox>(4);
    root->getChildren().addAll(slider, spinner, r1, r2, r3, toggle, pages, scroll);
    show(root, 320, 520);
    frame();
    std::string log;
    const auto focusName = [&]() -> std::string {
        const auto* f = root->getScene()->getFocusOwner();
        if (f == nullptr)
            return "null";
        if (const auto* l = dynamic_cast<const Labeled*>(f))
            return l->getText();
        return std::string(f->getTypeSelector());
    };
    const auto focus = [&](cnaui::scene::Node& n, const std::string& name) {
        n.requestFocus();
        frame();
        log += "== " + name + "\n";
    };
    const auto key = [&](const std::string& label, const std::function<std::string()>& state, KeyCode code) {
        type(code);
        frame();
        log += label + " -> " + state() + " [focus " + focusName() + "]\n";
    };
    const auto s = [&] { return "value " + cnaui::detail::javaText(slider->getValue()); };
    focus(*slider, "slider");
    key("RIGHT", s, KeyCode::RIGHT);
    key("RIGHT", s, KeyCode::RIGHT);
    key("LEFT", s, KeyCode::LEFT);
    key("UP", s, KeyCode::UP);
    key("DOWN", s, KeyCode::DOWN);
    key("HOME", s, KeyCode::HOME);
    key("END", s, KeyCode::END);
    key("PAGE_DOWN", s, KeyCode::PAGE_DOWN);
    const auto sp = [&] { return std::format("value {}, editor {}", spinner->getValue(), spinner->getEditor()->getText()); };
    focus(*spinner, "spinner");
    key("UP", sp, KeyCode::UP);
    key("DOWN", sp, KeyCode::DOWN);
    key("DOWN", sp, KeyCode::DOWN);
    key("RIGHT", sp, KeyCode::RIGHT);
    key("PAGE_UP", sp, KeyCode::PAGE_UP);
    const auto rs = [&] { return "selected " + dynamic_cast<Labeled&>(*group->getSelectedToggle()).getText() + ", focus " + focusName(); };
    focus(*r1, "radio buttons");
    key("DOWN", rs, KeyCode::DOWN);
    key("DOWN", rs, KeyCode::DOWN);
    key("DOWN", rs, KeyCode::DOWN);
    key("UP", rs, KeyCode::UP);
    key("RIGHT", rs, KeyCode::RIGHT);
    key("SPACE", rs, KeyCode::SPACE);
    const auto ts = [&] { return std::string("selected ") + (toggle->isSelected() ? "true" : "false"); };
    focus(*toggle, "toggle button");
    key("SPACE", ts, KeyCode::SPACE);
    key("ENTER", ts, KeyCode::ENTER);
    key("SPACE", ts, KeyCode::SPACE);
    const auto ps = [&] { return std::format("page {}", pages->getCurrentPageIndex()); };
    focus(*pages, "pagination");
    key("RIGHT", ps, KeyCode::RIGHT);
    key("RIGHT", ps, KeyCode::RIGHT);
    key("LEFT", ps, KeyCode::LEFT);
    key("END", ps, KeyCode::END);
    key("HOME", ps, KeyCode::HOME);
    const auto ss = [&] { return std::format("h {:.3f} v {:.3f}", scroll->getHvalue(), scroll->getVvalue()); };
    focus(*scroll, "scroll pane");
    key("DOWN", ss, KeyCode::DOWN);
    key("DOWN", ss, KeyCode::DOWN);
    key("RIGHT", ss, KeyCode::RIGHT);
    key("PAGE_DOWN", ss, KeyCode::PAGE_DOWN);
    key("END", ss, KeyCode::END);
    key("HOME", ss, KeyCode::HOME);
    key("SPACE", ss, KeyCode::SPACE);
    // As in JavaFX but for two differences that differences.md records: the text field of a spinner has the focus itself (JavaFX
    // names the spinner as the focus owner), and Page Down and the space bar move a scroll pane like a click on the track (JavaFX:
    // v 0.042 and 0.014, no further than an arrow key).
    EXPECT_EQ(log, R"(== slider
RIGHT -> value 60.0 [focus Slider]
RIGHT -> value 70.0 [focus Slider]
LEFT -> value 60.0 [focus Slider]
UP -> value 60.0 [focus Slider]
DOWN -> value 60.0 [focus TextField]
HOME -> value 60.0 [focus TextField]
END -> value 60.0 [focus TextField]
PAGE_DOWN -> value 60.0 [focus TextField]
== spinner
UP -> value 6, editor 6 [focus TextField]
DOWN -> value 5, editor 5 [focus TextField]
DOWN -> value 4, editor 4 [focus TextField]
RIGHT -> value 4, editor 4 [focus TextField]
PAGE_UP -> value 4, editor 4 [focus TextField]
== radio buttons
DOWN -> selected r2, focus r2 [focus r2]
DOWN -> selected r3, focus r3 [focus r3]
DOWN -> selected r1, focus r1 [focus r1]
UP -> selected r3, focus r3 [focus r3]
RIGHT -> selected r1, focus r1 [focus r1]
SPACE -> selected r1, focus r1 [focus r1]
== toggle button
SPACE -> selected true [focus toggle]
ENTER -> selected false [focus toggle]
SPACE -> selected true [focus toggle]
== pagination
RIGHT -> page 1 [focus Pagination]
RIGHT -> page 2 [focus Pagination]
LEFT -> page 1 [focus Pagination]
END -> page 1 [focus Pagination]
HOME -> page 1 [focus Pagination]
== scroll pane
DOWN -> h 0.000 v 0.014 [focus ScrollPane]
DOWN -> h 0.000 v 0.028 [focus ScrollPane]
RIGHT -> h 0.051 v 0.028 [focus ScrollPane]
PAGE_DOWN -> h 0.051 v 0.154 [focus ScrollPane]
END -> h 1.000 v 1.000 [focus ScrollPane]
HOME -> h 0.000 v 0.000 [focus ScrollPane]
SPACE -> h 0.000 v 0.126 [focus ScrollPane]
)");
}

// JavaFX 21, tools/javafx-probes/TextLayoutLab-fx.txt: layout bounds and baseline offset of text nodes with wrapping widths, line
// spacing, alignment, bounds types, tabs, newlines and empty text, in the default font.
TEST_F(PublicSkins, TextLayoutLikeJavaFX)
{
    using namespace cnaui::scene::text;
    auto root = std::make_shared<cnaui::scene::layout::Pane>();
    show(root, 400, 300);
    std::string log;
    const auto m = [&](const std::string& what, const std::string& content, const std::function<void(Text&)>& setup) {
        auto t = std::make_shared<Text>(content);
        setup(*t);
        root->getChildren().setAll(std::vector<cnaui::scene::NodePtr>{t});
        frame();
        const auto b = t->getLayoutBounds();
        const auto f = [](double v) { return std::format("{:.2f}", std::floor(v * 100 + 0.5) / 100 + 0.0); }; // %.2f of Java
        log += what + " -> x " + f(b.getMinX()) + " y " + f(b.getMinY()) + " w " + f(b.getWidth()) + " h " + f(b.getHeight()) + ", baseline " + f(t->getBaselineOffset()) + "\n";
    };
    m("plain 'a b c'", "a b c", [](Text&) {});
    m("empty", "", [](Text&) {});
    m("'abc' and a newline", "abc\n", [](Text&) {});
    m("two lines", "abc\ndefgh", [](Text&) {});
    m("two lines, lineSpacing 5", "abc\ndefgh", [](Text& t) { t.setLineSpacing(5); });
    m("long, wrappingWidth 60", "the quick brown fox jumps", [](Text& t) { t.setWrappingWidth(60); });
    m("long, wrappingWidth 60, CENTER", "the quick brown fox jumps", [](Text& t) { t.setWrappingWidth(60); t.setTextAlignment(TextAlignment::CENTER); });
    m("short, wrappingWidth 200, RIGHT", "abc", [](Text& t) { t.setWrappingWidth(200); t.setTextAlignment(TextAlignment::RIGHT); });
    m("one long word, wrappingWidth 30", "abcdefghijkl", [](Text& t) { t.setWrappingWidth(30); });
    m("'ace' VISUAL", "ace", [](Text& t) { t.setBoundsType(TextBoundsType::VISUAL); });
    m("'Ag' VISUAL", "Ag", [](Text& t) { t.setBoundsType(TextBoundsType::VISUAL); });
    m("'Ag' LOGICAL_VERTICAL_CENTER", "Ag", [](Text& t) { t.setBoundsType(TextBoundsType::LOGICAL_VERTICAL_CENTER); });
    m("'a\\tb' tab 8", "a\tb", [](Text&) {});
    m("'a\\tb' tab 2", "a\tb", [](Text& t) { t.setTabSize(2); });
    m("'  x  ' spaces", "  x  ", [](Text&) {});
    m("'  x  ' spaces, wrappingWidth 100", "  x  ", [](Text& t) { t.setWrappingWidth(100); });
    // As in JavaFX but for LOGICAL_VERTICAL_CENTER, which CNAUI lays out as LOGICAL; JavaFX gives "y -13.00 w 17.15 h 16.00, baseline
    // 13.00" there, from whole-pixel font metrics of its own (differences.md, VerticalCenterLab).
    EXPECT_EQ(log, R"(plain 'a b c' -> x 0.00 y -12.07 w 31.63 h 15.13, baseline 12.07
empty -> x 0.00 y -12.07 w 0.00 h 15.13, baseline 12.07
'abc' and a newline -> x 0.00 y -12.07 w 23.37 h 30.27, baseline 12.07
two lines -> x 0.00 y -12.07 w 37.32 h 30.27, baseline 12.07
two lines, lineSpacing 5 -> x 0.00 y -12.07 w 37.32 h 35.27, baseline 12.07
long, wrappingWidth 60 -> x 0.00 y -12.07 w 60.00 h 75.66, baseline 12.07
long, wrappingWidth 60, CENTER -> x 0.00 y -12.07 w 60.00 h 75.66, baseline 12.07
short, wrappingWidth 200, RIGHT -> x 0.00 y -12.07 w 200.00 h 15.13, baseline 12.07
one long word, wrappingWidth 30 -> x 0.00 y -12.07 w 30.00 h 45.40, baseline 12.07
'ace' VISUAL -> x 0.78 y -7.28 w 21.64 h 7.46, baseline 12.07
'Ag' VISUAL -> x 0.10 y -9.48 w 15.86 h 12.18, baseline 12.07
'Ag' LOGICAL_VERTICAL_CENTER -> x 0.00 y -12.07 w 17.15 h 15.13, baseline 12.07
'a\tb' tab 8 -> x 0.00 y -12.07 w 41.31 h 15.13, baseline 12.07
'a\tb' tab 2 -> x 0.00 y -12.07 w 16.52 h 15.13, baseline 12.07
'  x  ' spaces -> x 0.00 y -12.07 w 24.22 h 15.13, baseline 12.07
'  x  ' spaces, wrappingWidth 100 -> x 0.00 y -12.07 w 100.00 h 15.13, baseline 12.07
)");
}
