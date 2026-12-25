// SPDX-License-Identifier: MIT
// The tick unit a vertical NumberAxis of JavaFX 21 chooses by itself, for many lengths and fonts: an axis alone in a pane,
// given data from 0 to max, laid out four times. Prints font, height of a label, length, max -> unit, intervals.

import java.util.List;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Side;
import javafx.scene.Scene;
import javafx.scene.chart.NumberAxis;
import javafx.scene.layout.Pane;
import javafx.scene.text.Font;
import javafx.scene.text.Text;
import javafx.stage.Stage;

public class AutoRange4Lab extends Application {
    @Override
    public void start(Stage stage) {
        Pane pane = new Pane();
        stage.setScene(new Scene(pane, 1000, 1000));
        stage.show();
        for (double font : new double[] {8, 10.833333, 13, 20})
            for (double length = 60; length <= 800; length += 10)
                for (double max : new double[] {9, 37, 180, 2800, 0.37, 1e6}) {
                    NumberAxis axis = new NumberAxis();
                    axis.setSide(Side.LEFT);
                    axis.setAnimated(false);
                    axis.setTickLabelFont(Font.font("System", font));
                    pane.getChildren().setAll(axis);
                    axis.resize(60, length);
                    axis.invalidateRange(List.of(0.0, max));
                    for (int i = 0; i < 4; i++) {
                        axis.requestAxisLayout();
                        pane.applyCss();
                        axis.layout();
                    }
                    Text t = new Text("0");
                    t.setFont(axis.getTickLabelFont());
                    System.out.println(font + " " + t.getLayoutBounds().getHeight() + " " + length + " " + max + " " + axis.getTickUnit() + " "
                                       + Math.round((axis.getUpperBound() - axis.getLowerBound()) / axis.getTickUnit()));
                }
        Platform.exit();
    }
}
