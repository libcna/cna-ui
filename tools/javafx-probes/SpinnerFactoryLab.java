// SPDX-License-Identifier: MIT
// SpinnerValueFactory in JavaFX 21: steps, wrapping around, the clamping of values set from outside, the text of the double
// factory, and the list factory.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.collections.FXCollections;
import javafx.scene.control.SpinnerValueFactory;
import javafx.stage.Stage;

public class SpinnerFactoryLab extends Application {
    @Override
    public void start(Stage stage) {
        SpinnerValueFactory.IntegerSpinnerValueFactory i = new SpinnerValueFactory.IntegerSpinnerValueFactory(0, 10, 8, 3);
        System.out.println("int initial " + i.getValue());
        i.increment(1);
        System.out.println("int +1 step (3) from 8 -> " + i.getValue());
        i.increment(1);
        System.out.println("int +1 again -> " + i.getValue());
        i.decrement(5);
        System.out.println("int -5 steps -> " + i.getValue());
        i.setWrapAround(true);
        i.setValue(8);
        i.increment(1);
        System.out.println("wrap: 8 +3 -> " + i.getValue());
        i.setValue(1);
        i.decrement(1);
        System.out.println("wrap: 1 -3 -> " + i.getValue());
        i.setValue(10);
        i.increment(2);
        System.out.println("wrap: 10 +6 -> " + i.getValue());
        i.setValue(20);
        System.out.println("set 20 -> " + i.getValue());
        i.setValue(-5);
        System.out.println("set -5 -> " + i.getValue());
        i.setMax(5);
        System.out.println("value after max 5 (value was " + "?" + ") -> " + i.getValue());
        i.setValue(4);
        i.setMin(6);
        System.out.println("min 6 above max 5: min " + i.getMin() + " max " + i.getMax() + " value " + i.getValue());

        SpinnerValueFactory.DoubleSpinnerValueFactory d = new SpinnerValueFactory.DoubleSpinnerValueFactory(0, 1, 0.5, 0.1);
        d.increment(3);
        System.out.println("double 0.5 +3*0.1 -> " + d.getValue() + " text " + d.getConverter().toString(d.getValue()));
        d.increment(5);
        System.out.println("double +5*0.1 -> " + d.getValue() + " text " + d.getConverter().toString(d.getValue()));
        d.setValue(0.123456);
        System.out.println("double 0.123456 text " + d.getConverter().toString(d.getValue()) + ", from text '0.75' " + d.getConverter().fromString("0.75"));
        d.setWrapAround(true);
        d.setValue(0.95);
        d.increment(1);
        System.out.println("double wrap 0.95 +0.1 -> " + d.getValue());
        d.setValue(0.05);
        d.decrement(1);
        System.out.println("double wrap 0.05 -0.1 -> " + d.getValue());

        SpinnerValueFactory.ListSpinnerValueFactory<String> l = new SpinnerValueFactory.ListSpinnerValueFactory<>(FXCollections.observableArrayList("a", "b", "c", "d"));
        System.out.println("list initial " + l.getValue());
        l.increment(2);
        System.out.println("list +2 -> " + l.getValue());
        l.increment(5);
        System.out.println("list +5 -> " + l.getValue());
        l.setWrapAround(true);
        l.increment(1);
        System.out.println("list wrap +1 from d -> " + l.getValue());
        l.decrement(1);
        System.out.println("list wrap -1 from a -> " + l.getValue());
        l.setValue("zz");
        System.out.println("list set zz -> " + l.getValue());
        l.getItems().remove("zz");
        l.getItems().remove("a");
        System.out.println("list after removing a -> " + l.getValue());
        Platform.exit();
    }
}
