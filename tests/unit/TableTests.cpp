// SPDX-License-Identifier: MIT
// The expected results were observed in JavaFX 21.
#include "UiFixture.hpp"

#include <array>
#include <format>

#include "CNAUI/beans/property/SimpleObjectProperty.hpp"
#include "CNAUI/collections/transformation/FilteredList.hpp"
#include "CNAUI/scene/control/ChoiceBox.hpp"
#include "CNAUI/scene/control/ComboBox.hpp"
#include "CNAUI/scene/control/ListView.hpp"
#include "CNAUI/scene/control/TableView.hpp"
#include "CNAUI/scene/control/TreeTableView.hpp"
#include "CNAUI/scene/control/cell/MapValueFactory.hpp"
#include "CNAUI/scene/control/cell/ComboBoxTableCell.hpp"
#include "CNAUI/scene/control/cell/TextFieldTableCell.hpp"
#include "CNAUI/collections/ObservableMap.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;
using cnaui::beans::property::Property;
using cnaui::collections::FXCollections;
using cnaui::collections::transformation::SortedList;

struct Person
{
    Person(std::string n, int a) : name(this, "name", std::move(n)), age(this, "age", a) {}
    Property<std::string> name;
    Property<int> age;
};
using PersonPtr = std::shared_ptr<Person>;
using Table = TableView<PersonPtr>;
using Names = TableColumn<PersonPtr, std::string>;
using Ages = TableColumn<PersonPtr, int>;

class Tables : public cnaui::test::UiTest
{
protected:
    static PersonPtr person(const std::string& name, int age) { return std::make_shared<Person>(name, age); }
    void SetUp() override
    {
        table = std::make_shared<Table>(FXCollections::observableArrayList<PersonPtr>(person("c", 30), person("a", 5), person("b", 20)));
        name = std::make_shared<Names>("Name");
        name->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->name; });
        age = std::make_shared<Ages>("Age");
        age->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->age; });
        upper = std::make_shared<Names>("Text");
        upper->setCellValueFactory([](auto& data) { return data.getValue()->name.get() + std::to_string(data.getValue()->age.get()); });
        table->getColumns().addAll(name, age, upper);
        table->setMinHeight(200);
        table->setMaxHeight(200);
        show(std::make_shared<VBox>(table));
        table->requestFocus();
        frame();
    }
    std::string order() const
    {
        std::string result;
        for (const auto& each : table->getItems())
            result += each->name.get();
        return result;
    }
    std::string cells() const
    {
        std::string result;
        for (const auto& cell : table->getSelectionModel()->getSelectedCells())
            result += std::to_string(cell.getRow()) + "," + std::to_string(cell.getColumn()) + " ";
        return result;
    }
    /// The text in the visible cell.
    std::shared_ptr<CellBase> cell(int row, int column) const
    {
        for (const auto& node : table->lookupAll(".table-row-cell"))
            if (const auto found = std::dynamic_pointer_cast<CellBase>(node); found && found->isVisible() && found->getIndex() == row && node->getScene() != nullptr)
                return std::dynamic_pointer_cast<CellBase>(found->getChildrenUnmodifiable().get(column));
        return nullptr;
    }
    Point2D header(int column, double part = 0.5) const
    {
        double x = 1;
        for (int i = 0; i < column; ++i)
            x += table->getVisibleLeafColumn(i)->getWidth();
        const auto at = table->localToScreen(table->getLayoutBounds());
        return {at.getMinX() + x + table->getVisibleLeafColumn(column)->getWidth() * part, at.getMinY() + 12};
    }
    std::shared_ptr<Table> table;
    std::shared_ptr<Names> name, upper;
    std::shared_ptr<Ages> age;
};

TEST_F(Tables, PrefWidthOfTheColumnsLikeJavaFX)
{
    // JavaFX 21 (tools/javafx-probes/TablePrefWidthLab): a table wants the preferred widths of its visible columns
    // and its insets, but at least 247.21 (400 times the golden ratio), whatever the rows make of the columns.
    const auto makeTable = [](int count, double width, int hidden = -1) {
        auto t = std::make_shared<TableView<std::string>>();
        for (int i = 0; i < count; ++i)
        {
            auto column = std::make_shared<TableColumn<std::string, std::string>>("c" + std::to_string(i));
            column->setPrefWidth(width);
            column->setVisible(i != hidden);
            t->getColumns().add(column);
        }
        return t;
    };
    auto four = makeTable(4, 80), five = makeTable(5, 80), three = makeTable(3, 80), wide = makeTable(2, 150), small = makeTable(6, 40), hiding = makeTable(5, 80, 0);
    auto tree = std::make_shared<TreeTableView<std::string>>();
    for (int i = 0; i < 5; ++i)
        tree->getColumns().add(std::make_shared<TreeTableColumn<std::string, std::string>>("t" + std::to_string(i)));
    show(std::make_shared<VBox>(four, five, three, wide, small, hiding, tree), 1000, 1000);
    EXPECT_NEAR(four->prefWidth(-1), 322, 0.01);
    EXPECT_NEAR(five->prefWidth(-1), 402, 0.01);
    EXPECT_NEAR(three->prefWidth(-1), 247.21, 0.01);
    EXPECT_NEAR(wide->prefWidth(-1), 302, 0.01);
    EXPECT_NEAR(small->prefWidth(-1), 247.21, 0.01);
    EXPECT_NEAR(hiding->prefWidth(-1), 322, 0.01);
    EXPECT_NEAR(tree->prefWidth(-1), 402, 0.01);
}

