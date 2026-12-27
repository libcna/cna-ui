// SPDX-License-Identifier: MIT
// JavaFX 21: where a wrapping IntegerSpinnerValueFactory (0..10, and 3..7) and DoubleSpinnerValueFactory (0..1 by 0.25) land after
// increments and decrements of many steps.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.control.SpinnerValueFactory;
import javafx.stage.Stage;

public class SpinnerWrapLab extends Application {
    @Override
    public void start(Stage stage) {
        int[][] ranges = {{0, 10}, {3, 7}};
        for (int[] r : ranges) {
            for (int from : new int[]{r[0], r[0] + 2, r[1]}) {
                StringBuilder up = new StringBuilder(), down = new StringBuilder();
                for (int k = 1; k <= 25; k++) {
                    SpinnerValueFactory.IntegerSpinnerValueFactory f = new SpinnerValueFactory.IntegerSpinnerValueFactory(r[0], r[1], from);
                    f.setWrapAround(true);
                    f.increment(k);
                    up.append(" ").append(f.getValue());
                    f = new SpinnerValueFactory.IntegerSpinnerValueFactory(r[0], r[1], from);
                    f.setWrapAround(true);
                    f.decrement(k);
                    down.append(" ").append(f.getValue());
                }
                System.out.println(r[0] + ".." + r[1] + " from " + from + " increment(1..25):" + up);
                System.out.println(r[0] + ".." + r[1] + " from " + from + " decrement(1..25):" + down);
            }
        }
        StringBuilder up = new StringBuilder(), down = new StringBuilder();
        for (int k = 1; k <= 12; k++) {
            SpinnerValueFactory.DoubleSpinnerValueFactory f = new SpinnerValueFactory.DoubleSpinnerValueFactory(0, 1, 0.5, 0.25);
            f.setWrapAround(true);
            f.increment(k);
            up.append(" ").append(f.getValue());
            f = new SpinnerValueFactory.DoubleSpinnerValueFactory(0, 1, 0.5, 0.25);
            f.setWrapAround(true);
            f.decrement(k);
            down.append(" ").append(f.getValue());
        }
        System.out.println("double 0..1 by 0.25 from 0.5 increment(1..12):" + up);
        System.out.println("double 0..1 by 0.25 from 0.5 decrement(1..12):" + down);
        Platform.exit();
    }
}
