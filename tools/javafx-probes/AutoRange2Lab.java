// SPDX-License-Identifier: MIT
// The padding of NumberAxis's own range in JavaFX 21: a vertical axis 300 long given data from 0 (or a negative minimum)
// to maxima in fine steps. Prints min, max -> lower, upper, unit.

import java.util.List;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Side;
import javafx.scene.Scene;
import javafx.scene.chart.NumberAxis;
import javafx.scene.layout.Pane;
import javafx.stage.Stage;

public class AutoRange2Lab extends Application {
    static void measure(Pane pane, Side side, double length, double min, double max) {
        NumberAxis axis = new NumberAxis();
        axis.setSide(side);
        axis.setAnimated(false);
        pane.getChildren().setAll(axis);
        if (side == Side.BOTTOM) axis.resize(length, 40); else axis.resize(60, length);
        axis.invalidateRange(List.of(min, max));
        axis.requestAxisLayout();
        axis.layout();
        System.out.println(side + " " + length + " " + min + ".." + max + " -> " + axis.getLowerBound() + " " + axis.getUpperBound() + " " + axis.getTickUnit());
    }

    @Override
    public void start(Stage stage) {
        Pane pane = new Pane();
        stage.setScene(new Scene(pane, 1000, 1000));
        stage.show();
        for (double max = 36; max <= 38.01; max += 0.1)
            measure(pane, Side.LEFT, 300, 0, max);
        for (double max = 172; max <= 200.01; max += 1)
            measure(pane, Side.LEFT, 410, 0, max);
        for (double min = -36; min >= -42.01; min -= 0.5)
            measure(pane, Side.LEFT, 300, min, 60);
        for (double max = 0.30; max <= 0.4001; max += 0.005)
            measure(pane, Side.LEFT, 300, 0, max);
        Platform.exit();
    }
}
