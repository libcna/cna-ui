// SPDX-License-Identifier: MIT
// JavaFX 21: the change events of an ObservableList for compound operations and the FXCollections helpers: each part as from, to,
// added, removed and permutation.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.collections.FXCollections;
import javafx.collections.ListChangeListener;
import javafx.collections.ObservableList;
import javafx.stage.Stage;
import java.util.List;
import java.util.function.Consumer;

public class ListOpsLab extends Application {
    static void run(String what, Consumer<ObservableList<String>> op) {
        ObservableList<String> l = FXCollections.observableArrayList("a", "b", "c", "d", "e", "f");
        StringBuilder log = new StringBuilder();
        l.addListener((ListChangeListener<String>) c -> {
            log.append(" {");
            while (c.next()) {
                log.append(" [").append(c.getFrom()).append(",").append(c.getTo()).append(")");
                if (c.wasPermutated()) {
                    log.append(" perm");
                    for (int i = c.getFrom(); i < c.getTo(); i++) log.append(" ").append(c.getPermutation(i));
                } else if (c.wasUpdated()) {
                    log.append(" updated");
                } else {
                    if (c.wasRemoved()) log.append(" removed ").append(c.getRemoved());
                    if (c.wasAdded()) log.append(" added ").append(c.getAddedSubList());
                }
            }
            log.append(" }");
        });
        String result;
        try {
            op.accept(l);
            result = l.toString();
        } catch (Exception e) {
            result = e.getClass().getSimpleName();
        }
        System.out.println(what + " -> " + result + log);
    }

    @Override
    public void start(Stage stage) {
        run("removeAll(b, d, e)", l -> l.removeAll("b", "d", "e"));
        run("retainAll(a, c, f)", l -> l.retainAll("a", "c", "f"));
        run("removeIf(b or c or f)", l -> l.removeIf(s -> s.equals("b") || s.equals("c") || s.equals("f")));
        run("addAll(2, x, y)", l -> l.addAll(2, List.of("x", "y")));
        run("setAll(a, b, x)", l -> l.setAll("a", "b", "x"));
        run("setAll(same)", l -> l.setAll("a", "b", "c", "d", "e", "f"));
        run("set(1, b), same", l -> l.set(1, "b"));
        run("remove(1, 4)", l -> l.remove(1, 4));
        run("subList(2, 5).clear()", l -> l.subList(2, 5).clear());
        run("sort reversed", l -> l.sort((x, y) -> y.compareTo(x)));
        run("sort, already sorted", l -> FXCollections.sort(l));
        run("FXCollections.reverse", l -> FXCollections.reverse(l));
        run("FXCollections.rotate(2)", l -> FXCollections.rotate(l, 2));
        run("FXCollections.rotate(-1)", l -> FXCollections.rotate(l, -1));
        run("FXCollections.fill(z)", l -> FXCollections.fill(l, "z"));
        run("FXCollections.replaceAll(c, z)", l -> FXCollections.replaceAll(l, "c", "z"));
        run("FXCollections.replaceAll(q, z), none", l -> FXCollections.replaceAll(l, "q", "z"));
        run("FXCollections.copy(x, y)", l -> FXCollections.copy(l, List.of("x", "y")));
        run("replaceAll(upper)", l -> l.replaceAll(String::toUpperCase));
        run("clear()", l -> l.clear());
        run("removeAll(), nothing", l -> l.removeAll());
        run("addAll(), nothing", l -> l.addAll());
        Platform.exit();
    }
}
