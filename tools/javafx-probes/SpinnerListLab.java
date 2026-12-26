// SPDX-License-Identifier: MIT
// ListSpinnerValueFactory in JavaFX 21: what becomes of the value when the items change.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.collections.FXCollections;
import javafx.collections.ObservableList;
import javafx.scene.control.SpinnerValueFactory.ListSpinnerValueFactory;
import javafx.stage.Stage;
import java.util.function.Consumer;

public class SpinnerListLab extends Application {
    static void run(String name, String start, Consumer<ObservableList<String>> change) {
        ObservableList<String> items = FXCollections.observableArrayList("a", "b", "c", "d");
        ListSpinnerValueFactory<String> f = new ListSpinnerValueFactory<>(items);
        f.setValue(start);
        change.accept(items);
        System.out.println(name + " (value " + start + ") -> " + f.getValue() + "   items " + items);
    }

    @Override
    public void start(Stage stage) {
        run("remove a", "c", i -> i.remove("a"));
        run("remove a", "d", i -> i.remove("a"));
        run("remove a", "a", i -> i.remove("a"));
        run("remove d", "c", i -> i.remove("d"));
        run("remove c", "c", i -> i.remove("c"));
        run("remove d", "d", i -> i.remove("d"));
        run("add x at end", "c", i -> i.add("x"));
        run("add z at 0", "c", i -> i.add(0, "z"));
        run("set 1 to q", "c", i -> i.set(1, "q"));
        run("set 2 to q", "c", i -> i.set(2, "q"));
        run("setAll p,q", "c", i -> i.setAll("p", "q"));
        run("setAll p,q,c,r,s", "b", i -> i.setAll("p", "q", "c", "r", "s"));
        run("setAll p,q", "d", i -> i.setAll("p", "q"));
        run("setAll p,q,r", "d", i -> i.setAll("p", "q", "r"));
        run("clear", "c", i -> i.clear());
        run("clear, add p,q", "c", i -> { i.clear(); i.addAll("p", "q"); });
        run("sort reversed", "b", i -> FXCollections.reverse(i));
        ObservableList<String> items = FXCollections.observableArrayList("a", "b", "c", "d");
        ListSpinnerValueFactory<String> f = new ListSpinnerValueFactory<>(items);
        f.setValue("c");
        f.setItems(FXCollections.observableArrayList("x", "c", "y"));
        System.out.println("setItems x,c,y (value c) -> " + f.getValue());
        f.setItems(FXCollections.observableArrayList("m", "n"));
        System.out.println("setItems m,n (value c) -> " + f.getValue());
        f.setItems(FXCollections.observableArrayList());
        System.out.println("setItems empty -> " + f.getValue());
        Platform.exit();
    }
}
