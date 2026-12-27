// SPDX-License-Identifier: MIT
// JavaFX 21: the change and invalidation reports of an ObservableMap and an ObservableSet (FXCollections.observableHashMap and
// observableSet) for put, remove, clear and the bulk operations of sets.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.collections.*;
import javafx.beans.InvalidationListener;
import javafx.stage.Stage;
import java.util.List;
import java.util.TreeMap;
import java.util.TreeSet;

public class MapSetLab extends Application {
    static StringBuilder log = new StringBuilder();

    @Override
    public void start(Stage stage) {
        ObservableMap<String, Integer> m = FXCollections.observableHashMap();
        m.addListener((InvalidationListener) o -> log.append(" inv"));
        m.addListener((MapChangeListener<String, Integer>) c -> {
            log.append(" [").append(c.getKey());
            if (c.wasRemoved()) log.append(" -").append(c.getValueRemoved());
            if (c.wasAdded()) log.append(" +").append(c.getValueAdded());
            log.append("]");
        });
        Object[][] mapSteps = {
            {"put(a, 1)", (Runnable) () -> System.out.print(m.put("a", 1))},
            {"put(a, 1) again", (Runnable) () -> System.out.print(m.put("a", 1))},
            {"put(a, 2)", (Runnable) () -> System.out.print(m.put("a", 2))},
            {"put(b, 3), put(c, 4)", (Runnable) () -> { m.put("b", 3); m.put("c", 4); }},
            {"remove(z), missing", (Runnable) () -> System.out.print(m.remove("z"))},
            {"remove(b)", (Runnable) () -> System.out.print(m.remove("b"))},
            {"clear()", (Runnable) () -> m.clear()},
            {"clear() empty", (Runnable) () -> m.clear()},
        };
        for (Object[] step : mapSteps) {
            log.setLength(0);
            System.out.print("map " + step[0] + " -> returns ");
            ((Runnable) step[1]).run();
            System.out.println(", now " + new TreeMap<>(m) + ", events" + log);
        }
        ObservableSet<String> s = FXCollections.observableSet();
        s.addListener((InvalidationListener) o -> log.append(" inv"));
        s.addListener((SetChangeListener<String>) c -> log.append(c.wasAdded() ? " +" + c.getElementAdded() : " -" + c.getElementRemoved()));
        Object[][] setSteps = {
            {"add(a)", (Runnable) () -> System.out.print(s.add("a"))},
            {"add(a) again", (Runnable) () -> System.out.print(s.add("a"))},
            {"addAll(a, b, c)", (Runnable) () -> System.out.print(s.addAll(List.of("a", "b", "c")))},
            {"remove(z), missing", (Runnable) () -> System.out.print(s.remove("z"))},
            {"removeAll(b, z)", (Runnable) () -> System.out.print(s.removeAll(List.of("b", "z")))},
            {"addAll(d, e), retainAll(a, d)", (Runnable) () -> { s.addAll(List.of("d", "e")); System.out.print(s.retainAll(List.of("a", "d"))); }},
            {"retainAll(a, d) again", (Runnable) () -> System.out.print(s.retainAll(List.of("a", "d")))},
            {"clear()", (Runnable) () -> s.clear()},
        };
        for (Object[] step : setSteps) {
            log.setLength(0);
            System.out.print("set " + step[0] + " -> returns ");
            ((Runnable) step[1]).run();
            System.out.println(", now " + new TreeSet<>(s) + ", events" + log);
        }
        Platform.exit();
    }
}
