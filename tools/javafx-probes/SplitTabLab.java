// SPDX-License-Identifier: MIT
// JavaFX 21: the divider positions of a SplitPane as items come and go and positions are set out of order; and the selected tab of a
// TabPane as tabs are removed, added and selected.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.StackPane;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;
import java.util.Arrays;

public class SplitTabLab extends Application {
    static SplitPane split;
    static TabPane tabs;

    static void s(String what, Runnable r) {
        try {
            r.run();
            split.getScene().getRoot().applyCss();
            split.getScene().getRoot().layout();
        } catch (Exception e) {
            System.out.println(what + " -> " + e.getClass().getSimpleName() + ": " + e.getMessage());
            return;
        }
        StringBuilder p = new StringBuilder();
        for (double d : split.getDividerPositions()) p.append(String.format(" %.3f", d));
        System.out.println(what + " -> dividers" + p);
    }

    static void t(String what, Runnable r) {
        try {
            r.run();
            tabs.getScene().getRoot().applyCss();
            tabs.getScene().getRoot().layout();
        } catch (Exception e) {
            System.out.println(what + " -> " + e.getClass().getSimpleName() + ": " + e.getMessage());
            return;
        }
        Tab sel = tabs.getSelectionModel().getSelectedItem();
        System.out.println(what + " -> selected " + tabs.getSelectionModel().getSelectedIndex() + " " + (sel == null ? "null" : sel.getText()) + ", tabs "
                + tabs.getTabs().stream().map(Tab::getText).toList());
    }

    static Tab tab(String n) { return new Tab(n, new StackPane()); }

    @Override
    public void start(Stage stage) {
        split = new SplitPane(new StackPane(), new StackPane(), new StackPane());
        tabs = new TabPane(tab("a"), tab("b"), tab("c"), tab("d"));
        stage.setScene(new Scene(new VBox(split, tabs), 400, 400));
        stage.show();
        Platform.runLater(() -> {
            s("three items", () -> {});
            s("setDividerPositions(0.7, 0.2)", () -> split.setDividerPositions(0.7, 0.2));
            s("setDividerPositions(0.1, 0.5)", () -> split.setDividerPositions(0.1, 0.5));
            s("setDividerPosition(5, 0.4)", () -> split.setDividerPosition(5, 0.4));
            s("setDividerPosition(0, 1.5)", () -> split.setDividerPosition(0, 1.5));
            s("setDividerPosition(1, -1)", () -> split.setDividerPosition(1, -1));
            s("setDividerPositions(0.2, 0.6), add an item at the end", () -> { split.setDividerPositions(0.2, 0.6); split.getItems().add(new StackPane()); });
            s("add an item at 0", () -> split.getItems().add(0, new StackPane()));
            s("remove item 1", () -> split.getItems().remove(1));
            s("remove the last item", () -> split.getItems().remove(split.getItems().size() - 1));
            s("setDividerPositions(0.3)", () -> split.setDividerPositions(0.3));
            s("setDividerPositions(0.3, 0.4, 0.9, 0.95)", () -> split.setDividerPositions(0.3, 0.4, 0.9, 0.95));
            t("four tabs", () -> {});
            t("select(2)", () -> tabs.getSelectionModel().select(2));
            t("remove c (selected)", () -> tabs.getTabs().remove(2));
            t("remove d (selected, last)", () -> tabs.getTabs().remove(tabs.getTabs().size() - 1));
            t("select(0), remove a", () -> { tabs.getSelectionModel().select(0); tabs.getTabs().remove(0); });
            t("add e at 0", () -> tabs.getTabs().add(0, tab("e")));
            t("add f at the end", () -> tabs.getTabs().add(tab("f")));
            t("select(f), remove b", () -> { tabs.getSelectionModel().select(tabs.getTabs().get(2)); tabs.getTabs().remove(1); });
            t("setAll(x, y)", () -> tabs.getTabs().setAll(tab("x"), tab("y")));
            t("clear", () -> tabs.getTabs().clear());
            t("add z", () -> tabs.getTabs().add(tab("z")));
            t("select(5)", () -> tabs.getSelectionModel().select(5));
            t("clearSelection()", () -> tabs.getSelectionModel().clearSelection());
            Platform.exit();
        });
    }
}
