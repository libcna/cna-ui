// SPDX-License-Identifier: MIT
// How a horizontal NumberAxis of JavaFX 21 settles on its tick unit pass after pass: an axis alone in a pane, given data
// from 0 to max, laid out six times. Prints after each pass the unit and the widest, the average and the first and last
// widths of its tick labels.

import java.util.ArrayList;
import java.util.List;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Side;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.chart.NumberAxis;
import javafx.scene.layout.Pane;
import javafx.scene.text.Text;
import javafx.stage.Stage;

public class AutoRange5Lab extends Application {
    @Override
    public void start(Stage stage) {
        Pane pane = new Pane();
        stage.setScene(new Scene(pane, 1000, 1000));
        stage.show();
        double[][] cases = {{350, 37}, {410, 37}, {300, 2800}, {500, 0.37}, {410, 9}, {450, 9}, {410, 180}, {300, 120}, {200, 37}, {600, 0.37}, {700, 0.37}, {800, 0.37}};
        for (double[] c : cases) {
            NumberAxis axis = new NumberAxis();
            axis.setSide(Side.BOTTOM);
            axis.setAnimated(false);
            pane.getChildren().setAll(axis);
            axis.resize(c[0], 40);
            axis.invalidateRange(List.of(0.0, c[1]));
            StringBuilder sb = new StringBuilder(c[0] + " 0.." + c[1] + ":");
            for (int i = 0; i < 6; i++) {
                axis.requestAxisLayout();
                pane.applyCss();
                axis.layout();
                List<Double> widths = new ArrayList<>();
                for (Node n : axis.getChildrenUnmodifiable())
                    if (n instanceof Text t)
                        widths.add(t.getLayoutBounds().getWidth());
                double max = widths.stream().mapToDouble(Double::doubleValue).max().orElse(0);
                double avg = widths.stream().mapToDouble(Double::doubleValue).average().orElse(0);
                sb.append(String.format(" | u=%s n=%d max %.2f avg %.2f", axis.getTickUnit(), widths.size(), max, avg));
            }
            System.out.println(sb);
        }
        Platform.exit();
    }
}
