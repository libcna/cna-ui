// SPDX-License-Identifier: MIT
#include "UiFixture.hpp"

#include "CNAUI/collections/FXCollections.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/ColorPicker.hpp"
#include "CNAUI/scene/control/DatePicker.hpp"
#include "CNAUI/scene/control/Pagination.hpp"
#include "CNAUI/scene/control/cell/CheckBoxListCell.hpp"
#include "CNAUI/scene/control/cell/CheckBoxTableCell.hpp"
#include "CNAUI/scene/control/cell/CheckBoxTreeCell.hpp"
#include "CNAUI/scene/control/cell/CheckBoxTreeTableCell.hpp"
#include "CNAUI/scene/control/cell/ChoiceBoxListCell.hpp"
#include "CNAUI/scene/control/cell/ChoiceBoxTableCell.hpp"
#include "CNAUI/scene/control/cell/ChoiceBoxTreeCell.hpp"
#include "CNAUI/scene/control/cell/ChoiceBoxTreeTableCell.hpp"
#include "CNAUI/scene/control/cell/ComboBoxListCell.hpp"
#include "CNAUI/scene/control/cell/ComboBoxTableCell.hpp"
#include "CNAUI/scene/control/cell/ComboBoxTreeCell.hpp"
#include "CNAUI/scene/control/cell/ComboBoxTreeTableCell.hpp"
#include "CNAUI/scene/control/cell/ProgressBarTableCell.hpp"
#include "CNAUI/scene/control/cell/ProgressBarTreeTableCell.hpp"
#include "CNAUI/scene/control/cell/TextFieldTreeCell.hpp"
#include "CNAUI/scene/control/cell/TextFieldTreeTableCell.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/util/converter/LocalDateStringConverter.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;
using namespace std::chrono_literals;
using cnaui::beans::property::Property;
using cnaui::collections::FXCollections;
using cnaui::util::converter::LocalDateStringConverter;
using paint::Color;

class Pickers : public cnaui::test::UiTest
{
protected:
    /// A node in one of the open windows.
    NodePtr find(const std::string& selector) const
    {
        for (const auto* window : host.layers())
            if (const auto found = window->getScene()->getRoot()->lookup(selector))
                return found;
        return nullptr;
    }
    std::vector<NodePtr> findAll(const std::string& selector) const
    {
        std::vector<NodePtr> result;
        for (const auto* window : host.layers())
            for (const auto& node : window->getScene()->getRoot()->lookupAll(selector))
                result.push_back(node);
        return result;
    }
};

TEST(LocalDateConverter, PatternsAndErrors)
{
    const LocalDateStringConverter iso, other("d. M. yyyy"), small("MM/dd/yy");
    const auto date = 2024y / 2 / 9;
    EXPECT_EQ(iso.toString(date), "2024-02-09");
    EXPECT_EQ(other.toString(date), "9. 2. 2024");
    EXPECT_EQ(small.toString(date), "02/09/24");
    EXPECT_EQ(iso.toString({}), "");
    EXPECT_EQ(iso.fromString("2024-2-9"), date);
    EXPECT_EQ(other.fromString(" 9.2.2024 "), date);
    EXPECT_EQ(small.fromString("02/09/24"), date);
    EXPECT_FALSE(iso.fromString("  ").ok());
    for (const char* bad : {"2023-02-29", "x", "2024-02", "2024-02-09x", "2024-13-01", "2024/02/09"})
        EXPECT_THROW((void)iso.fromString(bad), std::invalid_argument) << bad;
}

