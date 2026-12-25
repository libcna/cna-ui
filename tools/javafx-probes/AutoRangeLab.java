// SPDX-License-Identifier: MIT
// How a NumberAxis of JavaFX 21 chooses its range and tick unit by itself: an axis alone in a pane of a given length,
// given data from min to max by invalidateRange(), laid out. Prints side, length, min, max -> lower, upper, unit, and the
// size of the widest and tallest tick label.

import java.util.List;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Side;
import javafx.scene.Scene;
import javafx.scene.chart.Axis;
import javafx.scene.chart.NumberAxis;
import javafx.scene.text.Text;
import javafx.scene.layout.Pane;
import javafx.stage.Stage;

public class AutoRangeLab extends Application {
    @Override
    public void start(Stage stage) {
        Pane pane = new Pane();
        stage.setScene(new Scene(pane, 1000, 1000));
        stage.show();
        double[][] data = {{0, 9}, {0, 10}, {0, 37}, {0, 120}, {0, 180}, {0, 199}, {0, 201}, {0, 2800}, {0, 5000}, {0, 0.37}, {3, 97}, {-40, 60}, {-100, 100},
                           {1950, 2150}, {0, 1e6}, {12, 13}, {0, 3}};
        for (Side side : new Side[] {Side.BOTTOM, Side.LEFT})
            for (double length : new double[] {100, 200, 300, 350, 410, 500, 800})
                for (double[] d : data) {
                    NumberAxis axis = new NumberAxis();
                    axis.setSide(side);
                    axis.setAnimated(false);
                    pane.getChildren().setAll(axis);
                    if (side == Side.BOTTOM) axis.resize(length, 40); else axis.resize(60, length);
                    axis.invalidateRange(List.of(d[0], d[1]));
                    axis.requestAxisLayout();
                    axis.layout();
                    double widest = 0, tallest = 0;
                    for (Axis.TickMark<Number> mark : axis.getTickMarks()) {
                        Text text = new Text(mark.getLabel());
                        text.setFont(axis.getTickLabelFont());
                        widest = Math.max(widest, text.getLayoutBounds().getWidth());
                        tallest = Math.max(tallest, text.getLayoutBounds().getHeight());
                    }
                    System.out.println(side + " " + length + " " + d[0] + ".." + d[1] + " -> " + axis.getLowerBound() + " " + axis.getUpperBound() + " " + axis.getTickUnit()
                                       + String.format(" | labels %.2fx%.2f", widest, tallest));
                }
        Platform.exit();
    }
}
