// SPDX-License-Identifier: MIT
// Library.java in this directory, ported to CNAUI. The statements are in the same order as in the original, so the
// two files can be read next to each other. docs/development/porting.md explains the differences.
#include <algorithm>
#include <chrono>
#include <thread>

#include <CNAUI/application/Application.hpp>
#include <CNAUI/beans/binding/Bindings.hpp>
#include <CNAUI/beans/property/IntegerProperty.hpp>
#include <CNAUI/beans/property/ReadOnlyObjectWrapper.hpp>
#include <CNAUI/beans/property/ReadOnlyStringWrapper.hpp>
#include <CNAUI/beans/property/SimpleIntegerProperty.hpp>
#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/collections/ObservableList.hpp>
#include <CNAUI/concurrent/Service.hpp>
#include <CNAUI/concurrent/Task.hpp>
#include <CNAUI/geometry/Insets.hpp>
#include <CNAUI/geometry/Pos.hpp>
#include <CNAUI/scene/Scene.hpp>
#include <CNAUI/scene/control/Button.hpp>
#include <CNAUI/scene/control/ContextMenu.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/control/ListCell.hpp>
#include <CNAUI/scene/control/ListView.hpp>
#include <CNAUI/scene/control/MenuItem.hpp>
#include <CNAUI/scene/control/ProgressBar.hpp>
#include <CNAUI/scene/control/SplitPane.hpp>
#include <CNAUI/scene/control/Tooltip.hpp>
#include <CNAUI/scene/control/TreeItem.hpp>
#include <CNAUI/scene/control/TreeTableCell.hpp>
#include <CNAUI/scene/control/TreeTableColumn.hpp>
#include <CNAUI/scene/control/TreeTableRow.hpp>
#include <CNAUI/scene/control/TreeTableView.hpp>
#include <CNAUI/scene/input/Clipboard.hpp>
#include <CNAUI/scene/input/ClipboardContent.hpp>
#include <CNAUI/scene/input/Dragboard.hpp>
#include <CNAUI/scene/input/KeyCode.hpp>
#include <CNAUI/scene/input/KeyCodeCombination.hpp>
#include <CNAUI/scene/input/KeyCombination.hpp>
#include <CNAUI/scene/input/TransferMode.hpp>
#include <CNAUI/scene/layout/BorderPane.hpp>
#include <CNAUI/scene/layout/HBox.hpp>
#include <CNAUI/scene/layout/Priority.hpp>
#include <CNAUI/scene/layout/Region.hpp>
#include <CNAUI/scene/layout/VBox.hpp>
#include <CNAUI/stage/Stage.hpp>

using namespace cnaui::application;
using namespace cnaui::beans::binding;
using namespace cnaui::beans::property;
using namespace cnaui::collections;
using namespace cnaui::concurrent;
using namespace cnaui::geometry;
using namespace cnaui::scene;
using namespace cnaui::scene::control;
using namespace cnaui::scene::input;
using namespace cnaui::scene::layout;
using namespace cnaui::stage;

/// A shelf or a book; a shelf has no pages of its own.
struct Entry
{
    std::string title;
    int pages;
};
// Java objects are references; in C++ the entries are shared.
using EntryPtr = std::shared_ptr<Entry>;
using EntryItem = std::shared_ptr<TreeItem<EntryPtr>>;

/// A control of its own: a number in a rounded box that is as wide as it needs to be.
class Badge : public Region
{
    std::shared_ptr<Label> label = std::make_shared<Label>();
    SimpleIntegerProperty count{this, "count", 0};

public:
    Badge()
    {
        getChildren().add(label);
        setStyle("-fx-background-color: steelblue; -fx-background-radius: 9;");
        label->setStyle("-fx-text-fill: white; -fx-font-weight: bold;");
        label->textProperty().bind(count.asString());
    }
    IntegerProperty& countProperty() { return count; }

protected:
    double computePrefWidth(double) const override { return std::max(18.0, label->prefWidth(-1) + 10); }
    double computePrefHeight(double) const override { return 18; }
    void layoutChildren() override
    {
        double w = label->prefWidth(-1), h = label->prefHeight(-1);
        label->resizeRelocate((getWidth() - w) / 2, (getHeight() - h) / 2, w, h);
    }
};

