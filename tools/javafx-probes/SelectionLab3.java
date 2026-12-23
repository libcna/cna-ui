import javafx.application.Application;
import javafx.application.Platform;
import javafx.beans.property.ReadOnlyObjectWrapper;
import javafx.collections.FXCollections;
import javafx.collections.ListChangeListener;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

/** Selections of a tree and of a table, step by step. */
public class SelectionLab3 extends Application {
    static StringBuilder log = new StringBuilder();
    static void step(String name, Runnable action) {
        log.setLength(0);
        try { action.run(); } catch (Exception e) { log.append("!").append(e.getClass().getSimpleName()).append(' '); }
        System.out.println(name + ": " + (log.length() == 0 ? "nothing" : log.toString().trim()));
    }
    static String change(ListChangeListener.Change<?> c) {
        StringBuilder s = new StringBuilder();
        while (c.next()) {
            if (c.wasPermutated()) s.append("perm[").append(c.getFrom()).append(',').append(c.getTo()).append(")");
            else if (c.wasReplaced()) s.append("repl[").append(c.getFrom()).append(',').append(c.getTo()).append(")-").append(names(c.getRemoved())).append('+').append(names(c.getAddedSubList()));
            else if (c.wasRemoved()) s.append("rem@").append(c.getFrom()).append(names(c.getRemoved()));
            else if (c.wasAdded()) s.append("add[").append(c.getFrom()).append(',').append(c.getTo()).append(")").append(names(c.getAddedSubList()));
            else s.append("upd");
            s.append(';');
        }
        return s.toString();
    }
    static String name(Object o) {
        if (o instanceof TreeItem<?> t) return String.valueOf(t.getValue());
        if (o instanceof TablePosition<?, ?> p) return p.getRow() + "/" + (p.getTableColumn() == null ? "-" : p.getTableColumn().getText());
        return String.valueOf(o);
    }
    static String names(java.util.List<?> list) {
        StringBuilder s = new StringBuilder("[");
        for (Object o : list) s.append(s.length() > 1 ? ", " : "").append(name(o));
        return s.append("]").toString();
    }
    static TreeItem<String> item(String value, TreeItem<String>... children) {
        TreeItem<String> t = new TreeItem<>(value);
        t.getChildren().addAll(children);
        return t;
    }

