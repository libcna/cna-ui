import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.HBox;
import javafx.stage.Stage;

public class ProbeTreeFocus extends Application {
    static TreeItem<String> root(boolean expanded) {
        TreeItem<String> root = new TreeItem<>("root");
        TreeItem<String> a = new TreeItem<>("a");
        a.getChildren().add(new TreeItem<>("a1"));
        a.setExpanded(true);
        root.getChildren().add(a);
        root.getChildren().add(new TreeItem<>("b"));
        root.setExpanded(expanded);
        return root;
    }
    @Override
    public void start(Stage stage) {
        // A: root not expanded, then hidden
        TreeView<String> a = new TreeView<>(root(false));
        System.out.println("A tree, collapsed root: " + a.getFocusModel().getFocusedIndex());
        a.setShowRoot(false);
        System.out.println("A   root hidden: " + a.getFocusModel().getFocusedIndex() + " rows " + a.getExpandedItemCount());
        TreeTableView<String> at = new TreeTableView<>(root(false));
        System.out.println("A tree table, collapsed root: " + at.getFocusModel().getFocusedIndex());
        at.setShowRoot(false);
        System.out.println("A   root hidden: " + at.getFocusModel().getFocusedIndex() + " rows " + at.getExpandedItemCount());
        // B: expanded root, then hidden
        TreeView<String> b = new TreeView<>(root(true));
        b.setShowRoot(false);
        System.out.println("B tree, expanded root hidden: " + b.getFocusModel().getFocusedIndex());
        // C: collapsed root shown, expanded later
        TreeView<String> c = new TreeView<>(root(false));
        c.getRoot().setExpanded(true);
        System.out.println("C tree, root expanded later: " + c.getFocusModel().getFocusedIndex());
        c.getRoot().setExpanded(false);
        System.out.println("C   collapsed again: " + c.getFocusModel().getFocusedIndex());
        // D: focus on a later row, an item before it expands and collapses
        TreeView<String> d = new TreeView<>(root(true));
        d.getFocusModel().focus(3);
        System.out.println("D focus on b: " + d.getFocusModel().getFocusedIndex() + " " + d.getFocusModel().getFocusedItem());
        d.getRoot().getChildren().get(0).setExpanded(false);
        System.out.println("D   a collapsed: " + d.getFocusModel().getFocusedIndex() + " " + d.getFocusModel().getFocusedItem());
        d.getRoot().getChildren().get(0).setExpanded(true);
        System.out.println("D   a expanded: " + d.getFocusModel().getFocusedIndex() + " " + d.getFocusModel().getFocusedItem());
        d.setShowRoot(false);
        System.out.println("D   root hidden: " + d.getFocusModel().getFocusedIndex() + " " + d.getFocusModel().getFocusedItem());
        d.setShowRoot(true);
        System.out.println("D   root shown: " + d.getFocusModel().getFocusedIndex() + " " + d.getFocusModel().getFocusedItem());
        // E: focus on the root, then hidden
        TreeView<String> e = new TreeView<>(root(true));
        e.getFocusModel().focus(0);
        e.setShowRoot(false);
        System.out.println("E focus on an expanded root that is hidden: " + e.getFocusModel().getFocusedIndex() + " " + e.getFocusModel().getFocusedItem());
        // F: a view without a root gets one
        TreeView<String> f = new TreeView<>();
        System.out.println("F no root: " + f.getFocusModel().getFocusedIndex());
        f.setRoot(root(true));
        System.out.println("F   root set: " + f.getFocusModel().getFocusedIndex());
        f.setShowRoot(false);
        f.setRoot(root(false));
        System.out.println("F   hidden, new collapsed root: " + f.getFocusModel().getFocusedIndex() + " rows " + f.getExpandedItemCount() + " expanded " + f.getRoot().isExpanded());
        Platform.exit();
    }
    public static void main(String[] args) { launch(args); }
}