TEST_F(Tables, CellsFollowTheItems)
{
    EXPECT_EQ(cell(0, 0)->getText(), "c");
    EXPECT_EQ(cell(1, 1)->getText(), "5");
    EXPECT_EQ(cell(2, 2)->getText(), "b20");
    EXPECT_NEAR(cell(0, 0)->getHeight(), 24, 2);
    table->getItems().get(1)->age.set(6);
    frame();
    EXPECT_EQ(cell(1, 1)->getText(), "6");
    table->getItems().add(person("d", 1));
    frame();
    EXPECT_EQ(cell(3, 0)->getText(), "d");
    EXPECT_EQ(age->getCellData(0), 30);
    // Widths come from the content while no other was set.
    EXPECT_LT(name->getWidth(), 80);
    age->setPrefWidth(120);
    frame();
    EXPECT_EQ(age->getWidth(), 120);
    EXPECT_EQ(cell(0, 1)->getWidth(), 120);
    age->setStyle("-fx-alignment: center-right;");
    frame();
    EXPECT_EQ(cell(0, 1)->getStyle(), "-fx-alignment: center-right;");
    age->setVisible(false);
    frame();
    EXPECT_EQ(cell(0, 1)->getText(), "c30");
    EXPECT_EQ(table->getVisibleLeafIndex(upper), 1);
}

TEST_F(Tables, Sorting)
{
    table->getSelectionModel()->select(0);
    int sorts = 0;
    table->setOnSort([&](auto&) { ++sorts; });
    table->getSortOrder().add(name);
    EXPECT_EQ(order(), "abc");
    EXPECT_EQ(table->getSelectionModel()->getSelectedIndex(), 2); // it moves with its item
    name->setSortType(Names::SortType::DESCENDING);
    EXPECT_EQ(order(), "cba");
    table->getSortOrder().clear();
    EXPECT_EQ(order(), "cba");
    EXPECT_EQ(sorts, 3);
    click(header(1));
    EXPECT_EQ(order(), "abc"); // 5 20 30
    EXPECT_EQ(table->getSortOrder().size(), 1);
    click(header(1));
    EXPECT_EQ(age->getSortType(), Ages::SortType::DESCENDING);
    EXPECT_EQ(order(), "cba");
    click(header(1));
    EXPECT_TRUE(table->getSortOrder().isEmpty());
    click(header(1));
    click(header(0), MouseButton::PRIMARY, {.shift = true});
    EXPECT_EQ(table->getSortOrder().size(), 2);
    table->setItems(FXCollections::observableArrayList<PersonPtr>(person("z", 1), person("y", 2)));
    EXPECT_TRUE(table->getSortOrder().isEmpty());
    EXPECT_EQ(order(), "zy");
    // A sorted list follows the table and the table follows the list.
    auto source = FXCollections::observableArrayList<PersonPtr>(person("q", 1), person("p", 2));
    auto sorted = std::make_shared<SortedList<PersonPtr>>(source);
    sorted->comparatorProperty().bind(table->comparatorProperty());
    table->setItems(sorted);
    table->getSelectionModel()->select(0);
    name->setSortType(Names::SortType::ASCENDING);
    table->getSortOrder().setAll(name);
    EXPECT_EQ(order(), "pq");
    EXPECT_EQ(table->getSelectionModel()->getSelectedIndex(), 1);
    source->add(person("a", 0));
    EXPECT_EQ(order(), "apq");
    EXPECT_EQ(table->getSelectionModel()->getSelectedIndex(), 2);
}

TEST_F(Tables, CellSelection)
{
    const auto model = table->getSelectionModel();
    table->getItems().add(person("d", 1));
    model->select(1);
    EXPECT_EQ(cells(), "1,-1 ");
    model->setSelectionMode(SelectionMode::MULTIPLE);
    model->setCellSelectionEnabled(true);
    EXPECT_EQ(cells(), "");
    model->select(1);
    EXPECT_EQ(cells(), "1,0 1,1 1,2 ");
    model->clearAndSelect(1, age);
    EXPECT_TRUE(model->isSelected(1, age));
    EXPECT_FALSE(model->isSelected(1, name));
    EXPECT_TRUE(model->isSelected(1));
    type(KeyCode::DOWN);
    EXPECT_EQ(cells(), "2,1 ");
    type(KeyCode::RIGHT, {.shift = true});
    EXPECT_EQ(cells(), "2,1 2,2 ");
    type(KeyCode::LEFT);
    EXPECT_EQ(cells(), "2,1 ");
    type(KeyCode::HOME);
    EXPECT_EQ(cells(), "0,1 ");
    click(*cell(2, 0));
    EXPECT_EQ(cells(), "2,0 ");
    click(*cell(3, 1), MouseButton::PRIMARY, {.shift = true});
    EXPECT_EQ(cells(), "2,0 2,1 3,0 3,1 ");
    frame();
    EXPECT_TRUE(cell(3, 1)->isSelected());
    EXPECT_FALSE(cell(3, 2)->isSelected());
    model->selectAll();
    EXPECT_EQ(model->getSelectedCells().size(), 12);
    model->clearAndSelect(2, age);
    table->getItems().removeAt(0);
    EXPECT_EQ(cells(), "1,1 ");
    table->getItems().removeAt(1);
    EXPECT_EQ(cells(), "0,0 0,1 0,2 ");
}

TEST_F(Tables, AChoiceInTheComboBoxOfACellCommitsItLikeJavaFX)
{
    // JavaFX 21 (Learn JavaFX 17, TableViewEditing; tools/javafx-probes/ComboClickOrderLab): a click on an item of the
    // open list sets the value before the list hides, so the cell commits that item.
    std::string log;
    name->setCellFactory(cell::ComboBoxTableCell<PersonPtr, std::string>::forTableColumn("Male", "Female"));
    name->setOnEditCommit([&](auto& event) { log += "commit " + event.getNewValue() + " "; });
    table->setEditable(true);
    frame();
    table->edit(0, name);
    frame();
    const auto box = std::dynamic_pointer_cast<ComboBox<std::string>>(cell(0, 0)->getGraphic());
    ASSERT_NE(box, nullptr);
    click(*box);
    frame();
    ASSERT_TRUE(box->isShowing());
    NodePtr male;
    for (const auto* window : host.layers())
        for (const auto& node : window->getScene()->getRoot()->lookupAll(".list-cell"))
            if (const auto c = std::dynamic_pointer_cast<ListCell<std::string>>(node); c && c->getText() == "Male")
                male = node;
    ASSERT_NE(male, nullptr);
    click(*male);
    frame();
    EXPECT_EQ(log, "commit Male "); // the handler replaces the one that would write the value, as in JavaFX
}

