// SPDX-License-Identifier: MIT
// JavaFX 21: the tick marks (value, label, position) of a NumberAxis whose bounds are not multiples of its tick unit, laid out at a
// height of 135, and their minor tick marks.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Side;
import javafx.scene.Scene;
import javafx.scene.chart.Axis;
import javafx.scene.chart.NumberAxis;
import javafx.scene.layout.Pane;
import javafx.stage.Stage;

public class AxisTicksLab extends Application {
    static void show(Pane root, String what, double lower, double upper, double unit, Side side) {
        NumberAxis a = new NumberAxis(lower, upper, unit);
        a.setSide(side);
        root.getChildren().setAll(a);
        if (side.isVertical()) a.resize(40, 135); else a.resize(135, 30);
        a.applyCss();
        a.layout();
        StringBuilder s = new StringBuilder(what + " -> ");
        for (Axis.TickMark<Number> m : a.getTickMarks()) s.append(String.format(" %s@%.1f", m.getValue(), m.getPosition()));
        System.out.println(s);
    }

    @Override
    public void start(Stage stage) {
        Pane root = new Pane();
        stage.setScene(new Scene(root, 300, 300));
        stage.show();
        Platform.runLater(() -> {
            show(root, "left 2.5..7.5 by 2", 2.5, 7.5, 2, Side.LEFT);
            show(root, "left 0..10 by 2", 0, 10, 2, Side.LEFT);
            show(root, "left 1..10 by 3", 1, 10, 3, Side.LEFT);
            show(root, "left -3.5..3.5 by 2", -3.5, 3.5, 2, Side.LEFT);
            show(root, "left 2.5..7.5 by 1", 2.5, 7.5, 1, Side.LEFT);
            show(root, "left 0.5..10.5 by 5", 0.5, 10.5, 5, Side.LEFT);
            show(root, "left 2.25..3.5 by 0.5", 2.25, 3.5, 0.5, Side.LEFT);
            show(root, "left 1.5..9 by 2.5", 1.5, 9, 2.5, Side.LEFT);
            show(root, "bottom 2.5..7.5 by 2", 2.5, 7.5, 2, Side.BOTTOM);
            show(root, "bottom 0.3..1.1 by 0.25", 0.3, 1.1, 0.25, Side.BOTTOM);
            Platform.exit();
        });
    }
}
