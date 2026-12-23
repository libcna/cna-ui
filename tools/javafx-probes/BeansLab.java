import java.util.*;
import javafx.beans.binding.*;
import javafx.beans.property.*;
import javafx.collections.*;
import javafx.collections.transformation.*;

public class BeansLab {
    static StringBuilder log = new StringBuilder();
    static void flush(String name) { System.out.println(name + ": " + log.toString().trim()); log.setLength(0); }
    static <T> void watch(ObservableList<T> list, String tag) {
        list.addListener((ListChangeListener<T>) c -> {
            while (c.next()) {
                log.append(tag).append('[');
                if (c.wasPermutated()) {
                    log.append("perm ").append(c.getFrom()).append("-").append(c.getTo()).append(":");
                    for (int i = c.getFrom(); i < c.getTo(); ++i) log.append(c.getPermutation(i)).append(i + 1 < c.getTo() ? "," : "");
                } else if (c.wasUpdated()) {
                    log.append("upd ").append(c.getFrom()).append("-").append(c.getTo());
                } else {
                    log.append(c.wasReplaced() ? "repl " : c.wasAdded() ? "add " : "rem ").append(c.getFrom()).append("-").append(c.getTo());
                    if (c.wasRemoved()) log.append(" -").append(c.getRemoved());
                    if (c.wasAdded()) log.append(" +").append(c.getAddedSubList());
                }
                log.append("] ");
            }
        });
    }
    public static void main(String[] args) {
        ObservableList<String> list = FXCollections.observableArrayList("b", "a", "d", "c");
        watch(list, "");
        list.add("e"); flush("add");
        list.add(1, "x"); flush("add at 1");
        list.addAll("p", "q"); flush("addAll");
        list.remove("x"); flush("remove object");
        list.remove(0); flush("remove index");
        list.set(1, "D"); flush("set");
        list.removeAll("p", "c", "zz"); flush("removeAll scattered");
        list.retainAll("a", "e", "q"); flush("retainAll");
        list.setAll("m", "k", "l", "k"); flush("setAll");
        FXCollections.sort(list); flush("sort");
        FXCollections.sort(list); flush("sort again");
        FXCollections.reverse(list); flush("reverse");
        list.remove(1, 3); flush("remove range");
        list.addAll(0, List.of("u", "v")); flush("addAll at 0");
        list.subList(0, 2).clear(); flush("subList clear");
        list.setAll(); flush("setAll nothing");
        list.clear(); flush("clear empty");
        list.addAll(); flush("addAll nothing");
        list.setAll("one"); flush("setAll on empty");
        list.set(0, "one"); flush("set the same");
        Collections.swap(list, 0, 0); flush("swap same");
        list.setAll("3", "1", "2"); log.setLength(0);
        list.sort(Comparator.reverseOrder()); flush("sort reversed");
        list.removeIf(s -> s.compareTo("2") >= 0); flush("removeIf");

        ObservableList<String> source = FXCollections.observableArrayList("pear", "apple", "fig", "plum", "kiwi");
        FilteredList<String> filtered = new FilteredList<>(source, s -> s.length() == 4);
        SortedList<String> sorted = new SortedList<>(filtered, Comparator.naturalOrder());
        watch(filtered, "F"); watch(sorted, "S");
        flush("views " + filtered + " " + sorted);
        source.add("lime"); flush("source add lime");
        source.add("banana"); flush("source add banana");
        source.remove("pear"); flush("source remove pear");
        source.set(0, "date"); flush("source set 0 date");
        filtered.setPredicate(s -> s.length() <= 4); flush("predicate <= 4");
        sorted.setComparator(Comparator.reverseOrder()); flush("comparator reversed");
        FXCollections.sort(source); flush("source sorted");
        source.clear(); flush("source cleared");

        IntegerProperty a = new SimpleIntegerProperty(1), b = new SimpleIntegerProperty(2);
        NumberBinding sum = a.add(b);
        int[] computed = {0};
        IntegerBinding counted = Bindings.createIntegerBinding(() -> { ++computed[0]; return a.get() * 10; }, a);
        sum.addListener(o -> log.append("sum invalid; "));
        a.set(5); a.set(6); flush("invalidation without get");
        sum.getValue(); a.set(7); flush("after get, set");
        counted.addListener(o -> log.append("counted invalid; "));
        a.set(8); a.set(9); log.append("computed " + computed[0] + "; "); counted.get(); counted.get(); log.append("computed " + computed[0]); flush("lazy binding");
        counted.addListener((o, x, y) -> log.append("counted " + x + "->" + y + "; "));
        a.set(10); a.set(10); a.set(11); log.append("computed " + computed[0]); flush("with a change listener");
        StringProperty s1 = new SimpleStringProperty("one"), s2 = new SimpleStringProperty("two");
        s1.addListener((o, x, y) -> log.append("s1 " + x + "->" + y + "; "));
        s2.addListener((o, x, y) -> log.append("s2 " + x + "->" + y + "; "));
        s1.bindBidirectional(s2); flush("bindBidirectional");
        s1.set("x"); s2.set("y"); flush("both ways");
        s1.unbindBidirectional(s2); s1.set("z"); flush("unbound");
        s1.bind(s2); flush("bind");
        try { s1.set("w"); } catch (RuntimeException e) { log.append(e.getClass().getSimpleName() + ": " + e.getMessage()); } flush("set while bound");
        s2.set("y"); flush("set the same value");
        s1.unbind(); s2.set("v"); flush("after unbind");
        ObservableMap<String, Integer> map = FXCollections.observableHashMap();
        map.addListener((MapChangeListener<String, Integer>) c -> log.append((c.wasRemoved() ? "-" + c.getKey() + "=" + c.getValueRemoved() : "") + (c.wasAdded() ? "+" + c.getKey() + "=" + c.getValueAdded() : "") + "; "));
        map.put("a", 1); map.put("a", 2); map.put("a", 2); map.remove("a"); map.remove("a"); flush("map");
        ObservableSet<String> set = FXCollections.observableSet(new TreeSet<>());
        set.addListener((SetChangeListener<String>) c -> log.append((c.wasAdded() ? "+" + c.getElementAdded() : "-" + c.getElementRemoved()) + "; "));
        set.add("a"); set.add("a"); set.addAll(List.of("b", "c")); set.remove("b"); set.clear(); flush("set");
    }
}
