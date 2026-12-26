// SPDX-License-Identifier: MIT
// Bindings.select and its typed forms in JavaFX 21: the value through a chain a.b.c, with a null link, after a link changes,
// after the last property changes; invalidation events; and what is printed when a link is null.

import javafx.beans.binding.Bindings;
import javafx.beans.binding.BooleanBinding;
import javafx.beans.binding.DoubleBinding;
import javafx.beans.binding.ObjectBinding;
import javafx.beans.binding.StringBinding;
import javafx.beans.property.BooleanProperty;
import javafx.beans.property.DoubleProperty;
import javafx.beans.property.ObjectProperty;
import javafx.beans.property.SimpleBooleanProperty;
import javafx.beans.property.SimpleDoubleProperty;
import javafx.beans.property.SimpleObjectProperty;
import javafx.beans.property.SimpleStringProperty;
import javafx.beans.property.StringProperty;

public class SelectLab {
    public static class Address {
        private final StringProperty street = new SimpleStringProperty("Main");
        private final DoubleProperty number = new SimpleDoubleProperty(7);
        private final BooleanProperty valid = new SimpleBooleanProperty(true);
        public StringProperty streetProperty() { return street; }
        public DoubleProperty numberProperty() { return number; }
        public BooleanProperty validProperty() { return valid; }
    }

    public static class Person {
        private final ObjectProperty<Address> address = new SimpleObjectProperty<>(new Address());
        public ObjectProperty<Address> addressProperty() { return address; }
    }

    public static void main(String[] args) {
        ObjectProperty<Person> person = new SimpleObjectProperty<>(new Person());
        ObjectBinding<Object> street = Bindings.select(person, "address", "street");
        StringBinding streetString = Bindings.selectString(person, "address", "street");
        DoubleBinding number = Bindings.selectDouble(person, "address", "number");
        BooleanBinding valid = Bindings.selectBoolean(person, "address", "valid");
        int[] invalidations = {0};
        streetString.addListener(o -> invalidations[0]++);
        Runnable show = () -> System.out.println("select " + street.get() + " | string '" + streetString.get() + "' | double " + number.get() + " | boolean " + valid.get()
                + " | invalidations " + invalidations[0]);
        show.run();
        person.get().addressProperty().get().streetProperty().set("Side");
        System.out.println("-- street set to Side");
        show.run();
        Address other = new Address();
        other.streetProperty().set("Other");
        person.get().addressProperty().set(other);
        System.out.println("-- address replaced");
        show.run();
        System.out.println("-- address null");
        person.get().addressProperty().set(null);
        show.run();
        System.out.println("-- person null");
        person.set(null);
        show.run();
        System.out.println("-- person back");
        person.set(new Person());
        show.run();
        System.out.println("-- old address changed (must not count)");
        other.streetProperty().set("Gone");
        show.run();
    }
}
