// SPDX-License-Identifier: MIT
// The expected rows were observed in JavaFX 21.
#include "UiFixture.hpp"

#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/control/TreeTableView.hpp"
#include "CNAUI/scene/control/TreeView.hpp"
#include "CNAUI/scene/layout/VBox.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;
using Item = TreeItem<std::string>;

class Trees : public cnaui::test::UiTest
{
protected:
    void SetUp() override
    {
        root->getChildren().addAll(a, b);
        a->getChildren().addAll(a1, a2);
        view = std::make_shared<TreeView<std::string>>(root);
        view->setMinHeight(200);
        view->setMaxHeight(200);
        show(std::make_shared<VBox>(view));
        view->requestFocus();
        frame();
    }
    void expect(const std::shared_ptr<Item>& item, int row, int count, const char* what)
    {
        EXPECT_EQ(view->getSelectionModel()->getSelectedItem(), item) << what;
        EXPECT_EQ(view->getSelectionModel()->getSelectedIndex(), row) << what;
        EXPECT_EQ(view->getExpandedItemCount(), count) << what;
    }
    std::shared_ptr<TreeCell<std::string>> cell(const std::string& text)
    {
        for (const auto& node : view->lookupAll(".tree-cell"))
            if (auto found = std::dynamic_pointer_cast<TreeCell<std::string>>(node); found && found->isVisible() && found->getText() == text)
                return found;
        return nullptr;
    }
    std::shared_ptr<Item> root = std::make_shared<Item>("root"), a = std::make_shared<Item>("a"), b = std::make_shared<Item>("b"), a1 = std::make_shared<Item>("a1"), a2 = std::make_shared<Item>("a2");
    std::shared_ptr<TreeView<std::string>> view;
};

TEST_F(Trees, ExpandingAndSelection)
{
    EXPECT_FALSE(root->isLeaf());
    EXPECT_TRUE(b->isLeaf());
    expect(nullptr, -1, 1, "initial");
    std::string log;
    const auto watch = root->addEventHandler(Item::treeNotificationEvent(), [&](Item::TreeModificationEvent& event) {
        log += event.getTreeItem()->getValue() + (event.wasExpanded() ? "+" : event.wasCollapsed() ? "-" : event.wasRemoved() ? " lost" : "") + " ";
    });
    root->setExpanded(true);
    a->setExpanded(true);
    view->getSelectionModel()->select(a2);
    expect(a2, 3, 5, "a2");
    a->setExpanded(false);
    expect(a, 1, 3, "parent closed");
    a->setExpanded(true);
    view->getSelectionModel()->select(b);
    a->setExpanded(false);
    expect(b, 2, 3, "closed above");
    a->setExpanded(true);
    expect(b, 4, 5, "opened above");
    a->getChildren().remove(a1);
    expect(b, 3, 4, "removed above");
    view->getSelectionModel()->select(a);
    root->getChildren().remove(a);
    expect(root, 0, 2, "removed");
    EXPECT_EQ(a->getParent(), nullptr);
    view->getSelectionModel()->select(b);
    view->setShowRoot(false);
    expect(b, 0, 1, "without root");
    EXPECT_EQ(view->getRow(b), 0);
    EXPECT_EQ(view->getTreeItemLevel(b), 1);
    EXPECT_EQ(log, "root+ a+ a- a+ a- a+ a lost root lost ");
}

TEST_F(Trees, Keyboard)
{
    type(KeyCode::HOME);
    type(KeyCode::RIGHT); // opens
    expect(root, 0, 3, "right");
    type(KeyCode::RIGHT); // to the first child
    expect(a, 1, 3, "right again");
    type(KeyCode::RIGHT);
    type(KeyCode::DOWN);
    expect(a1, 2, 5, "down");
    type(KeyCode::LEFT); // to the parent
    expect(a, 1, 5, "left");
    type(KeyCode::LEFT); // closes
    expect(a, 1, 3, "left again");
    type(KeyCode::HOME);
    type(KeyCode::MULTIPLY);
    expect(root, 0, 5, "multiply");
    type(KeyCode::SUBTRACT);
    expect(root, 0, 1, "subtract");
}

