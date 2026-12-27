// SPDX-License-Identifier: MIT
// JavaFX 21: the editing index of a ListView and the edit events it fires through edit(), commits, cancels and item changes.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.collections.FXCollections;
import javafx.scene.Scene;
import javafx.scene.control.ListView;
import javafx.scene.control.cell.TextFieldListCell;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class ListEditLab extends Application {
    static ListView<String> l;
    static StringBuilder events = new StringBuilder();

    static void s(String what, Runnable r) {
        events.setLength(0);
        try {
            r.run();
            l.getScene().getRoot().applyCss();
            l.getScene().getRoot().layout();
        } catch (Exception e) {
            System.out.println(what + " -> " + e.getClass().getSimpleName() + ": " + e.getMessage());
            return;
        }
        System.out.println(what + " -> editing " + l.getEditingIndex() + ", items " + l.getItems() + ", events" + events);
    }

    @Override
    public void start(Stage stage) {
        l = new ListView<>(FXCollections.observableArrayList("a", "b", "c", "d"));
        l.setCellFactory(TextFieldListCell.forListView());
        l.setOnEditStart(e -> events.append(" start(").append(e.getIndex()).append(")"));
        l.setOnEditCommit(e -> {
            events.append(" commit(").append(e.getIndex()).append(",").append(e.getNewValue()).append(")");
            l.getItems().set(e.getIndex(), e.getNewValue());
        });
        l.setOnEditCancel(e -> events.append(" cancel(").append(e.getIndex()).append(")"));
        stage.setScene(new Scene(new VBox(l), 300, 300));
        stage.show();
        Platform.runLater(() -> {
            s("made, not editable", () -> {});
            s("edit(1), not editable", () -> l.edit(1));
            s("setEditable(true), edit(1)", () -> { l.setEditable(true); l.edit(1); });
            s("edit(1) again", () -> l.edit(1));
            s("edit(2)", () -> l.edit(2));
            s("edit(-1)", () -> l.edit(-1));
            s("edit(9)", () -> l.edit(9));
            s("edit(0), insert x at 0", () -> { l.edit(0); l.getItems().add(0, "x"); });
            s("remove item 1 (edited)", () -> l.getItems().remove(1));
            s("edit(2), setEditable(false)", () -> { l.edit(2); l.setEditable(false); });
            s("setEditable(true), edit(2), setItems(new)", () -> { l.setEditable(true); l.edit(2); l.setItems(FXCollections.observableArrayList("p", "q", "r")); });
            s("edit(1), clear()", () -> { l.edit(1); l.getItems().clear(); });
            Platform.exit();
        });
    }
}
