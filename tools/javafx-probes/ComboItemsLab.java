// SPDX-License-Identifier: MIT
// JavaFX 21: what changes of the items of a ComboBox and a ChoiceBox do to a value that is selected: replacing it, replacing another
// item, setAll with or without it, removing items until none is left, and new item lists with or without the value.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.collections.FXCollections;
import javafx.scene.Scene;
import javafx.scene.control.ChoiceBox;
import javafx.scene.control.ComboBox;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;
import java.util.function.Consumer;

public class ComboItemsLab extends Application {
    static VBox root = new VBox();

    static void run(String what, Consumer<javafx.collections.ObservableList<String>> setup, Consumer<javafx.collections.ObservableList<String>> change) {
        ComboBox<String> c = new ComboBox<>(FXCollections.observableArrayList("a", "b", "c", "d"));
        ChoiceBox<String> h = new ChoiceBox<>(FXCollections.observableArrayList("a", "b", "c", "d"));
        root.getChildren().setAll(c, h);
        c.setValue("c");
        h.setValue("c");
        setup.accept(c.getItems());
        setup.accept(h.getItems());
        if (what.startsWith("select a")) {
            c.setValue("a");
            h.setValue("a");
        }
        change.accept(c.getItems());
        change.accept(h.getItems());
        root.applyCss();
        root.layout();
        System.out.println(what + " -> combo " + c.getValue() + " " + c.getSelectionModel().getSelectedIndex() + " " + c.getSelectionModel().getSelectedItem() + "; choice "
                + h.getValue() + " " + h.getSelectionModel().getSelectedIndex() + " " + h.getSelectionModel().getSelectedItem());
    }

    static void items(String what, javafx.collections.ObservableList<String> c, javafx.collections.ObservableList<String> h) {
        ComboBox<String> cb = new ComboBox<>(FXCollections.observableArrayList("a", "b", "c", "d"));
        ChoiceBox<String> hb = new ChoiceBox<>(FXCollections.observableArrayList("a", "b", "c", "d"));
        root.getChildren().setAll(cb, hb);
        cb.setValue("c");
        hb.setValue("c");
        cb.setItems(c);
        hb.setItems(h);
        root.applyCss();
        root.layout();
        System.out.println(what + " -> combo " + cb.getValue() + " " + cb.getSelectionModel().getSelectedIndex() + " " + cb.getSelectionModel().getSelectedItem() + "; choice "
                + hb.getValue() + " " + hb.getSelectionModel().getSelectedIndex() + " " + hb.getSelectionModel().getSelectedItem());
    }

    @Override
    public void start(Stage stage) {
        stage.setScene(new Scene(root, 300, 200));
        stage.show();
        Platform.runLater(() -> {
            run("set(2, e), the selected c", l -> {}, l -> l.set(2, "e"));
            run("set(0, e), another item", l -> {}, l -> l.set(0, "e"));
            run("set(2, c), the same", l -> {}, l -> l.set(2, "c"));
            run("setAll(a, b, c, d), the same", l -> {}, l -> l.setAll("a", "b", "c", "d"));
            run("setAll(c), c first", l -> {}, l -> l.setAll("c"));
            run("setAll(x, y)", l -> {}, l -> l.setAll("x", "y"));
            run("remove(c)", l -> {}, l -> l.remove("c"));
            run("remove(c), then a, b, d", l -> {}, l -> { l.remove("c"); l.remove("a"); l.remove("b"); l.remove("d"); });
            run("remove(a), b, d, then c last", l -> {}, l -> { l.remove("a"); l.remove("b"); l.remove("d"); l.remove("c"); });
            run("clear()", l -> {}, l -> l.clear());
            run("select a, remove(a), the first", l -> {}, l -> l.remove("a"));
            run("only c left, remove(c)", l -> l.removeAll("a", "b", "d"), l -> l.remove("c"));
            run("removeAll(a, b), c stays", l -> {}, l -> l.removeAll("a", "b"));
            run("remove(0, 3), c with them", l -> {}, l -> l.remove(0, 3));
            run("sort reversed", l -> {}, l -> FXCollections.reverse(l));
            run("add(0, z)", l -> {}, l -> l.add(0, "z"));
            items("setItems(list with c)", FXCollections.observableArrayList("q", "c"), FXCollections.observableArrayList("q", "c"));
            items("setItems(list without c)", FXCollections.observableArrayList("q", "r"), FXCollections.observableArrayList("q", "r"));
            items("setItems(empty list)", FXCollections.observableArrayList(), FXCollections.observableArrayList());
            Platform.exit();
        });
    }
}