TEST_F(Trees, MouseAndCells)
{
    const auto arrow = cell("root")->lookup(".tree-disclosure-node");
    click(*arrow);
    EXPECT_TRUE(root->isExpanded());
    expect(nullptr, -1, 3, "the arrow does not select");
    EXPECT_FALSE(cell("b")->lookup(".tree-disclosure-node")->isVisible());
    EXPECT_GT(cell("a")->lookup(".text")->getLayoutX(), cell("root")->lookup(".text")->getLayoutX() + 10);
    click(*cell("a"));
    click(*cell("a")); // a double click opens
    expect(a, 1, 5, "double click");
    b->setValue("renamed");
    frame();
    EXPECT_NE(cell("renamed"), nullptr);
    b->getChildren().add(std::make_shared<Item>("new"));
    frame();
    EXPECT_TRUE(cell("renamed")->lookup(".tree-disclosure-node")->isVisible());
}

TEST_F(Trees, TreeTable)
{
    auto table = std::make_shared<TreeTableView<std::string>>(root);
    auto name = std::make_shared<TreeTableColumn<std::string, std::string>>("Name");
    name->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->valueProperty(); });
    auto length = std::make_shared<TreeTableColumn<std::string, int>>("Length");
    length->setCellValueFactory([](auto& data) { return static_cast<int>(data.getValue()->getValue().size()); });
    table->getColumns().addAll(name, length);
    b->setValue("0b");
    show(std::make_shared<VBox>(table));
    table->requestFocus();
    const auto model = table->getSelectionModel();
    model->select(0);
    type(KeyCode::RIGHT);
    type(KeyCode::RIGHT);
    EXPECT_EQ(table->getExpandedItemCount(), 3);
    EXPECT_EQ(model->getSelectedItem(), a);
    EXPECT_EQ(table->getTreeItemLevel(a), 1);
    table->getSortOrder().add(name);
    EXPECT_EQ(root->getChildren().get(0), b);
    EXPECT_EQ(model->getSelectedIndex(), 2);
    EXPECT_EQ(model->getSelectedItem(), a);
    type(KeyCode::RIGHT);
    EXPECT_EQ(table->getExpandedItemCount(), 5);
    name->setSortType(cnaui::detail::TableSortType::DESCENDING);
    EXPECT_EQ(a->getChildren().get(0), a2); // all levels are sorted
    EXPECT_EQ(model->getSelectedIndex(), 1);
    type(KeyCode::HOME);
    type(KeyCode::LEFT);
    EXPECT_EQ(table->getExpandedItemCount(), 1);
    click(*table->lookup(".tree-disclosure-node"));
    EXPECT_EQ(table->getExpandedItemCount(), 5);
    EXPECT_TRUE(a->isExpanded());
    std::vector<std::string> texts;
    for (const auto& node : table->lookupAll(".tree-table-cell"))
        if (const auto cell = std::dynamic_pointer_cast<CellBase>(node); cell->isVisible() && !cell->isEmpty())
            texts.push_back(cell->getText());
    EXPECT_NE(std::ranges::find(texts, "0b"), texts.end());
    EXPECT_EQ(texts.size(), 10U);

    std::vector<std::shared_ptr<Label>> signs;
    table->setRowFactory([&](auto&) {
        auto row = std::make_shared<TreeTableRow<std::string>>();
        signs.push_back(std::make_shared<Label>("+"));
        row->setDisclosureNode(signs.back());
        return row;
    });
    frame();
    EXPECT_EQ(table->lookup(".tree-disclosure-node"), nullptr);
    EXPECT_TRUE(std::ranges::any_of(signs, [&](const auto& sign) { return sign->getScene() == table->getScene() && sign->isVisible(); }));
}