TEST_F(Tables, Editing)
{
    std::string log;
    name->setCellFactory(cell::TextFieldTableCell<PersonPtr, std::string>::forTableColumn());
    age->setCellFactory(cell::TextFieldTableCell<PersonPtr, int>::forTableColumn());
    name->setOnEditStart([&](auto& event) { log += "start " + event.getOldValue() + std::to_string(event.getTablePosition().getRow()) + " "; });
    name->setOnEditCancel([&](auto& event) { log += "cancel " + event.getOldValue() + " "; });
    frame();
    table->edit(0, name);
    EXPECT_EQ(table->getEditingCell().getRow(), -1);
    table->setEditable(true);
    table->edit(0, name);
    EXPECT_EQ(table->getEditingCell().getRow(), 0);
    table->edit(-1, nullptr);
    EXPECT_EQ(table->getEditingCell().getRow(), -1);
    type(KeyCode::F2);
    EXPECT_EQ(table->getEditingCell().getRow(), -1); // no column
    table->getFocusModel()->focus(1, name);
    type(KeyCode::F2);
    EXPECT_EQ(table->getEditingCell().getRow(), 1);
    type("new");
    type(KeyCode::ENTER);
    EXPECT_EQ(table->getItems().get(1)->name.get(), "new");
    EXPECT_EQ(cell(1, 0)->getText(), "new");
    EXPECT_TRUE(table->isFocused());
    name->setPrefWidth(60);
    table->edit(0, name);
    frame();
    EXPECT_LE(cell(0, 0)->lookup(".text-field")->getLayoutBounds().getWidth(), 60);
    table->edit(-1, nullptr);
    log.resize(log.rfind("start"));
    EXPECT_EQ(log, "start c0 cancel c start a1 ");
    click(*cell(2, 1));
    click(*cell(2, 1)); // a selected cell is edited by a click
    EXPECT_EQ(table->getEditingCell().getColumn(), 1);
    type("77");
    type(KeyCode::ENTER);
    EXPECT_EQ(table->getItems().get(2)->age.get(), 77);
}

TEST_F(Tables, ColumnsMoveAndResize)
{
    const double old = name->getWidth();
    drag(header(0, 1), header(0, 1).add(40, 0));
    EXPECT_NEAR(name->getWidth(), old + 40, 0.01);
    EXPECT_TRUE(table->getSortOrder().isEmpty());
    drag(header(0), header(1, 0.9));
    EXPECT_EQ(table->getColumns().get(0), age);
    EXPECT_EQ(table->getColumns().get(1), name);
    EXPECT_TRUE(table->getSortOrder().isEmpty());

    table->setColumnResizePolicy(Table::CONSTRAINED_RESIZE_POLICY);
    frame();
    const auto sum = [&] { return name->getWidth() + age->getWidth() + upper->getWidth(); };
    EXPECT_NEAR(sum(), 398, 0.01);
    age->setMaxWidth(50);
    frame();
    EXPECT_NEAR(sum(), 398, 0.01);
    const double before = name->getWidth(), last = upper->getWidth();
    EXPECT_TRUE(table->resizeColumn(name, 30));
    EXPECT_NEAR(name->getWidth(), before + 30, 0.01);
    EXPECT_NEAR(upper->getWidth(), last - 30, 0.01);

    // Groups of columns, and removing one that sorts.
    auto group = std::make_shared<Names>("Group");
    table->getSortOrder().add(age);
    table->getColumns().clear();
    EXPECT_TRUE(table->getSortOrder().isEmpty());
    group->getColumns().addAll(name, age);
    table->getColumns().addAll(group, upper);
    frame();
    EXPECT_EQ(table->getVisibleLeafColumn(1), age);
    EXPECT_EQ(age->getParentColumn(), group);
    EXPECT_EQ(cell(0, 2)->getText(), "a5"); // still in the order of the ages
}

TEST_F(Tables, ManyRowsAndPlaceholder)
{
    std::vector<PersonPtr> many;
    for (int i = 0; i < 100000; ++i)
        many.push_back(person("n" + std::to_string(i), i));
    table->getItems().setAll(std::move(many));
    frame();
    EXPECT_LT(table->lookupAll(".table-row-cell").size(), 30U);
    table->scrollTo(50000);
    frame();
    ASSERT_NE(cell(50000, 0), nullptr);
    EXPECT_EQ(cell(50000, 1)->getText(), "50000");
    table->getItems().clear();
    frame();
    EXPECT_TRUE(table->lookup(".placeholder")->isVisible());
}

TEST_F(Tables, SortNodesAndDefaults)
{
    EXPECT_TRUE(table->getSortPolicy());
    EXPECT_TRUE(name->getComparator());
    EXPECT_EQ(name->tableViewProperty().getValue(), table.get());
    auto sign = std::make_shared<shape::Rectangle>(7, 7);
    name->setSortNode(sign);
    table->getSortOrder().add(name);
    frame();
    EXPECT_EQ(order(), "abc");
    EXPECT_TRUE(sign->isVisible());
    EXPECT_EQ(sign->getScene(), table->getScene());
    table->getSortOrder().clear();
    frame();
    EXPECT_FALSE(sign->isVisible());
    name->setSortNode(nullptr);
    frame();
    EXPECT_EQ(sign->getScene(), nullptr);

    auto group = std::make_shared<Names>("Group");
    table->getColumns().remove(upper);
    EXPECT_EQ(upper->getTableView(), nullptr);
    group->getColumns().add(upper);
    table->getColumns().add(group);
    EXPECT_EQ(upper->parentColumnProperty().getValue(), group.get());
    int seen = 0;
    upper->setCellValueFactory([&](auto& data) {
        seen += data.getTableView() == table.get() && data.getTableColumn() == upper.get();
        return data.getValue()->name.get();
    });
    frame();
    EXPECT_GT(seen, 0);
    upper->setCellValueFactory(nullptr);
}