TEST_F(Pickers, ADatePickerThatIsNotEditableShowsItsFieldLikeJavaFX)
{
    // JavaFX 21 (tools/javafx-probes/DatePickerEditableLab): the field stays, shown but not editable, with the prompt
    // text or the date; the picker is 2 wider than an editable one (the arrow button has more padding at its left).
    auto editable = std::make_shared<DatePicker>(), fixed = std::make_shared<DatePicker>(), dated = std::make_shared<DatePicker>(2026y / 12 / 23);
    fixed->setEditable(false);
    dated->setEditable(false);
    fixed->setPromptText("mm/dd/yyyy");
    show(std::make_shared<VBox>(editable, fixed, dated), 500, 400);
    const auto field = fixed->getEditor();
    ASSERT_NE(field->getScene(), nullptr);
    EXPECT_EQ(field->getParent(), fixed.get());
    EXPECT_TRUE(field->isVisible());
    EXPECT_FALSE(field->isEditable());
    EXPECT_EQ(field->getPromptText(), "mm/dd/yyyy");
    EXPECT_GT(field->getWidth(), 100);
    EXPECT_NEAR(fixed->prefWidth(-1) - editable->prefWidth(-1), 2, 0.5);
    EXPECT_EQ(dated->getEditor()->getText(), "2026-12-23");
    EXPECT_EQ(dated->getEditor()->getParent(), dated.get());
    fixed->setEditable(true);
    frame();
    EXPECT_TRUE(field->isEditable());
    EXPECT_NEAR(fixed->prefWidth(-1), editable->prefWidth(-1), 0.01);
    fixed->setEditable(false);
    frame();
    EXPECT_FALSE(field->isEditable());
    click(*field);
    EXPECT_TRUE(fixed->isFocused());
}

TEST_F(Pickers, Dates)
{
    auto picker = std::make_shared<DatePicker>();
    int actions = 0;
    picker->setOnAction([&](cnaui::event::ActionEvent&) { ++actions; });
    show(std::make_shared<VBox>(picker), 500, 400);
    EXPECT_FALSE(picker->getValue().ok());
    picker->setValue(2024y / 2 / 29);
    EXPECT_EQ(actions, 1);
    EXPECT_EQ(picker->getEditor()->getText(), "2024-02-29");
    picker->requestFocus();
    picker->getEditor()->setText("2024-03-01");
    EXPECT_EQ(picker->getValue(), 2024y / 2 / 29);
    type(KeyCode::ENTER);
    EXPECT_EQ(picker->getValue(), 2024y / 3 / 1);
    picker->getEditor()->setText("nonsense");
    type(KeyCode::ENTER);
    EXPECT_EQ(picker->getEditor()->getText(), "2024-03-01");
    picker->setValue(2024y / 1 / 31);
    picker->setShowWeekNumbers(true);
    type(KeyCode::F4);
    ASSERT_TRUE(picker->isShowing());
    EXPECT_EQ(findAll(".day-cell").size(), 42U);
    EXPECT_EQ(std::dynamic_pointer_cast<Label>(find(".week-number-cell"))->getText(), "1");
    type(KeyCode::PAGE_DOWN); // the last day of February
    type(KeyCode::RIGHT);
    type(KeyCode::DOWN);
    type(KeyCode::ENTER);
    EXPECT_FALSE(picker->isShowing());
    EXPECT_EQ(picker->getValue(), 2024y / 3 / 8);
    // A day that cannot be chosen.
    class Weekdays final : public DateCell
    {
        void updateItem(const std::chrono::year_month_day& date, bool empty) override
        {
            DateCell::updateItem(date, empty);
            setDisable(std::chrono::weekday(std::chrono::sys_days(date)).iso_encoding() > 5);
        }
    };
    picker->setDayCellFactory([](DatePicker&) { return std::make_shared<Weekdays>(); });
    picker->show();
    frame();
    const auto cells = findAll(".day-cell");
    click(*cells[5]); // Saturday, March 2nd
    EXPECT_TRUE(picker->isShowing());
    click(*cells[4]);
    EXPECT_EQ(picker->getValue(), 2024y / 3 / 1);
    EXPECT_FALSE(picker->isShowing());
}

TEST_F(Pickers, Colors)
{
    auto picker = std::make_shared<ColorPicker>();
    show(std::make_shared<VBox>(picker), 500, 450);
    EXPECT_EQ(picker->getValue(), Color::WHITE);
    const auto label = std::dynamic_pointer_cast<Label>(picker->lookup(".color-picker-label"));
    EXPECT_EQ(label->getText(), "White");
    picker->setValue(Color::web("#336699"));
    EXPECT_EQ(label->getText(), "#336699");
    picker->requestFocus();
    type(KeyCode::SPACE);
    ASSERT_TRUE(picker->isShowing());
    const auto squares = findAll(".color-square");
    click(*squares[11]);
    EXPECT_EQ(picker->getValue(), Color::BLACK);
    type(KeyCode::SPACE);
    type(KeyCode::LEFT);
    type(KeyCode::ENTER);
    EXPECT_FALSE(picker->isShowing());
    EXPECT_NE(picker->getValue(), Color::BLACK);
    // A colour of one's own.
    type(KeyCode::SPACE);
    frame();
    click(*find(".hyperlink"));
    EXPECT_FALSE(picker->isShowing());
    const auto field = std::dynamic_pointer_cast<TextField>(find(".text-field"));
    ASSERT_NE(field, nullptr);
    field->requestFocus();
    field->setText("#12345680");
    type(KeyCode::ENTER); // reads the text
    find(".button")->requestFocus();
    for (const auto& node : findAll(".button"))
        if (auto button = std::dynamic_pointer_cast<Button>(node); button && button->getText() == "OK")
            button->fire();
    EXPECT_EQ(picker->getValue(), Color::web("#12345680"));
    EXPECT_EQ(picker->getCustomColors().size(), 1);
}

