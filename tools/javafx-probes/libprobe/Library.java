// SPDX-License-Identifier: MIT
// The JavaFX original of main.cpp, written for this project: a tree table, a control of its own, drag and drop
// between a list and a tree, the clipboard, a context menu, tooltips and a service. See docs/development/porting.md.
import javafx.application.Application;
import javafx.beans.property.IntegerProperty;
import javafx.beans.property.ReadOnlyObjectWrapper;
import javafx.beans.property.ReadOnlyStringWrapper;
import javafx.beans.property.SimpleIntegerProperty;
import javafx.collections.FXCollections;
import javafx.collections.ObservableList;
import javafx.concurrent.Service;
import javafx.concurrent.Task;
import javafx.geometry.Insets;
import javafx.geometry.Pos;
import javafx.scene.Scene;
import javafx.scene.control.Button;
import javafx.scene.control.ContextMenu;
import javafx.scene.control.Label;
import javafx.scene.control.ListCell;
import javafx.scene.control.ListView;
import javafx.scene.control.MenuItem;
import javafx.scene.control.ProgressBar;
import javafx.scene.control.SplitPane;
import javafx.scene.control.Tooltip;
import javafx.scene.control.TreeItem;
import javafx.scene.control.TreeTableCell;
import javafx.scene.control.TreeTableColumn;
import javafx.scene.control.TreeTableView;
import javafx.scene.input.Clipboard;
import javafx.scene.input.ClipboardContent;
import javafx.scene.input.Dragboard;
import javafx.scene.input.KeyCode;
import javafx.scene.input.KeyCodeCombination;
import javafx.scene.input.KeyCombination;
import javafx.scene.input.TransferMode;
import javafx.scene.layout.BorderPane;
import javafx.scene.layout.HBox;
import javafx.scene.layout.Priority;
import javafx.scene.layout.Region;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class Library extends Application {
    /** A shelf or a book; a shelf has no pages of its own. */
    public static class Entry {
        final String title;
        final int pages;

        Entry(String title, int pages) {
            this.title = title;
            this.pages = pages;
        }
    }

    /** A control of its own: a number in a rounded box that is as wide as it needs to be. */
    public static class Badge extends Region {
        private final Label label = new Label();
        private final IntegerProperty count = new SimpleIntegerProperty(this, "count", 0);

        public Badge() {
            getChildren().add(label);
            setStyle("-fx-background-color: steelblue; -fx-background-radius: 9;");
            label.setStyle("-fx-text-fill: white; -fx-font-weight: bold;");
            label.textProperty().bind(count.asString());
        }
        public IntegerProperty countProperty() { return count; }

        @Override
        protected double computePrefWidth(double height) { return Math.max(18, label.prefWidth(-1) + 10); }
        @Override
        protected double computePrefHeight(double width) { return 18; }
        @Override
        protected void layoutChildren() {
            double w = label.prefWidth(-1), h = label.prefHeight(-1);
            label.resizeRelocate((getWidth() - w) / 2, (getHeight() - h) / 2, w, h);
        }
    }

    private final TreeItem<Entry> root = new TreeItem<>(new Entry("Library", 0));
    private final ObservableList<String> inbox = FXCollections.observableArrayList("Dune (604)", "Emma (474)", "Ulysses (730)");
    private final IntegerProperty books = new SimpleIntegerProperty(0);
    private final Label status = new Label("Drag a book from the inbox onto a shelf.");

    private TreeItem<Entry> shelf(String title, Entry... entries) {
        TreeItem<Entry> item = new TreeItem<>(new Entry(title, 0));
        for (Entry entry : entries)
            item.getChildren().add(new TreeItem<>(entry));
        item.setExpanded(true);
        return item;
    }
    private static int pagesOf(TreeItem<Entry> item) {
        int sum = item.getValue().pages;
        for (TreeItem<Entry> child : item.getChildren())
            sum += pagesOf(child);
        return sum;
    }
    private void count() {
        int sum = 0;
        for (TreeItem<Entry> each : root.getChildren())
            sum += each.getChildren().size();
        books.set(sum);
    }

    @Override
    public void start(Stage stage) {
        root.getChildren().add(shelf("Novels", new Entry("Middlemarch", 880), new Entry("Persuasion", 249)));
        root.getChildren().add(shelf("Science", new Entry("Cosmos", 365)));
        root.getChildren().add(shelf("Empty shelf"));
        count();

        // The tree table: a shelf shows the pages of all its books.
        TreeTableView<Entry> table = new TreeTableView<>(root);
        System.out.println("created: " + table.getFocusModel().getFocusedIndex());
        table.getFocusModel().focusedIndexProperty().addListener((o, a, b) -> { System.out.println("focused index " + a + " -> " + b); if (System.getProperty("trace") != null) new Exception().printStackTrace(System.out); });
        table.focusedProperty().addListener((o, a, b) -> System.out.println("table focused " + b));
        table.getSelectionModel().selectedIndexProperty().addListener((o, a, b) -> System.out.println("selected index " + a + " -> " + b));
        table.setShowRoot(false);
        System.out.println("root hidden: " + table.getFocusModel().getFocusedIndex());
        TreeTableColumn<Entry, String> title = new TreeTableColumn<>("Title");
        title.setCellValueFactory(data -> new ReadOnlyStringWrapper(data.getValue().getValue().title));
        title.setPrefWidth(220);
        TreeTableColumn<Entry, Number> pages = new TreeTableColumn<>("Pages");
        pages.setCellValueFactory(data -> new ReadOnlyObjectWrapper<>(pagesOf(data.getValue())));
        pages.setCellFactory(column -> new TreeTableCell<>() {
            @Override
            protected void updateItem(Number item, boolean empty) {
                super.updateItem(item, empty);
                setText(empty || item == null ? null : String.format("%,d", item.intValue()));
                setAlignment(Pos.CENTER_RIGHT);
            }
        });
        table.getColumns().add(title);
        table.getColumns().add(pages);

        // A row takes a book that is dropped on it; a book goes to the shelf of the row.
        table.setRowFactory(view -> {
            javafx.scene.control.TreeTableRow<Entry> row = new javafx.scene.control.TreeTableRow<>();
            row.setOnDragOver(event -> {
                if (event.getDragboard().hasString() && !row.isEmpty())
                    event.acceptTransferModes(TransferMode.MOVE);
                event.consume();
            });
            row.setOnDragDropped(event -> {
                String text = event.getDragboard().getString();
                TreeItem<Entry> target = row.getTreeItem().getParent() == root ? row.getTreeItem() : row.getTreeItem().getParent();
                int open = text.lastIndexOf('(');
                target.getChildren().add(new TreeItem<>(new Entry(text.substring(0, open).trim(), Integer.parseInt(text.substring(open + 1, text.length() - 1)))));
                target.setExpanded(true);
                inbox.remove(text);
                count();
                table.refresh();
                status.setText(text + " is on the shelf " + target.getValue().title + ".");
                event.setDropCompleted(true);
                event.consume();
            });
            return row;
        });

        // The inbox: cells with a tooltip that can be dragged.
        ListView<String> list = new ListView<>(inbox);
        list.setPlaceholder(new Label("The inbox is empty."));
        list.setCellFactory(view -> {
            ListCell<String> cell = new ListCell<>() {
                @Override
                protected void updateItem(String item, boolean empty) {
                    super.updateItem(item, empty);
                    setText(empty ? null : item);
                    setTooltip(empty ? null : new Tooltip("Drag " + item + " onto a shelf"));
                }
            };
            cell.setOnDragDetected(event -> {
                if (cell.isEmpty())
                    return;
                Dragboard board = cell.startDragAndDrop(TransferMode.MOVE);
                ClipboardContent content = new ClipboardContent();
                content.putString(cell.getItem());
                board.setContent(content);
                event.consume();
            });
            return cell;
        });

        // The clipboard: copy the selected title, paste a new book into the inbox.
        MenuItem copy = new MenuItem("Copy the title");
        copy.setAccelerator(new KeyCodeCombination(KeyCode.C, KeyCombination.SHORTCUT_DOWN));
        copy.setOnAction(event -> {
            TreeItem<Entry> selected = table.getSelectionModel().getSelectedItem();
            if (selected == null)
                return;
            ClipboardContent content = new ClipboardContent();
            content.putString(selected.getValue().title);
            Clipboard.getSystemClipboard().setContent(content);
            status.setText("Copied " + selected.getValue().title + ".");
        });
        MenuItem remove = new MenuItem("Remove");
        remove.setOnAction(event -> {
            TreeItem<Entry> selected = table.getSelectionModel().getSelectedItem();
            if (selected != null && selected.getParent() != root) {
                selected.getParent().getChildren().remove(selected);
                count();
                table.refresh();
            }
        });
        table.setContextMenu(new ContextMenu(copy, remove));
        Button paste = new Button("Paste as a book");
        paste.setOnAction(event -> {
            Clipboard clipboard = Clipboard.getSystemClipboard();
            if (clipboard.hasString())
                inbox.add(clipboard.getString() + " (100)");
        });

        // A service that can be started again counts the pages in the background.
        Service<Integer> counter = new Service<>() {
            @Override
            protected Task<Integer> createTask() {
                int total = pagesOf(root);
                return new Task<>() {
                    @Override
                    protected Integer call() throws Exception {
                        for (int i = 1; i <= 10; ++i) {
                            Thread.sleep(60);
                            updateProgress(i, 10);
                        }
                        return total;
                    }
                };
            }
        };
        ProgressBar progress = new ProgressBar();
        progress.progressProperty().bind(counter.progressProperty());
        progress.visibleProperty().bind(counter.runningProperty());
        Button count = new Button("Count the pages");
        count.disableProperty().bind(counter.runningProperty());
        count.setOnAction(event -> counter.restart());
        counter.setOnSucceeded(event -> status.setText(String.format("%,d pages in %d books.", counter.getValue(), books.get())));

        Badge badge = new Badge();
        badge.countProperty().bind(books);
        Region gap = new Region();
        HBox.setHgrow(gap, Priority.ALWAYS);
        HBox bottom = new HBox(8, new Label("Books"), badge, count, progress, gap, paste);
        bottom.setAlignment(Pos.CENTER_LEFT);
        VBox south = new VBox(6, bottom, status);
        south.setPadding(new Insets(8));

        SplitPane split = new SplitPane(table, list);
        split.setDividerPositions(0.65);
        BorderPane pane = new BorderPane(split, null, null, south, null);
        stage.setTitle("Library");
        stage.setScene(new Scene(pane, 720, 400));
        stage.show();
        System.out.println("shown: " + table.getFocusModel().getFocusedIndex() + " owner " + stage.getScene().getFocusOwner());
        javafx.application.Platform.runLater(() -> System.out.println("later: " + table.getFocusModel().getFocusedIndex() + " owner " + stage.getScene().getFocusOwner()));
    }

    public static void main(String[] args) {
        launch(args);
    }
}