class Library : public Application
{
    EntryItem root = std::make_shared<TreeItem<EntryPtr>>(std::make_shared<Entry>("Library", 0));
    std::shared_ptr<ObservableList<std::string>> inbox = FXCollections::observableArrayList("Dune (604)", "Emma (474)", "Ulysses (730)");
    SimpleIntegerProperty books{0};
    std::shared_ptr<Label> status = std::make_shared<Label>("Drag a book from the inbox onto a shelf.");

    static EntryItem shelf(const std::string& title, std::initializer_list<Entry> entries = {})
    {
        EntryItem item = std::make_shared<TreeItem<EntryPtr>>(std::make_shared<Entry>(title, 0));
        for (const Entry& entry : entries)
            item->getChildren().add(std::make_shared<TreeItem<EntryPtr>>(std::make_shared<Entry>(entry)));
        item->setExpanded(true);
        return item;
    }
    static int pagesOf(const EntryItem& item)
    {
        int sum = item->getValue()->pages;
        for (const EntryItem& child : item->getChildren())
            sum += pagesOf(child);
        return sum;
    }
    void count()
    {
        int sum = 0;
        for (const EntryItem& each : root->getChildren())
            sum += each->getChildren().size();
        books.set(sum);
    }
    /// String.format("%,d", number)
    static std::string grouped(int number)
    {
        std::string digits = std::to_string(number);
        for (int at = static_cast<int>(digits.size()) - 3; at > 0; at -= 3)
            digits.insert(static_cast<std::size_t>(at), ",");
        return digits;
    }

public:
    void start(Stage& stage) override
    {
        root->getChildren().add(shelf("Novels", {{"Middlemarch", 880}, {"Persuasion", 249}}));
        root->getChildren().add(shelf("Science", {{"Cosmos", 365}}));
        root->getChildren().add(shelf("Empty shelf"));
        count();

        // The tree table: a shelf shows the pages of all its books.
        auto table = std::make_shared<TreeTableView<EntryPtr>>(root);
        table->setShowRoot(false);
        auto title = std::make_shared<TreeTableColumn<EntryPtr, std::string>>("Title");
        title->setCellValueFactory([](auto& data) { return data.getValue()->getValue()->title; });
        title->setPrefWidth(220);
        auto pages = std::make_shared<TreeTableColumn<EntryPtr, int>>("Pages");
        pages->setCellValueFactory([](auto& data) { return pagesOf(data.getValue()); });
        class PagesCell : public TreeTableCell<EntryPtr, int>
        {
        protected:
            void updateItem(const int& item, bool empty) override
            {
                TreeTableCell::updateItem(item, empty);
                setText(empty ? "" : grouped(item));
                setAlignment(Pos::CENTER_RIGHT);
            }
        };
        pages->setCellFactory([](auto&) { return std::make_shared<PagesCell>(); });
        table->getColumns().add(title);
        table->getColumns().add(pages);

        // A row takes a book that is dropped on it; a book goes to the shelf of the row.
        table->setRowFactory([=, this](auto&) {
            auto row = std::make_shared<TreeTableRow<EntryPtr>>();
            row->setOnDragOver([row = row.get()](DragEvent& event) {
                if (event.getDragboard().hasString() && !row->isEmpty())
                    event.acceptTransferModes(TransferMode::MOVE);
                event.consume();
            });
            row->setOnDragDropped([=, this, row = row.get()](DragEvent& event) {
                std::string text = event.getDragboard().getString();
                EntryItem target = row->getTreeItem()->getParent() == root ? row->getTreeItem() : row->getTreeItem()->getParent();
                auto open = text.rfind('(');
                target->getChildren().add(std::make_shared<TreeItem<EntryPtr>>(std::make_shared<Entry>(trim(text.substr(0, open)), std::stoi(text.substr(open + 1, text.size() - open - 2)))));
                target->setExpanded(true);
                inbox->remove(text);
                count();
                table->refresh();
                status->setText(text + " is on the shelf " + target->getValue()->title + ".");
                event.setDropCompleted(true);
                event.consume();
            });
            return row;
        });

        // The inbox: cells with a tooltip that can be dragged.
        auto list = std::make_shared<ListView<std::string>>(inbox);
        list->setPlaceholder(std::make_shared<Label>("The inbox is empty."));
        class InboxCell : public ListCell<std::string>
        {
        protected:
            void updateItem(const std::string& item, bool empty) override
            {
                ListCell::updateItem(item, empty);
                setText(empty ? "" : item);
                setTooltip(empty ? nullptr : std::make_shared<Tooltip>("Drag " + item + " onto a shelf"));
            }
        };
        list->setCellFactory([](auto&) {
            auto cell = std::make_shared<InboxCell>();
            cell->setOnDragDetected([cell = cell.get()](MouseEvent& event) {
                if (cell->isEmpty())
                    return;
                Dragboard& board = cell->startDragAndDrop(TransferMode::MOVE);
                ClipboardContent content;
                content.putString(cell->getItem());
                board.setContent(content);
                event.consume();
            });
            return cell;
        });

        // The clipboard: copy the selected title, paste a new book into the inbox.
        auto copy = std::make_shared<MenuItem>("Copy the title");
        copy->setAccelerator(KeyCodeCombination(KeyCode::C, KeyCombination::SHORTCUT_DOWN));
        copy->setOnAction([=, this] {
            EntryItem selected = table->getSelectionModel()->getSelectedItem();
            if (selected == nullptr)
                return;
            ClipboardContent content;
            content.putString(selected->getValue()->title);
            Clipboard::getSystemClipboard().setContent(content);
            status->setText("Copied " + selected->getValue()->title + ".");
        });
        auto remove = std::make_shared<MenuItem>("Remove");
        remove->setOnAction([=, this] {
            EntryItem selected = table->getSelectionModel()->getSelectedItem();
            if (selected != nullptr && selected->getParent() != root)
            {
                selected->getParent()->getChildren().remove(selected);
                count();
                table->refresh();
            }
        });
        table->setContextMenu(std::make_shared<ContextMenu>(copy, remove));
        auto paste = std::make_shared<Button>("Paste as a book");
        paste->setOnAction([this] {
            Clipboard& clipboard = Clipboard::getSystemClipboard();
            if (clipboard.hasString())
                inbox->add(clipboard.getString() + " (100)");
        });

        // A service that can be started again counts the pages in the background.
        class Counting : public Task<int>
        {
        public:
            explicit Counting(int total) : total_(total) {}

        protected:
            int call() override
            {
                for (int i = 1; i <= 10; ++i)
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(60));
                    updateProgress(i, 10);
                }
                return total_;
            }

