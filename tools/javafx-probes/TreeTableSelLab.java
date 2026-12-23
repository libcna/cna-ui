import javafx.application.Application;
import javafx.application.Platform;
import javafx.beans.property.ReadOnlyObjectWrapper;
import javafx.collections.FXCollections;
import javafx.collections.ListChangeListener;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

/** The selection of a tree table, step by step, as SelectionLab3 does it for a tree. */
public class TreeTableSelLab extends Application {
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
        TreeTableView<String> tree = new TreeTableView<>(root);
        TreeTableColumn<String, String> first = new TreeTableColumn<>("first");
        first.setCellValueFactory(x -> new ReadOnlyObjectWrapper<>(x.getValue().getValue()));
        tree.getColumns().add(first);
        stage.setScene(new Scene(new VBox(tree), 300, 500));
        stage.show();

        TreeTableView.TreeTableViewSelectionModel<String> m = tree.getSelectionModel();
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

        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
