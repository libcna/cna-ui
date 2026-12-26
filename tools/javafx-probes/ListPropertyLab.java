// SPDX-License-Identifier: MIT
// ListProperty in JavaFX 21: the list changes it reports for changes of its list and for a list put in its place, its size and empty
// properties, bindContent, and a null list.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.beans.property.SimpleListProperty;
import javafx.collections.FXCollections;
import javafx.collections.ListChangeListener;
import javafx.collections.ObservableList;
import javafx.stage.Stage;

public class ListPropertyLab extends Application {
    @Override
    public void start(Stage stage) {
        SimpleListProperty<String> p = new SimpleListProperty<>(FXCollections.observableArrayList("apple", "pear"));
        p.addListener((ListChangeListener<String>) c -> {
            while (c.next())
                System.out.println("  change: added " + c.getAddedSubList() + " removed " + c.getRemoved() + " from " + c.getFrom() + " to " + c.getTo()
                        + (c.wasPermutated() ? " permutated" : "") + (c.wasReplaced() ? " replaced" : ""));
        });
        p.addListener((o, was, now) -> System.out.println("  value changed: " + was + " -> " + now));
        p.sizeProperty().addListener((o, was, now) -> System.out.println("  size " + was + " -> " + now));
        p.emptyProperty().addListener((o, was, now) -> System.out.println("  empty " + was + " -> " + now));
        ObservableList<String> copy = FXCollections.observableArrayList("old");
        copy.setAll(p);
        javafx.beans.binding.Bindings.bindContent(copy, p);
        System.out.println("add plum");
        p.add("plum");
        System.out.println("copy " + copy);
        System.out.println("set another list");
        p.set(FXCollections.observableArrayList("cherry", "fig", "kiwi"));
        System.out.println("copy " + copy);
        System.out.println("clear");
        p.clear();
        System.out.println("copy " + copy);
        System.out.println("set null");
        p.set(null);
        System.out.println("size " + p.getSize() + " empty " + p.isEmpty() + " copy " + copy);
        System.out.println("set a list again");
        p.set(FXCollections.observableArrayList("x"));
        System.out.println("copy " + copy);
        Platform.exit();
    }
}
