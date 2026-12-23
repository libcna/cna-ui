import javafx.beans.InvalidationListener;
import javafx.beans.property.*;
import javafx.beans.value.ChangeListener;
import javafx.collections.*;
import java.util.*;

/** What properties and collections report when a value is set to NaN twice, or from 0.0 to -0.0. No window is needed. */
public class NanLab {
    static void watch(String name, javafx.beans.value.ObservableValue<?> p) {
        p.addListener((InvalidationListener) o -> System.out.println("  " + name + " invalidated"));
        p.addListener((ChangeListener<Object>) (o, a, b) -> System.out.println("  " + name + " changed " + a + " -> " + b));
    }
    public static void main(String[] args) {
        DoubleProperty d = new SimpleDoubleProperty(0);
        FloatProperty f = new SimpleFloatProperty(0);
        ObjectProperty<Double> o = new SimpleObjectProperty<>(0.0);
        watch("double", d); watch("float", f); watch("object", o);
        double[] steps = {Double.NaN, Double.NaN, 0.0, -0.0, -0.0, 0.0, Double.POSITIVE_INFINITY, Double.POSITIVE_INFINITY};
        for (double v : steps) {
            System.out.println("set " + v);
            d.set(v); d.get();
            f.set((float) v); f.get();
            o.set(v); o.get();
        }
        System.out.println("set NaN twice without reading in between");
        d.set(Double.NaN); d.set(Double.NaN); d.get();

        ObservableList<Double> list = FXCollections.observableArrayList(Double.NaN, 0.0);
        System.out.println("list indexOf NaN " + list.indexOf(Double.NaN) + ", contains -0.0 " + list.contains(-0.0) + ", indexOf -0.0 " + list.indexOf(-0.0));
        ObservableMap<String, Double> map = FXCollections.observableHashMap();
        map.put("a", Double.NaN);
        map.addListener((MapChangeListener<String, Double>) c -> System.out.println("  map " + c.getKey() + " " + c.getValueRemoved() + " -> " + c.getValueAdded()));
        System.out.println("map put NaN again"); map.put("a", Double.NaN);
        System.out.println("map put 0.0, then -0.0"); map.put("a", 0.0); map.put("a", -0.0);
        // A change listener that limits the value and sets it again ends for NaN.
        DoubleProperty changed = new SimpleDoubleProperty(0);
        int[] changes = {0};
        changed.addListener((x, a, b) -> {
            if (++changes[0] > 10) { System.out.println("  change listener: does not end"); System.exit(1); }
            changed.set(Math.min(Math.max(b.doubleValue(), 0), 10));
        });
        changed.set(Double.NaN);
        System.out.println("change listener limits NaN: value " + changed.get() + ", " + changes[0] + " call(s)");

        // An invalidation listener that does the same does not end, not even in JavaFX.
        DoubleProperty limited = new SimpleDoubleProperty(0);
        int[] calls = {0};
        limited.addListener((InvalidationListener) x -> {
            if (++calls[0] > 10) { System.out.println("  invalidation listener: does not end"); System.exit(0); }
            double v = limited.get();
            limited.set(Math.min(Math.max(v, 0), 10));
        });
        limited.set(Double.NaN);
        System.out.println("invalidation listener limits NaN: value " + limited.get() + ", " + calls[0] + " call(s)");
        System.exit(0);
    }
}