TEST_F(Tables, RowsCanBeMaps)
{
    using cnaui::scene::control::cell::MapValueFactory;
    using Row = std::shared_ptr<std::map<std::string, std::any>>;
    auto changing = std::make_shared<Property<std::string>>(nullptr, "city", "Brno");
    TableView<Row> view(FXCollections::observableArrayList<Row>(std::make_shared<Row::element_type>(Row::element_type{{"name", std::string("Ann")}, {"age", 30}, {"city", changing}})));
    auto names = std::make_shared<TableColumn<Row, std::string>>("Name"), cities = std::make_shared<TableColumn<Row, std::string>>("City");
    auto ages = std::make_shared<TableColumn<Row, int>>("Age");
    names->setCellValueFactory(MapValueFactory<Row, std::string>("name"));
    cities->setCellValueFactory(MapValueFactory<Row, std::string>("city"));
    ages->setCellValueFactory(MapValueFactory<Row, int>("age"));
    view.getColumns().addAll(names, ages, cities);
    EXPECT_EQ(names->getCellData(0), "Ann");
    EXPECT_EQ(ages->getCellData(0), 30);
    EXPECT_EQ(cities->getCellData(0), "Brno");
    changing->set("Praha");
    EXPECT_EQ(cities->getCellData(0), "Praha");

    using Map = std::shared_ptr<cnaui::collections::ObservableMap<std::string, std::string>>;
    TableView<Map> other(FXCollections::observableArrayList<Map>(std::make_shared<Map::element_type>()));
    other.getItems().get(0)->put("name", "Bob");
    auto column = std::make_shared<TableColumn<Map, std::string>>("Name");
    column->setCellValueFactory(MapValueFactory<Map, std::string>("name"));
    other.getColumns().add(column);
    EXPECT_EQ(column->getCellData(0), "Bob");
}

TEST_F(Tables, SelectionFollowsTheItemNotThePlace) // JavaFX 21
{
    using cnaui::collections::transformation::FilteredList;
    auto& items = table->getItems(); // c, a, b
    const auto model = table->getSelectionModel();
    const auto b = items.get(2), a = items.get(1);
    model->select(2);
    items.setAll(person("x", 1), b, person("y", 2), person("z", 3));
    EXPECT_EQ(model->getSelectedIndex(), 1);
    EXPECT_EQ(model->getSelectedItem(), b);
    items.set(0, person("other", 1));
    EXPECT_EQ(model->getSelectedIndex(), 1);
    items.set(1, person("in its place", 1));
    EXPECT_EQ(model->getSelectedIndex(), -1);
    EXPECT_EQ(model->getSelectedItem(), nullptr);
    model->select(2);
    items.setAll(person("p", 1), person("q", 2));
    EXPECT_EQ(model->getSelectedIndex(), -1);

    const auto source = FXCollections::observableArrayList<PersonPtr>(person("c", 30), a, b, person("d", 40));
    const auto filtered = std::make_shared<FilteredList<PersonPtr>>(source);
    table->setItems(filtered);
    model->select(2);
    filtered->setPredicate([](const PersonPtr& each) { return each->name.get() != "c"; });
    EXPECT_EQ(model->getSelectedIndex(), 1);
    EXPECT_EQ(model->getSelectedItem(), b);
    filtered->setPredicate([](const PersonPtr& each) { return each->name.get() != "b"; });
    EXPECT_EQ(model->getSelectedIndex(), -1);
    filtered->setPredicate(nullptr);
    model->select(2);
    source->removeAt(2); // the row before takes over, as in a list
    EXPECT_EQ(model->getSelectedIndex(), 1);
    EXPECT_EQ(model->getSelectedItem(), a);
}

// The combo box of a cell that is edited has the focus, so that the keyboard chooses in it; in JavaFX the table keeps
// the focus and the arrow keys move its selection.
TEST_F(Tables, EditingWithAComboBoxByTheMouse)
{
    name->setCellFactory(cell::ComboBoxTableCell<PersonPtr, std::string>::forTableColumn("x", "y"));
    table->setEditable(true);
    frame();
    click(center(*cell(1, 0)));
    EXPECT_EQ(table->getEditingCell().getRow(), -1); // the first click selects
    EXPECT_TRUE(table->isFocused());
    click(center(*cell(1, 0)));
    frame();
    EXPECT_EQ(table->getEditingCell().getRow(), 1);
    const auto box = std::dynamic_pointer_cast<ComboBox<std::string>>(cell(1, 0)->lookup(".combo-box"));
    ASSERT_TRUE(box);
    EXPECT_TRUE(box->isFocused());
    EXPECT_FALSE(table->isFocused());
    type(KeyCode::ESCAPE); // gives up
    EXPECT_EQ(table->getEditingCell().getRow(), -1);
    EXPECT_TRUE(table->isFocused());
}

