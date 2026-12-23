// SPDX-License-Identifier: MIT
#include <gtest/gtest.h>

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
#include "CNAUI/scene/control/SplitMenuButton.hpp"
#include "CNAUI/scene/control/SplitPane.hpp"
#include "CNAUI/scene/control/TabPane.hpp"
#include "CNAUI/scene/control/TextArea.hpp"
#include "CNAUI/scene/control/ToggleButton.hpp"
#include "CNAUI/scene/control/ToolBar.hpp"

// Not a test: prints the default sizes of the controls in the format of ~/deps/cnaui-javafx-probes/ProbeSizes.java, to
// compare the two side by side. Run it with --gtest_also_run_disabled_tests --gtest_filter=*PrintDefaultSizes.
namespace
{
    using Measured = std::vector<std::pair<std::string, std::shared_ptr<cnaui::scene::control::Control>>>;
    /// The controls whose sizes ~/deps/cnaui-javafx-probes/ProbeSizes.java measures in JavaFX, with the same names.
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
    // What ProbeSizes.java prints with JavaFX 21 and the font DejaVu Sans 13, which is that of the tests.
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
ChoiceBox                          pref   72.00 x   24.00  min   48.10 x   24.00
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
        {"RadioButton", {60.82, 17.6, 36.4, 17.6}},
        {"TextArea", {546.2, 174.6, 53.42, 32.27}},
        {"Spinner", {170.25, 24.0, 46.0, 24.0}},
        {"ComboBox items", {85.0, 24.0, 50.0, 24.0}},
        {"ChoiceBox", {73.4, 24.0, 55.4, 24.0}},
        {"DatePicker", {198.0, 24.0, 50.0, 24.0}},
        {"ColorPicker", {140.0, 24.0, 50.0, 24.0}},
        {"ProgressIndicator indeterminate", {52.73, 52.5, 0.0, 0.0}},
        {"TableView", {247.21, 400.0, 34.0, 34.0}},
        {"MenuBar", {59.0, 27.0, 27.0, 27.0}},
        {"Pagination", {166.0, 46.0, 166.0, 46.0}},
        {"ScrollPane", {51.77, 18.0, 44.0, 44.0}}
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
    EXPECT_GE(exact, 27);
}

#include <set>

#include "CNAUI/scene/control/TreeTableView.hpp"

// Not a test: prints the style classes of the parts of every control in the format of
// ~/deps/cnaui-javafx-probes/StructureLab.java, to compare the two. Run it with --gtest_also_run_disabled_tests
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
// JavaFX 21 with ~/deps/cnaui-javafx-probes/StructureLab.java.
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
