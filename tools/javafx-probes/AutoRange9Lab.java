// SPDX-License-Identifier: MIT
// The automatic ranges of tests/unit/ChartTests.cpp (AutomaticRangesAreThoseOfJavaFX) measured as AutoRange8Lab
// measures: a vertical axis 50 wide alone in a pane, its style applied, laid out. Prints min, max, length, forceZeroInRange
// -> lower, upper, unit, and the font of the labels.

import java.util.List;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Side;
import javafx.scene.Scene;
import javafx.scene.chart.NumberAxis;
import javafx.scene.layout.Pane;
import javafx.stage.Stage;

public class AutoRange9Lab extends Application {
    @Override
    public void start(Stage stage) {
        Pane pane = new Pane();
        stage.setScene(new Scene(pane, 1000, 1000));
        stage.show();
        double[][] cases = {{0, 1, 300, 1}, {0, 10, 300, 1}, {3, 17, 300, 1}, {3, 17, 300, 0}, {3, 17, 600, 0}, {-5, 42, 300, 1}, {-5, 42, 600, 1}, {0, 97, 300, 1},
                            {0, 97, 600, 1}, {100, 103, 300, 0}, {0, 12345, 300, 1}, {5, 5, 300, 1}, {-30, -10, 300, 0}, {-30, -10, 600, 1}, {1e6, 5e6, 600, 0}, {8, 95, 600, 0}};
        for (double[] c : cases) {
            NumberAxis axis = new NumberAxis();
            axis.setSide(Side.LEFT);
            axis.setAnimated(false);
            axis.setForceZeroInRange(c[3] != 0);
            pane.getChildren().setAll(axis);
            axis.resize(50, c[2]);
            axis.invalidateRange(List.of(c[0], c[1]));
            axis.requestAxisLayout();
            pane.applyCss();
            axis.layout();
            System.out.println(c[0] + " " + c[1] + " " + c[2] + " " + (c[3] != 0) + " -> " + axis.getLowerBound() + " " + axis.getUpperBound() + " " + axis.getTickUnit() + " font "
                               + axis.getTickLabelFont().getSize());
        }
        Platform.exit();
    }
}