// JavaFX 21, tools/javafx-probes/ColumnFitLab.java (columnfit-fx.txt) and TwoColumnLab.java (twocolumn-fx.txt): a column
// is fitted once, at the first layout after it came into a table that has items then. It takes the larger of its heading,
// measured in the default font whatever the font of the header, and 20, and of its first 30 cells, each as wide as its
// content (its insets with the border in whole pixels) and 10, without rounding. Headers and cells take the width rounded
// up, the next column starts there.
TEST_F(Tables, ColumnsFitTheirContentLikeJavaFX)
{
    using Texts = TableView<std::string>;
    using Column = TableColumn<std::string, std::string>;
    const auto make = [](std::vector<std::string> items, std::vector<std::string> headings) {
        auto made = std::make_shared<Texts>(FXCollections::observableArrayList<std::string>(std::move(items)));
        bool first = true;
        for (const auto& heading : headings)
        {
            auto column = std::make_shared<Column>(heading);
            if (first)
                column->setCellValueFactory([](const auto& d) { return std::make_shared<cnaui::beans::property::StringProperty>(d.getValue()); });
            else
                column->setCellValueFactory([](const auto& d) { return std::make_shared<cnaui::beans::property::StringProperty>(d.getValue() + d.getValue()); });
            made->getColumns().add(column);
            first = false;
        }
        made->setPrefSize(400, 80);
        return made;
    };
    const auto width = [](const std::shared_ptr<Texts>& t, int column = 0) { return std::format("{:.4f}", t->getColumns().get(column)->getWidth()); };
    const auto two = make({"a", "b"}, {"First", "Second column"});
    const auto heading = make({"x"}, {"A longer heading"});
    const auto cells = make({"a rather long item text"}, {""});
    std::vector<std::string> many(45, "s");
    many[3] = "a rather long item text";
    many[40] = "a rather long item text and much longer still at the end";
    const auto rows = make(many, {""});
    const auto empty = make({}, {"First"});
    const auto own = make({"a rather long item text"}, {"First"});
    own->getColumns().get(0)->setPrefWidth(120);
    const auto font = make({"x"}, {"A longer heading"});
    font->setStyle("-fx-font-size: 20px;");
    show(std::make_shared<VBox>(two, heading, cells, rows, empty, own, font), 500, 900);
    frame();

    EXPECT_EQ(width(two) + " " + width(two, 1), "48.3042 119.8296");
    EXPECT_EQ(width(heading), "131.1157");
    EXPECT_EQ(width(font), "131.1157");
    EXPECT_EQ(width(cells), "163.7988");
    EXPECT_EQ(width(rows), "163.7988");
    EXPECT_EQ(width(empty), "80.0000");
    EXPECT_EQ(width(own), "120.0000");
    std::string placed;
    for (const auto& node : two->lookupAll(".column-header"))
        if (const auto header = std::dynamic_pointer_cast<Region>(node); header && header->getWidth() > 0)
            placed += std::format("header {} {} ", header->getLayoutX(), header->getWidth());
    EXPECT_EQ(placed, "header 0 49 header 49 120 ");

    // An empty table is not fitted later, when items come; a column that comes later is fitted.
    empty->getItems().addAll("a", "b");
    frame();
    EXPECT_EQ(width(empty), "80.0000");
    auto third = std::make_shared<Column>("Third, added later");
    third->setCellValueFactory([](const auto& d) { return std::make_shared<cnaui::beans::property::StringProperty>(d.getValue()); });
    own->getColumns().add(third);
    frame();
    EXPECT_EQ(width(own, 1), "163.7988");
}

// JavaFX 21 with DejaVu Sans, tools/javafx-probes/RowSizeLab.java (rowsize-fx.txt) and CellPadLab.java (cellpad-fx.txt): a
// row of a table is as high as -fx-cell-size when that is less than 24, else as high as that or its highest cell; cells of
// tables are padded 0.166667em, those of tree tables 0.25em 0.166667em 0.083333em 0.166667em, both inside a border of 1.
TEST_F(Tables, RowsAreAsHighAsInJavaFX)
{
    using Texts = TableView<std::string>;
    using Column = TableColumn<std::string, std::string>;
    std::vector<std::pair<std::string, std::shared_ptr<Control>>> all;
    std::string css;
    for (const char* size : {"none", "18", "30", "2em"})
        for (const char* font : {"9", "13", "20"})
        {
            auto made = std::make_shared<Texts>(FXCollections::observableArrayList<std::string>("a", "b"));
            auto column = std::make_shared<Column>("C");
            column->setCellValueFactory([](const auto& d) { return std::make_shared<cnaui::beans::property::StringProperty>(d.getValue()); });
            made->getColumns().add(column);
            const std::string id = "t" + std::to_string(all.size());
            made->setId(id);
            made->setStyle(std::string("-fx-font-family: 'DejaVu Sans'; -fx-font-size: ") + font + "px;");
            if (std::string(size) != "none")
                css += "#" + id + " .table-row-cell { -fx-cell-size: " + size + "; } ";
            made->setPrefSize(200, 100);
            all.emplace_back(std::string("table cell-size ") + size + " font " + font, made);
        }
    for (const char* font : {"9", "13", "20"})
    {
        auto root = std::make_shared<TreeItem<std::string>>("r");
        root->getChildren().add(std::make_shared<TreeItem<std::string>>("c"));
        root->setExpanded(true);
        auto made = std::make_shared<TreeTableView<std::string>>(root);
        auto column = std::make_shared<TreeTableColumn<std::string, std::string>>("C");
        column->setCellValueFactory([](auto& d) { return d.getValue()->getValue(); });
        made->getColumns().add(column);
        made->setStyle(std::string("-fx-font-family: 'DejaVu Sans'; -fx-font-size: ") + font + "px;");
        made->setPrefSize(200, 100);
        all.emplace_back(std::string("tree table font ") + font, made);
    }
    auto box = std::make_shared<VBox>();
    for (const auto& [title, control] : all)
        box->getChildren().add(control);
    box->getStylesheets().add("data:text/css," + css);
    show(box, 400, 2000);
    frame();
    std::string log;
    for (const auto& [title, control] : all)
    {
        log += title + ":";
        for (const char* part : {".table-row-cell", ".tree-table-row-cell", ".table-cell", ".tree-table-cell"})
            for (const auto& node : control->lookupAll(part))
                if (const auto cell = std::dynamic_pointer_cast<CellBase>(node); cell && cell->getIndex() == 0 && !cell->isEmpty())
                {
                    log += std::format(" {} {:.2f}", part, cell->getHeight());
                    break;
                }
        log += "\n";
    }
    EXPECT_EQ(log, R"(table cell-size none font 9: .table-row-cell 24.00 .table-cell 24.00
table cell-size none font 13: .table-row-cell 24.00 .table-cell 24.00
table cell-size none font 20: .table-row-cell 33.00 .table-cell 33.00
table cell-size 18 font 9: .table-row-cell 18.00 .table-cell 18.00
table cell-size 18 font 13: .table-row-cell 18.00 .table-cell 18.00
table cell-size 18 font 20: .table-row-cell 18.00 .table-cell 18.00
table cell-size 30 font 9: .table-row-cell 30.00 .table-cell 30.00
table cell-size 30 font 13: .table-row-cell 30.00 .table-cell 30.00
table cell-size 30 font 20: .table-row-cell 33.00 .table-cell 33.00
table cell-size 2em font 9: .table-row-cell 18.00 .table-cell 18.00
table cell-size 2em font 13: .table-row-cell 26.00 .table-cell 26.00
table cell-size 2em font 20: .table-row-cell 40.00 .table-cell 40.00
tree table font 9: .tree-table-row-cell 24.00 .tree-table-cell 24.00
tree table font 13: .tree-table-row-cell 24.00 .tree-table-cell 24.00
tree table font 20: .tree-table-row-cell 34.00 .tree-table-cell 34.00
)");
}

