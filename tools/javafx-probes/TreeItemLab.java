import javafx.event.EventType;
import javafx.scene.control.TreeItem;
import java.util.*;

/** The events of tree items: what is reported where, step by step. No toolkit is needed. */
public class TreeItemLab {
    static StringBuilder log = new StringBuilder();
    static void step(String name, Runnable action) {
        log.setLength(0);
        try { action.run(); } catch (Exception e) { log.append("!").append(e.getClass().getSimpleName()).append(' '); }
        System.out.println(name + ": " + (log.length() == 0 ? "nothing" : log.toString().trim()));
    }
    static String name(TreeItem<String> t) { return t == null ? "null" : t.getValue(); }
    static String names(List<? extends TreeItem<String>> all) { StringBuilder s = new StringBuilder("["); for (TreeItem<String> t : all) s.append(s.length() > 1 ? ", " : "").append(name(t)); return s.append("]").toString(); }
    static String kind(EventType<?> type) {
        if (type == TreeItem.branchExpandedEvent()) return "expanded";
        if (type == TreeItem.branchCollapsedEvent()) return "collapsed";
        if (type == TreeItem.childrenModificationEvent()) return "children";
        if (type == TreeItem.valueChangedEvent()) return "value";
        if (type == TreeItem.graphicChangedEvent()) return "graphic";
        if (type == TreeItem.expandedItemCountChangeEvent()) return "count";
        if (type == TreeItem.treeNotificationEvent()) return "notification";
        return type.getName();
    }
    static void watch(String tag, TreeItem<String> item) {
        item.addEventHandler(TreeItem.<String>treeNotificationEvent(), e -> {
            log.append(tag).append(':').append(kind(e.getEventType())).append('(').append(name(e.getTreeItem())).append(" from ").append(name(e.getSource()));
            if (e.wasAdded()) log.append(" +").append(names(e.getAddedChildren()));
            if (e.wasRemoved()) log.append(" -").append(names(e.getRemovedChildren()));
            if (e.wasPermutated()) log.append(" perm");
            if (e.wasExpanded()) log.append(" exp");
            if (e.wasCollapsed()) log.append(" col");
            if (e.getNewValue() != null) log.append(" new ").append(e.getNewValue());
            log.append(") ");
        });
    }
    @SafeVarargs static TreeItem<String> item(String value, TreeItem<String>... children) { TreeItem<String> t = new TreeItem<>(value); t.getChildren().addAll(children); return t; }

    public static void main(String[] args) {
        TreeItem<String> a1 = item("a1"), a2 = item("a2"), b1 = item("b1");
        TreeItem<String> a = item("a", a1, a2), b = item("b", b1), c = item("c");
        TreeItem<String> root = item("root", a, b, c);
        watch("root", root); watch("a", a); watch("a1", a1);
        a.expandedProperty().addListener((o, x, y) -> log.append("a.expanded ").append(y).append(' '));
        a.leafProperty().addListener((o, x, y) -> log.append("a.leaf ").append(y).append(' '));
        c.leafProperty().addListener((o, x, y) -> log.append("c.leaf ").append(y).append(' '));
        a1.parentProperty().addListener((o, x, y) -> log.append("a1.parent ").append(name(x)).append("->").append(name(y)).append(' '));
        System.out.println("state: leaf " + root.isLeaf() + " " + a.isLeaf() + " " + c.isLeaf() + " expanded " + root.isExpanded() + " parent " + name(a1.getParent()) + " " + name(root.getParent()) + " siblings " + name(a.nextSibling()) + " " + name(a.previousSibling()) + " " + name(c.nextSibling()) + " " + name(b.previousSibling()) + " " + name(root.nextSibling()) + " " + name(a2.nextSibling(a1)) + " " + name(a.nextSibling(b)) + " " + name(a.previousSibling(b)));
        step("expand root", () -> root.setExpanded(true));
        step("expand a", () -> a.setExpanded(true));
        step("expand a again", () -> a.setExpanded(true));
        step("collapse a", () -> a.setExpanded(false));
        step("expand c (a leaf)", () -> c.setExpanded(true));
        step("collapse c", () -> c.setExpanded(false));
        step("value of a1", () -> a1.setValue("A1"));
        step("same value", () -> a1.setValue("A1"));
        step("value back", () -> a1.setValue("a1"));
        step("add to a", () -> a.getChildren().add(item("a3")));
        step("add two to c", () -> c.getChildren().addAll(item("c1"), item("c2")));
        step("remove a2", () -> a.getChildren().remove(a2));
        step("set in a", () -> a.getChildren().set(0, item("new")));
        step("put a1 back at 0", () -> a.getChildren().add(0, a1));
        step("move a1 to b", () -> b.getChildren().add(a1));
        System.out.println("state: a " + names(a.getChildren()) + " b " + names(b.getChildren()) + " parent of a1 " + name(a1.getParent()));
        step("add a1 to b twice", () -> b.getChildren().add(a1));
        System.out.println("state: b " + names(b.getChildren()));
        step("sort a", () -> { a.getChildren().setAll(item("z"), item("m"), item("k")); log.append("| "); a.getChildren().sort(Comparator.comparing(TreeItem::getValue)); });
        step("clear a", () -> a.getChildren().clear());
        step("remove a from root", () -> root.getChildren().remove(a));
        step("change the removed a", () -> { a.getChildren().add(item("late")); a.setExpanded(true); });
        step("graphic", () -> b.setGraphic(new javafx.scene.shape.Rectangle(1, 1)));
        step("setAll in root", () -> root.getChildren().setAll(item("x"), item("y")));
        System.out.println("state: parent of b " + name(b.getParent()) + " parent of c " + name(c.getParent()) + " leaf root " + root.isLeaf());
        step("clear root", () -> root.getChildren().clear());
        System.out.println("state: leaf root " + root.isLeaf() + " expanded " + root.isExpanded());
        TreeItem<String> counted = item("r", item("p", item("p1"), item("p2")), item("q"));
        System.out.println("toString: " + counted + " | " + item(null));
    }
}
