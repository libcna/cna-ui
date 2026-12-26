// SPDX-License-Identifier: MIT
// Binding.unbind in JavaFX 21: a DoubleBinding of a + b that unbinds a stops hearing a but still hears b; one bound twice to the same
// property and unbound once.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.beans.binding.DoubleBinding;
import javafx.beans.property.SimpleDoubleProperty;
import javafx.stage.Stage;

public class UnbindLab extends Application {
    static int computed = 0;

    @Override
    public void start(Stage stage) {
        SimpleDoubleProperty a = new SimpleDoubleProperty(1), b = new SimpleDoubleProperty(10);
        DoubleBinding sum = new DoubleBinding() {
            {
                bind(a, b);
            }
            @Override
            protected double computeValue() {
                computed++;
                return a.get() + b.get();
            }
            public void drop() {
                unbind(a);
            }
        };
        System.out.println("sum " + sum.get() + " valid " + sum.isValid());
        try {
            sum.getClass().getMethod("drop").invoke(sum);
        } catch (Exception e) {
            throw new RuntimeException(e);
        }
        a.set(2);
        System.out.println("after unbind(a), a = 2: valid " + sum.isValid() + " sum " + sum.get());
        b.set(20);
        System.out.println("b = 20: valid " + sum.isValid() + " sum " + sum.get());
        a.set(3);
        System.out.println("a = 3: valid " + sum.isValid() + " sum " + sum.get());

        SimpleDoubleProperty c = new SimpleDoubleProperty(1);
        DoubleBinding twice = new DoubleBinding() {
            {
                bind(c, c);
            }
            @Override
            protected double computeValue() {
                return c.get();
            }
            public void drop() {
                unbind(c);
            }
        };
        twice.get();
        try {
            twice.getClass().getMethod("drop").invoke(twice);
        } catch (Exception e) {
            throw new RuntimeException(e);
        }
        c.set(2);
        System.out.println("bound twice to c, unbound once, c = 2: valid " + twice.isValid() + " value " + twice.get());
        System.out.println("dependencies of a binding of one's own: " + sum.getDependencies());
        Platform.exit();
    }
}