// tools/javafx-probes/TableConstrainedLab, TableConstrained2Lab: CONSTRAINED_RESIZE_POLICY is FLEX_LAST_COLUMN, and when
// such a table is first shown its columns fit their content, then share the space left evenly in whole pixels (the table
// of Learn JavaFX 17's NodeBoundsApp).
TEST_F(Tables, ConstrainedColumnsFirstFitTheirContentLikeJavaFX)
{
    EXPECT_EQ(Table::CONSTRAINED_RESIZE_POLICY, Table::CONSTRAINED_RESIZE_POLICY_FLEX_LAST_COLUMN);
    using Row = std::shared_ptr<std::vector<std::string>>;
    const auto make = [](double width) {
        const auto row = [](std::string type) { return std::make_shared<std::vector<std::string>>(std::vector<std::string>{std::move(type), "0.0", "0.0", "50.0", "20.0"}); };
        auto t = std::make_shared<TableView<Row>>(FXCollections::observableArrayList<Row>(row("layoutBounds"), row("boundsInLocal"), row("boundsInParent")));
        const char* names[] = {"Bounds Type", "MinX", "MinY", "Width", "Height"};
        for (std::size_t i = 0; i < 5; ++i)
        {
            auto column = std::make_shared<TableColumn<Row, std::string>>(names[i]);
            column->setCellValueFactory([i](auto& data) { return (*data.getValue())[i]; });
            t->getColumns().add(column);
        }
        t->setColumnResizePolicy(TableView<Row>::CONSTRAINED_RESIZE_POLICY);
        t->setPrefSize(200, 100);
        t->setMinWidth(width);
        t->setMaxWidth(width);
        return t;
    };
    const auto widths = [](const auto& t) {
        std::string result;
        for (const auto& column : t->getColumns())
            result += std::format("{} ", column->getWidth());
        return result;
    };
    const double sizes[] = {952, 951, 700, 400, 301};
    std::vector<std::shared_ptr<TableView<Row>>> tables;
    auto box = std::make_shared<VBox>();
    for (const double size : sizes)
    {
        tables.push_back(make(size));
        box->getChildren().add(tables.back());
    }
    show(box, 1200, 900);
    frame();
    frame();
    EXPECT_EQ(widths(tables[0]), "240 174 173 180 185 ");
    EXPECT_EQ(widths(tables[1]), "240 173 172 179 184 ");
    EXPECT_EQ(widths(tables[2]), "189 123 122 129 134 ");
    EXPECT_EQ(widths(tables[3]), "129 63 62 69 74 ");
    EXPECT_EQ(widths(tables[4]), "110 43 42 49 54 ");
}

// Learn JavaFX 17's NodeBoundsApp: a table in a scene without a size, the stage made larger before it is shown. As in
// JavaFX, the columns fit their content when the table is first laid out in the shown window, not before.
TEST_F(Tables, ConstrainedColumnsFitWhenTheWindowIsShown)
{
    using Row = std::shared_ptr<std::vector<std::string>>;
    const auto row = [](std::string type) { return std::make_shared<std::vector<std::string>>(std::vector<std::string>{std::move(type), "0.0", "0.0", "50.0", "20.0"}); };
    auto t = std::make_shared<TableView<Row>>(FXCollections::observableArrayList<Row>(row("layoutBounds"), row("boundsInLocal"), row("boundsInParent")));
    const char* names[] = {"Bounds Type", "MinX", "MinY", "Width", "Height"};
    for (std::size_t i = 0; i < 5; ++i)
    {
        auto column = std::make_shared<TableColumn<Row, std::string>>(names[i]);
        column->setCellValueFactory([i](auto& data) { return (*data.getValue())[i]; });
        t->getColumns().add(column);
    }
    t->setColumnResizePolicy(TableView<Row>::CONSTRAINED_RESIZE_POLICY);
    t->setPrefSize(200, 100);
    stage.hide(); // the fixture shows it
    host.resize(952, 300);
    stage.setScene(std::make_shared<Scene>(std::make_shared<VBox>(t))); // as large as the table wants
    stage.setWidth(952);
    stage.setHeight(300);
    stage.show();
    frame();
    std::string widths;
    for (const auto& column : t->getColumns())
        widths += std::format("{} ", column->getWidth());
    EXPECT_EQ(widths, "240 174 173 180 185 ");
}


