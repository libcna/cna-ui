// SPDX-License-Identifier: MIT
// ListProperty in JavaFX 21: the list changes reported when null or an empty list takes the place of a list, or a list takes the place
// of null.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.beans.property.SimpleListProperty;
import javafx.collections.FXCollections;
import javafx.collections.ListChangeListener;
import javafx.collections.ObservableList;
import javafx.stage.Stage;

public class ListPropertyNullLab extends Application {
    static void run(String name, ObservableList<String> first, ObservableList<String> second) {
        SimpleListProperty<String> p = new SimpleListProperty<>(first);
        StringBuilder log = new StringBuilder();
        p.addListener((ListChangeListener<String>) c -> {
            while (c.next())
                log.append(" [added ").append(c.getAddedSubList()).append(" removed ").append(c.getRemoved()).append(" from ").append(c.getFrom()).append(" to ").append(c.getTo())
                        .append(c.wasReplaced() ? " replaced" : "").append("]");
        });
        p.addListener((o, was, now) -> log.append(" value"));
        p.set(second);
        System.out.println(name + ":" + (log.length() == 0 ? " nothing" : log.toString()));
    }

    @Override
    public void start(Stage stage) {
        run("[a, b] -> null", FXCollections.observableArrayList("a", "b"), null);
        run("[] -> null", FXCollections.observableArrayList(), null);
        run("null -> []", null, FXCollections.observableArrayList());
        run("null -> [x]", null, FXCollections.observableArrayList("x"));
        run("null -> null", null, null);
        run("[] -> another []", FXCollections.observableArrayList(), FXCollections.observableArrayList());
        ObservableList<String> same = FXCollections.observableArrayList("a");
        run("[a] -> the same list", same, same);
        run("[a, b] -> [c]", FXCollections.observableArrayList("a", "b"), FXCollections.observableArrayList("c"));
        run("[a] -> [b, c]", FXCollections.observableArrayList("a"), FXCollections.observableArrayList("b", "c"));
        run("[a, b] -> []", FXCollections.observableArrayList("a", "b"), FXCollections.observableArrayList());
        Platform.exit();
    }
}