    @Override public void start(Stage stage) {
        TreeItem<String> a1 = item("a1"), a2 = item("a2"), b1 = item("b1");
        TreeItem<String> a = item("a", a1, a2), b = item("b", b1), c = item("c");
        TreeItem<String> root = item("root", a, b, c);
        root.setExpanded(true);
        TreeView<String> tree = new TreeView<>(root);
        TableView<String> table = new TableView<>(FXCollections.observableArrayList("d", "b", "e", "a", "c"));
        TableColumn<String, String> first = new TableColumn<>("first"), second = new TableColumn<>("second");
        first.setCellValueFactory(x -> new ReadOnlyObjectWrapper<>(x.getValue()));
        second.setCellValueFactory(x -> new ReadOnlyObjectWrapper<>(x.getValue().toUpperCase()));
        table.getColumns().add(first);
        table.getColumns().add(second);
        stage.setScene(new Scene(new VBox(tree, table), 300, 500));
        stage.show();

        MultipleSelectionModel<TreeItem<String>> m = tree.getSelectionModel();
        m.selectedIndexProperty().addListener((o, x, y) -> log.append("index ").append(x).append("->").append(y).append(' '));
        m.selectedItemProperty().addListener((o, x, y) -> log.append("item ").append(name(x)).append("->").append(name(y)).append(' '));
        m.getSelectedIndices().addListener((ListChangeListener<Integer>) ch -> log.append("indices ").append(change(ch)).append(' '));
        m.getSelectedItems().addListener((ListChangeListener<TreeItem<String>>) ch -> log.append("items ").append(change(ch)).append(' '));
        tree.getFocusModel().focusedIndexProperty().addListener((o, x, y) -> log.append("focus ").append(x).append("->").append(y).append(' '));
        tree.expandedItemCountProperty().addListener((o, x, y) -> log.append("rows ").append(x).append("->").append(y).append(' '));
        Runnable state = () -> {
            StringBuilder rows = new StringBuilder();
            for (int i = 0; i < tree.getExpandedItemCount(); ++i) rows.append(i > 0 ? " " : "").append(tree.getTreeItem(i).getValue());
            System.out.println("state: index " + m.getSelectedIndex() + " item " + name(m.getSelectedItem()) + " indices " + m.getSelectedIndices() + " items " + names(m.getSelectedItems()) + " focus " + tree.getFocusModel().getFocusedIndex() + " rows [" + rows + "]");
        };
        System.out.println("# tree, single");
        state.run();
        step("select(2)", () -> m.select(2));
        step("expand a", () -> a.setExpanded(true));
        state.run();
        step("select(a2)", () -> m.select(a2));
        step("collapse a", () -> a.setExpanded(false));
        state.run();
        step("expand a again", () -> a.setExpanded(true));
        state.run();
        step("select(c)", () -> m.select(c));
        step("collapse a", () -> a.setExpanded(false));
        step("expand b", () -> b.setExpanded(true));
        state.run();
        step("add a child to a (collapsed)", () -> a.getChildren().add(item("a3")));
        step("add a child to b (expanded)", () -> b.getChildren().add(0, item("b0")));
        state.run();
        step("remove b0", () -> b.getChildren().remove(0));
        step("remove the selected c", () -> root.getChildren().remove(c));
        state.run();
        step("select(b1) remove b", () -> { m.select(b1); root.getChildren().remove(b); });
        state.run();
        step("add b back at 0", () -> root.getChildren().add(0, b));
        state.run();
        step("select(root) collapse root", () -> { m.select(root); root.setExpanded(false); });
        state.run();
        step("expand root", () -> root.setExpanded(true));
        step("select(4) hide the root", () -> { m.select(4); tree.setShowRoot(false); });
        state.run();
        step("show the root", () -> tree.setShowRoot(true));
        state.run();
        step("select(not in the tree)", () -> m.select(item("stranger")));
        step("select(a3) inside the collapsed a", () -> m.select(a.getChildren().get(2)));
        state.run();
        step("clearSelection", () -> m.clearSelection());
        step("getRow", () -> log.append(tree.getRow(root)).append(' ').append(tree.getRow(b)).append(' ').append(tree.getRow(b1)).append(' ').append(tree.getRow(a1)).append(' ').append(tree.getRow(item("x"))).append(' ').append(tree.getTreeItemLevel(b1)).append(' ').append(tree.getTreeItemLevel(root)).append(' ').append(tree.getTreeItem(99)).append(' ').append(tree.getTreeItem(-1)));
        System.out.println("# tree, multiple");
        m.setSelectionMode(SelectionMode.MULTIPLE);
        step("expand a, select 2 3 4", () -> { a.setExpanded(true); m.selectIndices(2, 3, 4); });
        state.run();
        step("collapse a", () -> a.setExpanded(false));
        state.run();
        step("expand a", () -> a.setExpanded(true));
        state.run();
        step("selectAll", () -> m.selectAll());
        step("collapse b", () -> b.setExpanded(false));
        state.run();
        step("new root", () -> { TreeItem<String> other = item("other", item("o1"), item("o2")); other.setExpanded(true); tree.setRoot(other); });
        state.run();
        step("select(1) no root", () -> { m.select(1); tree.setRoot(null); });
        state.run();

        System.out.println("# table rows");
        TableView.TableViewSelectionModel<String> t = table.getSelectionModel();
        t.selectedIndexProperty().addListener((o, x, y) -> log.append("index ").append(x).append("->").append(y).append(' '));
        t.selectedItemProperty().addListener((o, x, y) -> log.append("item ").append(x).append("->").append(y).append(' '));
        t.getSelectedIndices().addListener((ListChangeListener<Integer>) ch -> log.append("indices ").append(change(ch)).append(' '));
        t.getSelectedItems().addListener((ListChangeListener<String>) ch -> log.append("items ").append(change(ch)).append(' '));
        t.getSelectedCells().addListener((ListChangeListener<TablePosition>) ch -> log.append("cells ").append(change(ch)).append(' '));
        table.getFocusModel().focusedCellProperty().addListener((o, x, y) -> log.append("focus ").append(name(x)).append("->").append(name(y)).append(' '));
        Runnable ts = () -> System.out.println("state: index " + t.getSelectedIndex() + " item " + t.getSelectedItem() + " indices " + t.getSelectedIndices() + " items " + t.getSelectedItems() + " cells " + names(t.getSelectedCells()) + " focus " + name(table.getFocusModel().getFocusedCell()) + " rows " + table.getItems());
        ts.run();
        step("select(1)", () -> t.select(1));
        ts.run();
        step("select(e)", () -> t.select("e"));
        step("sort by first", () -> table.getSortOrder().add(first));
        ts.run();
        step("descending", () -> first.setSortType(TableColumn.SortType.DESCENDING));
        ts.run();
        step("no sort", () -> table.getSortOrder().clear());
        ts.run();
        step("add at 0", () -> table.getItems().add(0, "x"));
        step("remove the selected", () -> table.getItems().remove("e"));
        ts.run();
        step("clearSelection", () -> t.clearSelection());
        t.setSelectionMode(SelectionMode.MULTIPLE);
        step("selectIndices(0,2)", () -> t.selectIndices(0, 2));
        step("select(4)", () -> t.select(4));
        ts.run();
        step("sort by first", () -> table.getSortOrder().add(first));
        ts.run();
        step("clearAndSelect(1)", () -> t.clearAndSelect(1));
        step("selectRange(1,4)", () -> t.selectRange(1, 4));
        step("selectAll", () -> t.selectAll());
        step("clearSelection(2)", () -> t.clearSelection(2));
        ts.run();
        step("clearSelection", () -> t.clearSelection());

        System.out.println("# table cells");
        t.setCellSelectionEnabled(true);
        ts.run();
        step("select(1, second)", () -> t.select(1, second));
        ts.run();
        step("select(1, first)", () -> t.select(1, first));
        step("select(2)", () -> t.select(2));
        ts.run();
        step("isSelected", () -> log.append(t.isSelected(1, second)).append(' ').append(t.isSelected(1, first)).append(' ').append(t.isSelected(1)).append(' ').append(t.isSelected(2, first)).append(' ').append(t.isSelected(2)).append(' ').append(t.isSelected(1, null)).append(' ').append(t.isSelected(3, second)));
        step("clearSelection(1, second)", () -> t.clearSelection(1, second));
        step("clearAndSelect(3, second)", () -> t.clearAndSelect(3, second));
        ts.run();
        step("selectRange(0, first, 1, second)", () -> t.selectRange(0, first, 1, second));
        ts.run();
        step("selectRightCell", () -> t.selectRightCell());
        step("selectLeftCell", () -> t.selectLeftCell());
        step("selectBelowCell", () -> t.selectBelowCell());
        step("selectAboveCell", () -> t.selectAboveCell());
        ts.run();
        step("selectAll", () -> t.selectAll());
        ts.run();
        step("remove the second column", () -> table.getColumns().remove(second));
        ts.run();
        step("cells off", () -> t.setCellSelectionEnabled(false));
        ts.run();
        step("focus", () -> { table.getFocusModel().focus(2, first); log.append(name(table.getFocusModel().getFocusedCell())).append(' ').append(table.getFocusModel().getFocusedIndex()).append(' ').append(table.getFocusModel().isFocused(2, first)).append(' '); table.getFocusModel().focus(1); log.append(name(table.getFocusModel().getFocusedCell())); });
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