// Items bound to a property that holds null, as Ensemble8's Task sample binds a table to the value of a task before it has
// one: the controls show no items and getItems() is an empty list (JavaFX: null, tools/javafx-probes/NullItemsLab-fx.txt),
// then the items of the list that the property gets, and none again when it holds null again, where JavaFX's table throws.
TEST_F(Tables, ItemsBoundToNullShowNone)
{
    using Items = std::shared_ptr<cnaui::collections::ObservableList<std::string>>;
    cnaui::beans::property::SimpleObjectProperty<Items> source;
    auto tableView = std::make_shared<TableView<std::string>>();
    tableView->getColumns().add(std::make_shared<TableColumn<std::string, std::string>>("A"));
    auto list = std::make_shared<ListView<std::string>>();
    auto combo = std::make_shared<ComboBox<std::string>>();
    auto choice = std::make_shared<ChoiceBox<std::string>>();
    tableView->itemsProperty().bind(source);
    list->itemsProperty().bind(source);
    combo->itemsProperty().bind(source);
    choice->itemsProperty().bind(source);
    show(std::make_shared<VBox>(tableView, list, combo, choice), 300, 500);
    frame();
    EXPECT_TRUE(tableView->getItems().isEmpty());
    EXPECT_TRUE(list->getItems().isEmpty());
    EXPECT_TRUE(combo->getItems().isEmpty());
    EXPECT_TRUE(choice->getItems().isEmpty());
    const auto placeholder = tableView->lookup(".placeholder");
    ASSERT_TRUE(placeholder);
    EXPECT_TRUE(placeholder->isVisible());
    source.set(FXCollections::observableArrayList<std::string>("x", "y"));
    frame();
    EXPECT_EQ(tableView->getItems().toString(), "[x, y]");
    EXPECT_EQ(list->getItems().toString(), "[x, y]");
    EXPECT_EQ(combo->getItems().toString(), "[x, y]");
    EXPECT_EQ(choice->getItems().toString(), "[x, y]");
    tableView->getSelectionModel()->select(1);
    source.set(nullptr);
    frame();
    EXPECT_TRUE(tableView->getItems().isEmpty());
    EXPECT_EQ(tableView->getSelectionModel()->getSelectedIndex(), -1);
    EXPECT_TRUE(choice->getItems().isEmpty());
}

// JavaFX 21 (tools/javafx-probes/TablePrefWidth2Lab-fx.txt): each column counts with its preferred width bounded by its least
// and largest one, as Ensemble8's Task sample shows with a column at least 240 wide.
TEST_F(Tables, PrefWidthOfBoundedColumnsLikeJavaFX)
{
    const auto makeTable = [](const std::vector<std::array<double, 3>>& spec) {
        auto t = std::make_shared<TableView<std::string>>();
        for (const auto& [pref, least, most] : spec)
        {
            auto column = std::make_shared<TableColumn<std::string, std::string>>("c");
            if (pref >= 0)
                column->setPrefWidth(pref);
            if (least >= 0)
                column->setMinWidth(least);
            if (most >= 0)
                column->setMaxWidth(most);
            t->getColumns().add(column);
        }
        return t;
    };
    auto task = makeTable({{32, -1, -1}, {60, -1, -1}, {-1, 240, -1}}), narrow = makeTable({{100, -1, 20}, {60, -1, -1}}),
         wide = makeTable({{300, -1, -1}, {300, -1, -1}, {300, -1, -1}});
    show(std::make_shared<HBox>(task, narrow, wide), 1600, 600);
    EXPECT_NEAR(task->prefWidth(-1), 334, 0.01);
    EXPECT_NEAR(narrow->prefWidth(-1), 247.2135948, 0.01);
    EXPECT_NEAR(wide->prefWidth(-1), 902, 0.01);
    EXPECT_NEAR(task->getColumns().get(2)->getWidth(), 240, 0.01);
}

namespace
{
    using Name = std::shared_ptr<cnaui::beans::property::SimpleStringProperty>;
    int tableCellUpdates = 0, tableRowUpdates = 0;
    class NameTableCell : public TableCell<Name, std::string>
    {
    protected:
        void updateItem(const std::string& item, bool empty) override
        {
            TableCell::updateItem(item, empty);
            ++tableCellUpdates;
            setText(empty ? "" : item);
        }
    };
    class CountedRow : public TableRow<Name>
    {
    protected:
        void updateItem(const Name& item, bool empty) override
        {
            TableRow::updateItem(item, empty);
            ++tableRowUpdates;
        }
    };
}

// JavaFX 21, tools/javafx-probes/ExtractorTableLab-fx.txt: a table does not show again a row whose item changed inside, as a list with an
// extractor tells, where its column gives a copy of the value: the cell keeps the old text and no updateItem runs.
TEST_F(Tables, AnUpdatedItemIsNotShownAgainLikeJavaFX)
{
    auto people = FXCollections::observableArrayList<Name>([](const Name& person) { return std::vector<cnaui::beans::Observable*>{person.get()}; });
    for (const char* first : {"Ada", "Grace", "Linus"})
        people->add(std::make_shared<cnaui::beans::property::SimpleStringProperty>(first));
    auto names = std::make_shared<TableView<Name>>(people);
    auto column = std::make_shared<TableColumn<Name, std::string>>("Name");
    column->setCellValueFactory([](auto& data) { return data.getValue()->get(); });
    column->setCellFactory([](TableColumn<Name, std::string>&) { return std::make_shared<NameTableCell>(); });
    names->setRowFactory([](TableView<Name>&) { return std::make_shared<CountedRow>(); });
    names->getColumns().add(column);
    show(std::make_shared<VBox>(names), 200, 200);
    frame();
    const int cells = tableCellUpdates, rows = tableRowUpdates;
    people->get(1)->set("Barbara");
    frame();
    std::vector<std::string> shown;
    for (const auto& node : names->lookupAll(".table-cell"))
        if (auto* cell = dynamic_cast<NameTableCell*>(node.get()); cell != nullptr && !cell->getText().empty())
            shown.push_back(cell->getText());
    std::ranges::sort(shown);
    EXPECT_EQ(shown, (std::vector<std::string>{"Ada", "Grace", "Linus"}));
    EXPECT_EQ(tableCellUpdates - cells, 0);
    EXPECT_EQ(tableRowUpdates - rows, 0);
}