TEST_F(Pickers, Pages)
{
    auto pages = std::make_shared<Pagination>(12, 3);
    pages->setPageFactory([](int index) { return std::make_shared<Label>("page " + std::to_string(index)); });
    show(std::make_shared<VBox>(pages), 500, 300);
    const auto page = [&] { return std::dynamic_pointer_cast<Label>(pages->lookup(".page")->getScene()->getRoot()->lookup(".page > .label"))->getText(); };
    EXPECT_EQ(page(), "page 3");
    EXPECT_EQ(pages->lookupAll(".number-button").size(), 10U);
    pages->setCurrentPageIndex(50);
    EXPECT_EQ(pages->getCurrentPageIndex(), 11);
    EXPECT_EQ(page(), "page 11");
    EXPECT_EQ(pages->lookupAll(".number-button").size(), 2U);
    pages->setCurrentPageIndex(-3);
    EXPECT_EQ(pages->getCurrentPageIndex(), 0);
    frame();
    pages->requestFocus();
    type(KeyCode::RIGHT);
    EXPECT_EQ(page(), "page 1");
    click(*pages->lookup(".left-arrow-button"));
    EXPECT_EQ(page(), "page 0");
    pages->setCurrentPageIndex(5);
    pages->setPageCount(2);
    EXPECT_EQ(pages->getCurrentPageIndex(), 0); // another number of pages starts at the first one, as in JavaFX
    // Nobody knows how many pages there are until the factory has none.
    pages->setPageFactory([](int index) -> NodePtr { return index < 3 ? std::make_shared<Label>("p" + std::to_string(index)) : nullptr; });
    pages->setPageCount(Pagination::INDETERMINATE);
    pages->setCurrentPageIndex(2);
    pages->setCurrentPageIndex(3);
    EXPECT_EQ(pages->getCurrentPageIndex(), 2);
    EXPECT_EQ(pages->getPageCount(), 3);
}

struct Task
{
    Property<std::string> name{this, "name", "a"};
    Property<bool> done{this, "done", false};
    Property<double> progress{this, "progress", 0.5};
};
using TaskPtr = std::shared_ptr<Task>;

