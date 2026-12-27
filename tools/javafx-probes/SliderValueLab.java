// SPDX-License-Identifier: MIT
// JavaFX 21: the value of a Slider and a ScrollBar through set values out of range, increments, adjustValue, snapping to ticks and
// changes of min and max under the value.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.ScrollBar;
import javafx.scene.control.Slider;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class SliderValueLab extends Application {
    static Slider s;
    static ScrollBar b;

    static void st(String what, Runnable r) {
        try {
            r.run();
            s.getScene().getRoot().applyCss();
            s.getScene().getRoot().layout();
        } catch (Exception e) {
            System.out.println(what + " -> " + e.getClass().getSimpleName() + ": " + e.getMessage());
            return;
        }
        System.out.println(what + " -> slider " + s.getMin() + ".." + s.getMax() + " value " + s.getValue() + "; scroll bar " + b.getMin() + ".." + b.getMax() + " value " + b.getValue());
    }

    @Override
    public void start(Stage stage) {
        s = new Slider(0, 100, 50);
        b = new ScrollBar();
        stage.setScene(new Scene(new VBox(s, b), 300, 100));
        stage.show();
        Platform.runLater(() -> {
            st("made", () -> {});
            st("setValue(150)", () -> { s.setValue(150); b.setValue(150); });
            st("setValue(-20)", () -> { s.setValue(-20); b.setValue(-20); });
            st("setValue(NaN)", () -> { s.setValue(Double.NaN); b.setValue(Double.NaN); });
            st("setValue(33.3)", () -> { s.setValue(33.3); b.setValue(33.3); });
            st("increment()", () -> { s.increment(); b.increment(); });
            st("decrement() twice", () -> { s.decrement(); s.decrement(); b.decrement(); b.decrement(); });
            st("setBlockIncrement(30), increment()", () -> { s.setBlockIncrement(30); s.increment(); b.setUnitIncrement(30); b.increment(); });
            st("adjustValue(77.7)", () -> { s.adjustValue(77.7); b.adjustValue(0.777); });
            st("adjustValue(200)", () -> { s.adjustValue(200); b.adjustValue(2); });
            st("setMajorTickUnit(25), snap, setValue(40)", () -> { s.setMajorTickUnit(25); s.setMinorTickCount(0); s.setSnapToTicks(true); s.setValue(40); b.setValue(40); });
            st("adjustValue(40)", () -> { s.adjustValue(40); b.adjustValue(0.4); });
            st("increment() snapping", () -> { s.increment(); b.increment(); });
            st("setMinorTickCount(4), adjustValue(41)", () -> { s.setMinorTickCount(4); s.adjustValue(41); b.adjustValue(0.41); });
            st("setMax(30)", () -> { s.setMax(30); b.setMax(30); });
            st("setMin(50), above max", () -> { s.setMin(50); b.setMin(50); });
            st("setMax(80)", () -> { s.setMax(80); b.setMax(80); });
            st("setMin(0), setValue(10)", () -> { s.setMin(0); b.setMin(0); s.setValue(10); b.setValue(10); });
            st("setMin(20)", () -> { s.setMin(20); b.setMin(20); });
            Platform.exit();
        });
    }
}
