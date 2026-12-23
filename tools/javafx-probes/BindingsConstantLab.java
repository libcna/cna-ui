import javafx.beans.binding.*;
import javafx.beans.property.*;
import javafx.beans.value.ObservableNumberValue;

/** Bindings.add, subtract, multiply, divide, max and min with a constant on either side: the kind of the binding and its value. */
public class BindingsConstantLab {
    static String kind(Object binding) {
        String name = binding.getClass().getSuperclass().getSimpleName();
        return name.isEmpty() ? binding.getClass().getSimpleName() : name;
    }
    static void show(String what, NumberBinding b) { System.out.println(what + " = " + b.getValue() + " (" + kind(b) + ")"); }
    public static void main(String[] args) {
        IntegerProperty i = new SimpleIntegerProperty(7);
        LongProperty l = new SimpleLongProperty(7);
        FloatProperty f = new SimpleFloatProperty(7.5f);
        DoubleProperty d = new SimpleDoubleProperty(7.5);
        show("add(i, 2)", Bindings.add(i, 2));
        show("add(2, i)", Bindings.add(2, i));
        show("add(i, 2L)", Bindings.add(i, 2L));
        show("add(i, 2.5f)", Bindings.add(i, 2.5f));
        show("add(i, 2.5)", Bindings.add(i, 2.5));
        show("add(l, 2)", Bindings.add(l, 2));
        show("add(f, 2)", Bindings.add(f, 2));
        show("add(f, 2L)", Bindings.add(f, 2L));
        show("add(d, 2f)", Bindings.add(d, 2f));
        show("subtract(i, 2)", Bindings.subtract(i, 2));
        show("subtract(2, i)", Bindings.subtract(2, i));
        show("multiply(d, 2)", Bindings.multiply(d, 2));
        show("multiply(3.0, i)", Bindings.multiply(3.0, i));
        show("divide(i, 2)", Bindings.divide(i, 2));
        show("divide(20, i)", Bindings.divide(20, i));
        show("divide(i, 2.0)", Bindings.divide(i, 2.0));
        show("divide(l, 2)", Bindings.divide(l, 2));
        show("max(i, 9)", Bindings.max(i, 9));
        show("max(9.5, i)", Bindings.max(9.5, i));
        show("min(i, 3L)", Bindings.min(i, 3L));
        show("min(3f, d)", Bindings.min(3f, d));
        try {
            System.out.println("divide(i, 0) = " + Bindings.divide(i, 0).getValue());
        } catch (Exception e) {
            System.out.println("divide(i, 0) throws " + e.getClass().getSimpleName() + ": " + e.getMessage());
        }
        System.out.println("divide(d, 0) = " + Bindings.divide(d, 0).getValue());
        i.set(10);
        System.out.println("after i = 10: add(i, 2) is recomputed: " + Bindings.add(i, 2).getValue());
    }
}
