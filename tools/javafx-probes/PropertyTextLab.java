import javafx.beans.binding.*;
import javafx.beans.property.*;
import javafx.collections.FXCollections;

/** What toString() of the properties tells: their kind, bean, name, binding and value. */
public class PropertyTextLab {
    static class Bean {
        @Override public String toString() { return "TheBean"; }
    }
    static void p(Object o) { System.out.println(o); }
    public static void main(String[] args) {
        Bean bean = new Bean();
        p(new SimpleIntegerProperty(10));
        p(new SimpleIntegerProperty(bean, "count", 10));
        p(new SimpleIntegerProperty(null, "count", 10));
        p(new SimpleIntegerProperty(bean, "", 10));
        p(new SimpleDoubleProperty(1.5));
        p(new SimpleDoubleProperty(100));
        p(new SimpleFloatProperty(2.25f));
        p(new SimpleLongProperty(7));
        p(new SimpleBooleanProperty(true));
        p(new SimpleStringProperty("text"));
        p(new SimpleStringProperty());
        p(new SimpleObjectProperty<>(bean));
        p(new SimpleObjectProperty<>());
        p(new SimpleListProperty<>(FXCollections.observableArrayList("a", "b")));
        p(new SimpleListProperty<String>());
        p(new SimpleSetProperty<>(FXCollections.observableSet("a")));
        p(new SimpleMapProperty<>(FXCollections.observableHashMap()));
        IntegerProperty source = new SimpleIntegerProperty(3);
        IntegerProperty bound = new SimpleIntegerProperty(bean, "bound", 1);
        bound.bind(source);
        p(bound);
        source.set(4);
        p(bound);
        bound.get();
        p(bound);
        StringProperty boundText = new SimpleStringProperty();
        boundText.bind(new SimpleStringProperty("x"));
        p(boundText);
        ReadOnlyIntegerWrapper wrapper = new ReadOnlyIntegerWrapper(bean, "wrapped", 5);
        p(wrapper);
        p(wrapper.getReadOnlyProperty());
        ReadOnlyStringWrapper text = new ReadOnlyStringWrapper("w");
        p(text.getReadOnlyProperty());
        p(new ReadOnlyObjectWrapper<>(bean, "o", "v").getReadOnlyProperty());
        p(IntegerProperty.integerProperty(new SimpleObjectProperty<>(2)));
        p(new SimpleIntegerProperty(1).add(2));
        p(new SimpleIntegerProperty(1).asString());
        p(Bindings.createIntegerBinding(() -> 1));
        IntegerBinding b = new SimpleIntegerProperty(1).add(2);
        b.get();
        p(b);
    }
}