TEST(TreeItems, ParentProperty)
{
    using Entry = cnaui::scene::control::TreeItem<std::string>;
    auto first = std::make_shared<Entry>("first"), second = std::make_shared<Entry>("second"), leaf = std::make_shared<Entry>("leaf");
    int changes = 0;
    leaf->parentProperty().addListener([&](const auto&, Entry*, Entry*) { ++changes; });
    first->getChildren().add(leaf);
    EXPECT_EQ(leaf->getParent(), first);
    second->getChildren().add(leaf); // moves it
    EXPECT_EQ(leaf->getParent(), second);
    EXPECT_TRUE(first->getChildren().isEmpty());
    second.reset();
    EXPECT_EQ(leaf->getParent(), nullptr);
    EXPECT_GE(changes, 3);
}

// As measured in JavaFX 21: a root that is not shown is expanded, and a view whose root was expanded in this way has no
// focused row when it is first shown, so that the first Down takes the first row and not the second.
TEST_F(Trees, HiddenRootThatWasCollapsed)
{
    using Table = TreeTableView<std::string>;
    const auto tree = [] {
        auto top = std::make_shared<Item>("root"), first = std::make_shared<Item>("a");
        first->getChildren().add(std::make_shared<Item>("a1"));
        first->setExpanded(true);
        top->getChildren().addAll(first, std::make_shared<Item>("b"));
        return top;
    };
    auto collapsed = std::make_shared<TreeView<std::string>>(tree());
    EXPECT_EQ(collapsed->getFocusModel()->getFocusedIndex(), 0);
    collapsed->setShowRoot(false);
    EXPECT_TRUE(collapsed->getRoot()->isExpanded());
    EXPECT_EQ(collapsed->getExpandedItemCount(), 3);
    EXPECT_EQ(collapsed->getFocusModel()->getFocusedIndex(), 0); // not shown yet
    auto expandedRoot = tree();
    expandedRoot->setExpanded(true);
    auto expanded = std::make_shared<TreeView<std::string>>(expandedRoot);
    expanded->setShowRoot(false);
    auto table = std::make_shared<Table>(tree());
    table->getColumns().add(std::make_shared<TreeTableColumn<std::string, std::string>>("x"));
    table->setShowRoot(false);
    auto shownRoot = std::make_shared<TreeView<std::string>>(tree());
    show(std::make_shared<VBox>(collapsed, expanded, table, shownRoot));
    frame();
    EXPECT_EQ(collapsed->getFocusModel()->getFocusedIndex(), -1);
    EXPECT_EQ(expanded->getFocusModel()->getFocusedIndex(), 0);
    EXPECT_EQ(table->getFocusModel()->getFocusedIndex(), -1);
    EXPECT_EQ(shownRoot->getFocusModel()->getFocusedIndex(), 0);

    collapsed->requestFocus();
    type(KeyCode::DOWN);
    EXPECT_EQ(collapsed->getSelectionModel()->getSelectedIndex(), 0);
    type(KeyCode::DOWN);
    EXPECT_EQ(collapsed->getSelectionModel()->getSelectedIndex(), 1);
    expanded->requestFocus();
    type(KeyCode::DOWN);
    EXPECT_EQ(expanded->getSelectionModel()->getSelectedIndex(), 1);
    table->requestFocus();
    type(KeyCode::DOWN);
    EXPECT_EQ(table->getSelectionModel()->getSelectedIndex(), 0);

    // A root that comes later is expanded too, and the first row has the focus.
    auto later = tree();
    expanded->setRoot(later);
    EXPECT_TRUE(later->isExpanded());
    EXPECT_EQ(expanded->getFocusModel()->getFocusedIndex(), 0);
    frame();
    EXPECT_EQ(expanded->getFocusModel()->getFocusedIndex(), 0);
}
