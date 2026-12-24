import javafx.beans.property.*;
import javafx.collections.*;

/** What the listeners of a ListProperty, SetProperty and MapProperty hear when the content or the collection changes. */
public class CollectionPropertyLab {
    static void p(String s) { System.out.println(s); }
    public static void main(String[] args) {
        ListProperty<String> lp = new SimpleListProperty<>(FXCollections.observableArrayList("a"));
        lp.addListener((javafx.beans.InvalidationListener) o -> p("  invalidated"));
        lp.addListener((javafx.beans.value.ChangeListener<ObservableList<String>>) (o, a, b) -> p("  changed old " + a + " new " + b + " same " + (a == b)));
        lp.addListener((ListChangeListener<String>) c -> {
            while (c.next())
                p("  list change from " + c.getFrom() + " to " + c.getTo() + " removed " + c.getRemoved() + " added " + (c.wasAdded() ? c.getAddedSubList() : "[]")
                  + " replaced " + c.wasReplaced() + " list is the property " + (c.getList() == lp));
        });
        p("add b"); lp.add("b");
        p("set [x, y]"); ObservableList<String> other = FXCollections.observableArrayList("x", "y"); lp.set(other);
        p("set the same list"); lp.set(other);
        p("set an equal list"); lp.set(FXCollections.observableArrayList("x", "y"));
        p("set null"); lp.set(null);
        p("set [z]"); lp.set(FXCollections.observableArrayList("z"));
        p("set empty"); lp.set(FXCollections.observableArrayList());
        p("old list changed"); other.add("w");
        ListProperty<String> source = new SimpleListProperty<>(FXCollections.observableArrayList("s"));
        p("bind to [s]"); lp.bind(source);
        p("get"); lp.get();
        p("source set [t]"); source.set(FXCollections.observableArrayList("t"));
        p("get"); lp.get();
        p("source content add u"); source.add("u");
        lp.unbind();

        SetProperty<String> sp = new SimpleSetProperty<>(FXCollections.observableSet("a"));
        sp.addListener((javafx.beans.value.ChangeListener<ObservableSet<String>>) (o, a, b) -> p("  set changed old " + a + " new " + b));
        sp.addListener((SetChangeListener<String>) c -> p("  set change " + (c.wasAdded() ? "added " + c.getElementAdded() : "") + (c.wasRemoved() ? "removed " + c.getElementRemoved() : "") + " set is the property " + (c.getSet() == sp)));
        p("set add b"); sp.add("b");
        p("set set [x]"); sp.set(FXCollections.observableSet("x"));
        p("set set null"); sp.set(null);

        MapProperty<String, Integer> mp = new SimpleMapProperty<>(FXCollections.observableHashMap());
        mp.put("a", 1);
        mp.addListener((javafx.beans.value.ChangeListener<ObservableMap<String, Integer>>) (o, a, b) -> p("  map changed old " + a + " new " + b));
        mp.addListener((MapChangeListener<String, Integer>) c -> p("  map change key " + c.getKey() + (c.wasRemoved() ? " removed " + c.getValueRemoved() : "") + (c.wasAdded() ? " added " + c.getValueAdded() : "")));
        p("map put b"); mp.put("b", 2);
        ObservableMap<String, Integer> m2 = FXCollections.observableHashMap(); m2.put("x", 9);
        p("map set {x=9}"); mp.set(m2);
    }
}
