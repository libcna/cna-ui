// SPDX-License-Identifier: MIT
// JavaFX 21: the selection-changed and closed events of tabs, and their tab pane and selected state, as tabs are selected, added,
// removed and moved by code.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.Tab;
import javafx.scene.control.TabPane;
import javafx.scene.layout.StackPane;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class TabEventsLab extends Application {
    static StringBuilder log = new StringBuilder();
    static TabPane p;
    static Tab a, b, c;

    static Tab tab(String name) {
        Tab t = new Tab(name, new StackPane());
        t.setOnSelectionChanged(e -> log.append(" sel(").append(name).append(t.isSelected() ? "+" : "-").append(")"));
        t.setOnClosed(e -> log.append(" closed(").append(name).append(")"));
        t.setOnCloseRequest(e -> log.append(" request(").append(name).append(")"));
        return t;
    }

    static void s(String what, Runnable r) {
        log.setLength(0);
        r.run();
        p.getScene().getRoot().applyCss();
        p.getScene().getRoot().layout();
        StringBuilder state = new StringBuilder();
        for (Tab t : new Tab[]{a, b, c})
            state.append(" ").append(t.getText()).append(t.isSelected() ? "*" : "").append(t.getTabPane() == null ? "/out" : "");
        System.out.println(what + " ->" + state + ", events" + log);
        if (what.startsWith("clearSelection"))
            System.out.println("  model: index " + p.getSelectionModel().getSelectedIndex() + ", item " + (p.getSelectionModel().getSelectedItem() == null ? "null" : p.getSelectionModel().getSelectedItem().getText()) + ", isEmpty " + p.getSelectionModel().isEmpty());
    }

    @Override
    public void start(Stage stage) {
        a = tab("a");
        b = tab("b");
        c = tab("c");
        p = new TabPane();
        stage.setScene(new Scene(new VBox(p), 300, 200));
        stage.show();
        Platform.runLater(() -> {
            s("add a, b, c", () -> p.getTabs().addAll(a, b, c));
            s("select(c)", () -> p.getSelectionModel().select(c));
            s("remove c (selected)", () -> p.getTabs().remove(c));
            s("add c back", () -> p.getTabs().add(c));
            s("select(0), remove a", () -> { p.getSelectionModel().select(0); p.getTabs().remove(a); });
            s("move b to the end", () -> { p.getTabs().remove(b); p.getTabs().add(b); });
            s("setAll(a)", () -> p.getTabs().setAll(a));
            s("clear()", () -> p.getTabs().clear());
            s("add a, b", () -> p.getTabs().addAll(a, b));
            s("clearSelection()", () -> p.getSelectionModel().clearSelection());
            s("clearSelection(), select(b)", () -> { p.getSelectionModel().clearSelection(); p.getSelectionModel().select(b); });
            Platform.exit();
        });
    }
}
