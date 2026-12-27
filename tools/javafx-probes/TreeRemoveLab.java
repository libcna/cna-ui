// SPDX-License-Identifier: MIT
// JavaFX 21: where the selection and focus of a TreeView go when items are removed around the selected item, each case on a fresh
// tree root(a(a1, a2), b(b1), c).

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.TreeItem;
import javafx.scene.control.TreeView;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;
import java.util.Map;
import java.util.function.Consumer;

public class TreeRemoveLab extends Application {
    static VBox box = new VBox();

    static TreeItem<String> item(String v, TreeItem<String>... children) {
        TreeItem<String> i = new TreeItem<>(v);
        i.getChildren().addAll(children);
        i.setExpanded(true);
        return i;
    }

    static void run(String what, String select, Consumer<Map<String, TreeItem<String>>> op) {
        TreeItem<String> a1 = item("a1"), a2 = item("a2"), a = item("a", a1, a2), b1 = item("b1"), b = item("b", b1), c = item("c"), root = item("root", a, b, c);
        Map<String, TreeItem<String>> m = Map.of("a1", a1, "a2", a2, "a", a, "b1", b1, "b", b, "c", c, "root", root);
        TreeView<String> t = new TreeView<>(root);
        box.getChildren().setAll(t);
        box.applyCss();
        box.layout();
        t.getSelectionModel().select(m.get(select));
        op.accept(m);
        box.applyCss();
        box.layout();
        TreeItem<String> sel = t.getSelectionModel().getSelectedItem();
        TreeItem<String> foc = t.getFocusModel().getFocusedItem();
        System.out.println(what + " -> selected " + t.getSelectionModel().getSelectedIndex() + " " + (sel == null ? "null" : sel.getValue()) + ", focused "
                + t.getFocusModel().getFocusedIndex() + " " + (foc == null ? "null" : foc.getValue()));
    }

    @Override
    public void start(Stage stage) {
        stage.setScene(new Scene(box, 300, 400));
        stage.show();
        Platform.runLater(() -> {
            run("select b1, remove b", "b1", m -> m.get("root").getChildren().remove(m.get("b")));
            run("select b1, remove b1", "b1", m -> m.get("b").getChildren().remove(m.get("b1")));
            run("select a1, clear a's children", "a1", m -> m.get("a").getChildren().clear());
            run("select a2, remove a1", "a2", m -> m.get("a").getChildren().remove(m.get("a1")));
            run("select a1, remove a2", "a1", m -> m.get("a").getChildren().remove(m.get("a2")));
            run("select c, remove a", "c", m -> m.get("root").getChildren().remove(m.get("a")));
            run("select c, remove b", "c", m -> m.get("root").getChildren().remove(m.get("b")));
            run("select a1, remove a", "a1", m -> m.get("root").getChildren().remove(m.get("a")));
            run("select a, remove a", "a", m -> m.get("root").getChildren().remove(m.get("a")));
            run("select c, remove c", "c", m -> m.get("root").getChildren().remove(m.get("c")));
            run("select b, add x at 0", "b", m -> m.get("root").getChildren().add(0, item("x")));
            run("select b1, add x to a", "b1", m -> m.get("a").getChildren().add(item("x")));
            Platform.exit();
        });
    }
}