// A table whose rows are ints compiles and works: an int given to getCellData is the index, as Java takes an int for the index and an
// Integer for the item; the rows sort by the values of a column. Where the items are not ints, getCellData also takes an item.
TEST_F(Tables, RowsThatAreIntsLikeJavaFX)
{
    auto numbers = std::make_shared<TableView<int>>(FXCollections::observableArrayList<int>(30, 10, 20));
    auto doubled = std::make_shared<TableColumn<int, int>>("doubled");
    doubled->setCellValueFactory([](auto& data) { return 2 * data.getValue(); });
    numbers->getColumns().add(doubled);
    show(std::make_shared<VBox>(numbers), 200, 200);
    EXPECT_EQ(doubled->getCellData(1), 20); // the row at index 1 holds 10
    EXPECT_EQ(doubled->getCellObservableValue(2).getValue(), 40);
    numbers->getSortOrder().add(doubled);
    frame();
    EXPECT_EQ(numbers->getItems().asVector(), (std::vector<int>{10, 20, 30}));

    auto names = std::make_shared<TableView<std::string>>(FXCollections::observableArrayList<std::string>("ab", "c"));
    auto length = std::make_shared<TableColumn<std::string, int>>("length");
    length->setCellValueFactory([](auto& data) { return static_cast<int>(data.getValue().size()); });
    names->getColumns().add(length);
    EXPECT_EQ(length->getCellData(std::string("abcd")), 4);
    EXPECT_EQ(length->getCellData(1), 1); // the row at index 1, "c", also in a table that is not shown
}

// JavaFX 21, tools/javafx-probes/TableSortLab-fx.txt: the order of the rows of a table as its sort order, sort types, comparators,
// sortable flags, items and sort policy change.
TEST_F(Tables, SortingStepByStepLikeJavaFX)
{
    auto rows = FXCollections::observableArrayList<PersonPtr>(person("b", 2), person("a", 3), person("c", 1), person("a", 1), person("b", 1));
    auto t = std::make_shared<Table>(rows);
    auto n = std::make_shared<Names>("name");
    n->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->name; });
    auto a = std::make_shared<Ages>("n");
    a->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->age; });
    t->getColumns().addAll(n, a);
    show(std::make_shared<VBox>(t), 300, 300);
    frame();
    std::string log;
    const auto s = [&](const std::string& what, const std::function<void()>& action) {
        action();
        frame();
        std::string items, order;
        for (const auto& p : t->getItems())
            items += (items.empty() ? "" : ", ") + p->name.get() + std::to_string(p->age.get());
        for (const auto& c : t->getSortOrder())
            order += " " + c->getText() + (c->getSortType() == Names::SortType::ASCENDING ? "^" : "v");
        const auto sel = t->getSelectionModel()->getSelectedItem();
        log += what + " -> [" + items + "] sort order" + order + ", selected " + (sel ? sel->name.get() + std::to_string(sel->age.get()) : "null") + "\n";
    };
    s("made", [] {});
    s("select c1", [&] { t->getSelectionModel()->select(2); });
    s("sort order name", [&] { t->getSortOrder().setAll({n}); });
    s("name descending", [&] { n->setSortType(Names::SortType::DESCENDING); });
    s("sort order name, n", [&] { n->setSortType(Names::SortType::ASCENDING); t->getSortOrder().setAll({n, a}); });
    s("n descending", [&] { a->setSortType(Names::SortType::DESCENDING); });
    s("sort order n, name", [&] { t->getSortOrder().setAll({a, n}); });
    s("add z0 at the end", [&] { t->getItems().add(person("z", 0)); });
    s("sort()", [&] { t->sort(); });
    s("n comparator reversed", [&] { a->setComparator(Ages::DEFAULT_COMPARATOR.reversed()); });
    s("n not sortable", [&] { a->setSortable(false); });
    s("sort()", [&] { t->sort(); });
    s("sort order cleared", [&] { t->getSortOrder().clear(); });
    s("n sortable, sort order n", [&] { a->setSortable(true); a->setComparator(Ages::DEFAULT_COMPARATOR); t->getSortOrder().setAll({a}); });
    s("sort policy refusing, sort order name", [&] { t->setSortPolicy([](Table&) { return false; }); t->getSortOrder().setAll({n}); });
    s("sort policy null, sort()", [&] { t->setSortPolicy(nullptr); t->sort(); });
    EXPECT_EQ(log, R"(made -> [b2, a3, c1, a1, b1] sort order, selected null
select c1 -> [b2, a3, c1, a1, b1] sort order, selected c1
sort order name -> [a3, a1, b2, b1, c1] sort order name^, selected c1
name descending -> [c1, b2, b1, a3, a1] sort order namev, selected c1
sort order name, n -> [a1, a3, b1, b2, c1] sort order name^ n^, selected c1
n descending -> [a3, a1, b2, b1, c1] sort order name^ nv, selected c1
sort order n, name -> [a3, b2, a1, b1, c1] sort order nv name^, selected c1
add z0 at the end -> [a3, b2, a1, b1, c1, z0] sort order nv name^, selected c1
sort() -> [a3, b2, a1, b1, c1, z0] sort order nv name^, selected c1
n comparator reversed -> [z0, a1, b1, c1, b2, a3] sort order nv name^, selected c1
n not sortable -> [a1, a3, b1, b2, c1, z0] sort order nv name^, selected c1
sort() -> [a1, a3, b1, b2, c1, z0] sort order nv name^, selected c1
sort order cleared -> [a1, a3, b1, b2, c1, z0] sort order, selected c1
n sortable, sort order n -> [a3, b2, a1, b1, c1, z0] sort order nv, selected c1
sort policy refusing, sort order name -> [a3, b2, a1, b1, c1, z0] sort order nv, selected c1
sort policy null, sort() -> [a3, b2, a1, b1, c1, z0] sort order nv, selected c1
)");
}
