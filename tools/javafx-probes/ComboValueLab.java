// SPDX-License-Identifier: MIT
// JavaFX 21: value and selection of a ComboBox and a ChoiceBox as values are set, selections made and items changed.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.collections.FXCollections;
import javafx.scene.Scene;
import javafx.scene.control.ChoiceBox;
import javafx.scene.control.ComboBox;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class ComboValueLab extends Application {
    static ComboBox<String> c;
    static ChoiceBox<String> h;

    static void s(String what, Runnable r) {
        try {
            r.run();
            c.getScene().getRoot().applyCss();
            c.getScene().getRoot().layout();
        } catch (Exception e) {
            System.out.println(what + " -> " + e.getClass().getSimpleName() + ": " + e.getMessage());
            return;
        }
        System.out.println(what + " -> combo value " + c.getValue() + " index " + c.getSelectionModel().getSelectedIndex() + " item " + c.getSelectionModel().getSelectedItem()
                + " editor [" + c.getEditor().getText() + "]; choice value " + h.getValue() + " index " + h.getSelectionModel().getSelectedIndex() + " item "
                + h.getSelectionModel().getSelectedItem());
    }

    static void both(String what, Runnable rc, Runnable rh) {
        s(what, () -> { rc.run(); rh.run(); });
    }

    @Override
    public void start(Stage stage) {
        c = new ComboBox<>(FXCollections.observableArrayList("a", "b", "c", "d"));
        h = new ChoiceBox<>(FXCollections.observableArrayList("a", "b", "c", "d"));
        stage.setScene(new Scene(new VBox(c, h), 300, 200));
        stage.show();
        Platform.runLater(() -> {
            s("made", () -> {});
            both("setValue(c)", () -> c.setValue("c"), () -> h.setValue("c"));
            both("setValue(zz), not an item", () -> c.setValue("zz"), () -> h.setValue("zz"));
            both("select(1)", () -> c.getSelectionModel().select(1), () -> h.getSelectionModel().select(1));
            both("remove item 0", () -> c.getItems().remove(0), () -> h.getItems().remove(0));
            both("insert x at 0", () -> c.getItems().add(0, "x"), () -> h.getItems().add(0, "x"));
            both("remove the selected b", () -> c.getItems().remove("b"), () -> h.getItems().remove("b"));
            both("select(d)", () -> c.getSelectionModel().select("d"), () -> h.getSelectionModel().select("d"));
            both("set item of d to e", () -> c.getItems().set(c.getItems().indexOf("d"), "e"), () -> h.getItems().set(h.getItems().indexOf("d"), "e"));
            both("setValue(null)", () -> c.setValue(null), () -> h.setValue(null));
            both("setValue(c), setAll(p, c, q)", () -> { c.setValue("c"); c.getItems().setAll("p", "c", "q"); }, () -> { h.setValue("c"); h.getItems().setAll("p", "c", "q"); });
            both("setItems(new list r, s)", () -> c.setItems(FXCollections.observableArrayList("r", "s")), () -> h.setItems(FXCollections.observableArrayList("r", "s")));
            both("select(5)", () -> c.getSelectionModel().select(5), () -> h.getSelectionModel().select(5));
            both("clearSelection()", () -> c.getSelectionModel().clearSelection(), () -> h.getSelectionModel().clearSelection());
            both("setValue(s), clear items", () -> { c.setValue("s"); c.getItems().clear(); }, () -> { h.setValue("s"); h.getItems().clear(); });
            both("add s back", () -> c.getItems().add("s"), () -> h.getItems().add("s"));
            s("combo setEditable(true)", () -> c.setEditable(true));
            s("combo setValue(t)", () -> c.setValue("t"));
            s("combo editor text u", () -> c.getEditor().setText("u"));
            s("combo commitValue()", () -> c.commitValue());
            s("combo editor text s, commitValue()", () -> { c.getEditor().setText("s"); c.commitValue(); });
            s("combo cancelEdit()", () -> { c.getEditor().setText("w"); c.cancelEdit(); });
            s("combo setEditable(false)", () -> c.setEditable(false));
            Platform.exit();
        });
    }
}