        private:
            int total_;
        };
        class Counter : public Service<int>
        {
        public:
            explicit Counter(EntryItem root) : root_(std::move(root)) {}

        protected:
            std::shared_ptr<Task<int>> createTask() override { return std::make_shared<Counting>(pagesOf(root_)); }

        private:
            EntryItem root_;
        };
        auto counter = std::make_shared<Counter>(root);
        auto progress = std::make_shared<ProgressBar>();
        progress->progressProperty().bind(counter->progressProperty());
        progress->visibleProperty().bind(counter->runningProperty());
        auto countButton = std::make_shared<Button>("Count the pages"); // "count" is the method above
        countButton->disableProperty().bind(counter->runningProperty());
        countButton->setOnAction([=] { counter->restart(); });
        counter->setOnSucceeded([this, counter = counter.get()] { status->setText(grouped(counter->getValue()) + " pages in " + std::to_string(books.get()) + " books."); });

        auto badge = std::make_shared<Badge>();
        badge->countProperty().bind(books);
        auto gap = std::make_shared<Region>();
        HBox::setHgrow(gap, Priority::ALWAYS);
        auto bottom = std::make_shared<HBox>(8, std::make_shared<Label>("Books"), badge, countButton, progress, gap, paste);
        bottom->setAlignment(Pos::CENTER_LEFT);
        auto south = std::make_shared<VBox>(6, bottom, status);
        south->setPadding(Insets(8));

        auto split = std::make_shared<SplitPane>(table, list);
        split->setDividerPositions(0.65);
        auto pane = std::make_shared<BorderPane>(split, nullptr, nullptr, south, nullptr);
        stage.setTitle("Library");
        stage.setScene(std::make_shared<Scene>(pane, 720, 400));
        stage.show();
    }

private:
    static std::string trim(std::string text)
    {
        text.erase(text.find_last_not_of(' ') + 1);
        return text;
    }
};

int main(int argc, char** argv)
{
    return Application::launch<Library>(argc, argv);
}
