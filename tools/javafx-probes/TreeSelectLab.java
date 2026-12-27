// SPDX-License-Identifier: MIT
// JavaFX 21: the selected item, selected index, focus, rows and expanded item count of a TreeView as branches collapse, expand, come
// and go.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.TreeItem;
import javafx.scene.control.TreeView;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class TreeSelectLab extends Application {
    static TreeView<String> t;
    static TreeItem<String> root, a, a1, a2, b, b1, c;

    static void s(String what, Runnable r) {
        try {
            r.run();
            t.getScene().getRoot().applyCss();
            t.getScene().getRoot().layout();
        } catch (Exception e) {
            System.out.println(what + " -> " + e.getClass().getSimpleName() + ": " + e.getMessage());
            return;
        }
        TreeItem<String> sel = t.getSelectionModel().getSelectedItem();
        TreeItem<String> foc = t.getFocusModel().getFocusedItem();
        System.out.println(what + " -> selected " + t.getSelectionModel().getSelectedIndex() + " " + (sel == null ? "null" : sel.getValue()) + ", focused "
                + t.getFocusModel().getFocusedIndex() + " " + (foc == null ? "null" : foc.getValue()) + ", rows " + t.getExpandedItemCount() + ", row(a2) " + t.getRow(a2)
                + ", row(b1) " + t.getRow(b1) + ", level(a2) " + t.getTreeItemLevel(a2));
    }

    static TreeItem<String> item(String v, TreeItem<String>... children) {
        TreeItem<String> i = new TreeItem<>(v);
        i.getChildren().addAll(children);
        i.setExpanded(true);
        return i;
    }

    @Override
    public void start(Stage stage) {
        a1 = item("a1");
        a2 = item("a2");
        a = item("a", a1, a2);
        b1 = item("b1");
        b = item("b", b1);
        c = item("c");
        root = item("root", a, b, c);
        t = new TreeView<>(root);
        stage.setScene(new Scene(new VBox(t), 300, 400));
        stage.show();
        Platform.runLater(() -> {
            s("made", () -> {});
            s("select a2", () -> t.getSelectionModel().select(a2));
            s("collapse a", () -> a.setExpanded(false));
            s("expand a", () -> a.setExpanded(true));
            s("select b1, collapse root", () -> { t.getSelectionModel().select(b1); root.setExpanded(false); });
            s("expand root", () -> root.setExpanded(true));
            s("select c, remove a", () -> { t.getSelectionModel().select(c); root.getChildren().remove(a); });
            s("add a back at 0", () -> root.getChildren().add(0, a));
            s("select b1, remove b", () -> { t.getSelectionModel().select(b1); root.getChildren().remove(b); });
            s("select a1, a.getChildren().clear()", () -> { t.getSelectionModel().select(a1); a.getChildren().clear(); });
            s("setShowRoot(false)", () -> t.setShowRoot(false));
            s("select(0)", () -> t.getSelectionModel().select(0));
            s("setRoot(null)", () -> t.setRoot(null));
            Platform.exit();
        });
    }
}