TEST_F(Pickers, CellsWithCheckBoxes)
{
    std::map<std::string, std::shared_ptr<Property<bool>>> state{{"a", std::make_shared<Property<bool>>(nullptr, "a", true)}, {"b", std::make_shared<Property<bool>>(nullptr, "b", false)}};
    auto list = std::make_shared<ListView<std::string>>(FXCollections::observableArrayList<std::string>("a", "b"));
    list->setMaxHeight(100);
    list->setCellFactory(cell::CheckBoxListCell<std::string>::forListView([&](const std::string& item) { return state.at(item); }));

    auto table = std::make_shared<TableView<TaskPtr>>(FXCollections::observableArrayList<TaskPtr>(std::make_shared<Task>()));
    auto done = std::make_shared<TableColumn<TaskPtr, bool>>("Done");
    done->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->done; });
    done->setCellFactory(cell::CheckBoxTableCell<TaskPtr, bool>::forTableColumn());
    auto progress = std::make_shared<TableColumn<TaskPtr, double>>("Progress");
    progress->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->progress; });
    progress->setCellFactory(cell::ProgressBarTableCell<TaskPtr>::forTableColumn());
    table->getColumns().addAll(done, progress);
    table->setMaxHeight(100);
    auto root = std::make_shared<CheckBoxTreeItem<std::string>>("root"), one = std::make_shared<CheckBoxTreeItem<std::string>>("one"), two = std::make_shared<CheckBoxTreeItem<std::string>>("two");
    root->getChildren().addAll(one, two);
    root->setExpanded(true);
    auto tree = std::make_shared<TreeView<std::string>>(root);
    tree->setCellFactory(cell::CheckBoxTreeCell<std::string>::forTreeView());
    show(std::make_shared<VBox>(list, table, tree), 400, 500);

    const auto boxes = [](const NodePtr& node) {
        std::vector<std::shared_ptr<CheckBox>> result;
        for (const auto& each : node->getScene()->getRoot()->lookupAll(".check-box"))
            for (auto* parent = each->getParent(); parent != nullptr; parent = parent->getParent())
                if (parent == node.get())
                    result.push_back(std::dynamic_pointer_cast<CheckBox>(each));
        return result;
    };
    ASSERT_EQ(boxes(list).size(), 2U);
    EXPECT_TRUE(boxes(list)[0]->isSelected());
    click(*boxes(list)[1]);
    EXPECT_TRUE(state.at("b")->get());
    state.at("a")->set(false);
    EXPECT_FALSE(boxes(list)[0]->isSelected());

    const auto task = table->getItems().get(0);
    click(*boxes(table)[0]);
    EXPECT_FALSE(task->done.get()); // the table is not editable
    table->setEditable(true);
    table->refresh();
    frame();
    click(*boxes(table)[0]);
    EXPECT_TRUE(task->done.get());
    EXPECT_EQ(std::dynamic_pointer_cast<ProgressBar>(table->lookup(".progress-bar"))->getProgress(), 0.5);

    click(*boxes(tree)[1]);
    EXPECT_TRUE(one->isSelected());
    EXPECT_TRUE(root->isIndeterminate());
    EXPECT_TRUE(boxes(tree)[0]->isIndeterminate());
    {
        using State = cnaui::scene::AccessibleAttribute::ToggleState;
        const auto cells = tree->lookupAll(".check-box-tree-cell");
        ASSERT_GE(cells.size(), 3U);
        const auto toggle = [&](std::size_t i) { return std::any_cast<State>(cells[i]->queryAccessibleAttribute(cnaui::scene::AccessibleAttribute::TOGGLE_STATE)); };
        EXPECT_EQ(toggle(0), State::INDETERMINATE);
        EXPECT_EQ(toggle(1), State::CHECKED);
        EXPECT_EQ(toggle(2), State::UNCHECKED);
    }
    two->setSelected(true);
    EXPECT_TRUE(root->isSelected());
    EXPECT_FALSE(root->isIndeterminate());
    root->setSelected(false);
    EXPECT_FALSE(one->isSelected());
    EXPECT_FALSE(two->isSelected());
}

