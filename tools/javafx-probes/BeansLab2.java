import java.util.*;
import javafx.beans.binding.*;
import javafx.beans.property.*;
import javafx.collections.*;

public class BeansLab2 {
    static StringBuilder log = new StringBuilder();
    static void flush(String name) { System.out.println(name + ": " + log.toString().trim()); log.setLength(0); }
    static <T> void watch(ObservableList<T> list) {
        list.addListener((ListChangeListener<T>) c -> {
            while (c.next()) {
                log.append('[');
                if (c.wasPermutated()) log.append("perm ").append(c.getFrom()).append("-").append(c.getTo());
                else { log.append(c.wasReplaced() ? "repl " : c.wasAdded() ? "add " : "rem ").append(c.getFrom()).append("-").append(c.getTo());
                    if (c.wasRemoved()) log.append(" -").append(c.getRemoved());
                    if (c.wasAdded()) log.append(" +").append(c.getAddedSubList()); }
                log.append("] ");
            }
        });
    }
    public static void main(String[] args) {
        ObservableList<String> list = FXCollections.observableArrayList("a", "b", "c", "d", "e", "f");
        watch(list);
        list.removeAll("b", "c"); flush("removeAll adjacent b c");
        list.retainAll("a", "f"); flush("retainAll a f (d e adjacent go)");
        list.setAll("a", "b", "c", "d", "e", "f"); log.setLength(0);
        list.removeIf(s -> s.equals("b") || s.equals("c") || s.equals("e")); flush("removeIf b c e");
        list.setAll("a", "b", "c", "d"); log.setLength(0);
        list.removeAll(List.of("a", "b", "c", "d")); flush("removeAll everything");
        list.setAll("a", "b", "c", "d"); log.setLength(0);
        list.remove(1, 1); flush("remove empty range");
        list.addAll(2, List.of()); flush("addAll nothing at 2");
        Collections.reverse(list); flush("Collections.reverse");
        FXCollections.rotate(list, 1); flush("rotate 1");
        FXCollections.shuffle(list, new Random(1)); flush("shuffle");
        FXCollections.fill(list, "z"); flush("fill");
        FXCollections.replaceAll(list, "z", "y"); flush("replaceAll");

        IntegerProperty p = new SimpleIntegerProperty(1);
        p.addListener((o, a, b) -> log.append("change1 "));
        p.addListener(o -> log.append("invalid1 "));
        p.addListener((o, a, b) -> log.append("change2 "));
        p.addListener(o -> log.append("invalid2 "));
        p.set(2); flush("order of listeners");
        IntegerProperty q = new SimpleIntegerProperty(1);
        q.addListener((o, a, b) -> { log.append("first " + a + "->" + b + " "); if (b.intValue() == 2) q.set(3); });
        q.addListener((o, a, b) -> log.append("second " + a + "->" + b + " "));
        q.set(2); flush("a listener sets again");
        IntegerProperty x = new SimpleIntegerProperty(1), y = new SimpleIntegerProperty(2), z = new SimpleIntegerProperty(3);
        x.addListener((o, a, b) -> log.append("x " + a + "->" + b + " ")); y.addListener((o, a, b) -> log.append("y " + a + "->" + b + " ")); z.addListener((o, a, b) -> log.append("z " + a + "->" + b + " "));
        x.bindBidirectional(y); y.bindBidirectional(z); flush("chain bound");
        z.set(9); flush("z set 9");
        x.set(4); flush("x set 4");
        NumberBinding sum = x.add(y);
        System.out.println("fresh binding valid: " + sum.isValid());
        sum.addListener(o -> {});
        System.out.println("after an invalidation listener: " + sum.isValid());
        NumberBinding other = x.add(y);
        other.addListener((o, a, b) -> {});
        System.out.println("after a change listener: " + other.isValid());
        StringProperty s = new SimpleStringProperty();
        s.addListener((o, a, b) -> log.append("s " + a + "->" + b + " "));
        s.set(null); s.set(""); s.set(""); s.set(null); flush("null and empty");
    }
}
