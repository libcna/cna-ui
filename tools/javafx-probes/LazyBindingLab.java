// SPDX-License-Identifier: MIT
// JavaFX 21: how often a binding computes its value and how often it reports invalidation and change, unobserved, with an
// invalidation listener and with a change listener, as its dependency changes.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.beans.binding.IntegerBinding;
import javafx.beans.property.SimpleIntegerProperty;
import javafx.beans.value.ChangeListener;
import javafx.stage.Stage;

public class LazyBindingLab extends Application {
    static int computes;
    static StringBuilder events = new StringBuilder();

    @Override
    public void start(Stage stage) {
        SimpleIntegerProperty a = new SimpleIntegerProperty(1);
        IntegerBinding b = new IntegerBinding() {
            { bind(a); }
            @Override protected int computeValue() { computes++; return a.get() / 2; }
        };
        Runnable state = () -> {};
        java.util.function.BiConsumer<String, Runnable> s = (what, r) -> {
            computes = 0;
            events.setLength(0);
            r.run();
            System.out.println(what + " -> computes " + computes + ", valid " + b.isValid() + ", events" + events);
        };
        s.accept("made", () -> {});
        s.accept("get()", () -> b.get());
        s.accept("get() again", () -> b.get());
        s.accept("a = 2, not observed", () -> a.set(2));
        s.accept("a = 3, still invalid", () -> a.set(3));
        s.accept("get()", () -> b.get());
        s.accept("invalidation listener added", () -> b.addListener(o -> events.append(" inv")));
        s.accept("a = 4", () -> a.set(4));
        s.accept("a = 5, not read in between", () -> a.set(5));
        s.accept("get()", () -> b.get());
        s.accept("a = 6", () -> a.set(6));
        ChangeListener<Number> cl = (o, x, y) -> events.append(" change ").append(x).append("->").append(y);
        s.accept("change listener added", () -> b.addListener(cl));
        s.accept("a = 7, same half", () -> a.set(7));
        s.accept("a = 8", () -> a.set(8));
        s.accept("a = 9, same half", () -> a.set(9));
        s.accept("change listener removed, a = 10", () -> { b.removeListener(cl); a.set(10); });
        s.accept("a = 11", () -> a.set(11));
        s.accept("invalidate()", () -> b.invalidate());
        s.accept("get()", () -> b.get());
        s.accept("dispose(), a = 12", () -> { b.dispose(); a.set(12); });
        s.accept("get()", () -> b.get());
        Platform.exit();
    }
}