TEST_F(Pickers, CheckBoxCellsOfAColumnOrWithALabelLikeJavaFX)
{
    // JavaFX 21 (tools/javafx-probes/CheckBoxCellFactoryLab): forTableColumn(column) follows the column's values,
    // forTableColumn(callback, true) writes the value beside the box, and with false nothing.
    // shared, because the table outlives the body of the test in the fixture's window
    const auto values = std::make_shared<std::map<std::string, std::shared_ptr<Property<bool>>>>(
        std::map<std::string, std::shared_ptr<Property<bool>>>{{"a", std::make_shared<Property<bool>>(nullptr, "a", true)}, {"b", std::make_shared<Property<bool>>(nullptr, "b", false)}});
    auto table = std::make_shared<TableView<std::string>>(FXCollections::observableArrayList<std::string>("a", "b"));
    table->setEditable(true);
    auto byColumn = std::make_shared<TableColumn<std::string, bool>>("column"), labelled = std::make_shared<TableColumn<std::string, bool>>("labelled"),
         plain = std::make_shared<TableColumn<std::string, bool>>("plain");
    for (const auto& column : {byColumn, labelled, plain})
        column->setCellValueFactory([values](auto& data) -> cnaui::detail::CellValue<bool> { return *values->at(data.getValue()); });
    const auto state = [values, items = table->itemsProperty().get()](int i) { return cnaui::detail::CellValue<bool>(*values->at(items->get(i))); };
    byColumn->setCellFactory(cell::CheckBoxTableCell<std::string, bool>::forTableColumn(byColumn));
    labelled->setCellFactory(cell::CheckBoxTableCell<std::string, bool>::forTableColumn(state, true));
    plain->setCellFactory(cell::CheckBoxTableCell<std::string, bool>::forTableColumn(state, false));
    table->getColumns().addAll(byColumn, labelled, plain);
    show(std::make_shared<VBox>(table), 400, 300);
    std::map<std::string, std::vector<std::pair<std::string, bool>>> shown;
    for (const auto& node : table->lookupAll(".check-box-table-cell"))
        if (const auto c = std::dynamic_pointer_cast<cell::CheckBoxTableCell<std::string, bool>>(node); c && !c->isEmpty() && c->getIndex() >= 0)
            shown[c->getTableColumn()->getText()].emplace_back(c->getText(), std::dynamic_pointer_cast<CheckBox>(c->getGraphic())->isSelected());
    using Shown = std::vector<std::pair<std::string, bool>>;
    EXPECT_EQ(shown["column"], (Shown{{"", true}, {"", false}}));
    EXPECT_EQ(shown["labelled"], (Shown{{"true", true}, {"false", false}}));
    EXPECT_EQ(shown["plain"], (Shown{{"", true}, {"", false}}));
    (void)cell::CheckBoxTreeTableCell<std::string, bool>::forTreeTableColumn(std::shared_ptr<TreeTableColumn<std::string, bool>>());
    (void)cell::CheckBoxTreeTableCell<std::string, bool>::forTreeTableColumn(nullptr, true);
}

TEST_F(Pickers, CellsWithChoices)
{
    auto list = std::make_shared<ListView<std::string>>(FXCollections::observableArrayList<std::string>("a", "b"));
    list->setCellFactory(cell::ComboBoxListCell<std::string>::forListView({"x", "y"}));
    list->setEditable(true);
    show(std::make_shared<VBox>(list), 400, 400);
    list->requestFocus();
    list->edit(0);
    type(KeyCode::DOWN);
    EXPECT_EQ(list->getItems().get(0), "a"); // not yet
    type(KeyCode::ENTER);
    EXPECT_EQ(list->getItems().get(0), "x");
    EXPECT_TRUE(list->isFocused());
    list->edit(1);
    type(KeyCode::DOWN);
    type(KeyCode::ESCAPE);
    EXPECT_EQ(list->getItems().get(1), "b");
    list->setCellFactory(cell::ChoiceBoxListCell<std::string>::forListView({"x", "y"}));
    frame();
    list->edit(1);
    frame();
    std::dynamic_pointer_cast<ChoiceBox<std::string>>(list->lookup(".choice-box"))->getSelectionModel()->select(1);
    EXPECT_EQ(list->getItems().get(1), "y");
    EXPECT_EQ(list->getEditingIndex(), -1);

    auto tree = std::make_shared<TreeView<std::string>>(std::make_shared<TreeItem<std::string>>("old"));
    tree->setEditable(true);
    tree->setCellFactory(cell::TextFieldTreeCell<std::string>::forTreeView());
    show(std::make_shared<VBox>(tree), 400, 400);
    tree->edit(tree->getRoot());
    type("new");
    type(KeyCode::ENTER);
    EXPECT_EQ(tree->getRoot()->getValue(), "new");
    // The other combinations have the same code; they only have to compile.
    (void)cell::ComboBoxTreeCell<std::string>::forTreeView({"a"});
    (void)cell::ChoiceBoxTreeCell<std::string>::forTreeView({"a"});
    (void)cell::ComboBoxTableCell<TaskPtr, std::string>::forTableColumn({"a"});
    (void)cell::ChoiceBoxTableCell<TaskPtr, std::string>::forTableColumn({"a"});
    (void)cell::ComboBoxTreeTableCell<std::string, std::string>::forTreeTableColumn({"a"});
    (void)cell::ChoiceBoxTreeTableCell<std::string, std::string>::forTreeTableColumn({"a"});
    (void)cell::TextFieldTreeTableCell<std::string, std::string>::forTreeTableColumn();
    (void)cell::CheckBoxTreeTableCell<std::string, bool>::forTreeTableColumn();
    (void)cell::ProgressBarTreeTableCell<std::string>::forTreeTableColumn();
}
