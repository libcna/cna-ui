// SPDX-License-Identifier: MIT
// The tick unit NumberAxis of JavaFX 21 chooses by itself, with the labels it then shows: an axis alone in a pane, given
// data by invalidateRange(), laid out twice. Prints side, length, font size, min, max -> lower, upper, unit, and the labels
// with their widths and heights.

import java.util.List;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Side;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.chart.NumberAxis;
import javafx.scene.layout.Pane;
import javafx.scene.text.Font;
import javafx.scene.text.Text;
import javafx.stage.Stage;

public class AutoRange3Lab extends Application {
    static void measure(Pane pane, Side side, double length, double font, double min, double max) {
        NumberAxis axis = new NumberAxis();
        axis.setSide(side);
        axis.setAnimated(false);
        if (font > 0) axis.setTickLabelFont(Font.font("System", font));
        pane.getChildren().setAll(axis);
        if (side == Side.BOTTOM) axis.resize(length, 40); else axis.resize(60, length);
        axis.invalidateRange(List.of(min, max));
        axis.requestAxisLayout();
        pane.applyCss();
        axis.layout();
        axis.layout();
        StringBuilder labels = new StringBuilder();
        double widest = 0, tallest = 0;
        for (Node n : axis.getChildrenUnmodifiable())
            if (n instanceof Text t && t.isVisible()) {
                widest = Math.max(widest, t.getLayoutBounds().getWidth());
                tallest = Math.max(tallest, t.getLayoutBounds().getHeight());
                labels.append(' ').append(t.getText());
            }
        System.out.println(String.format("%s %s %s %s..%s -> %s %s %s | widest %.2f tallest %.2f |%s", side, length, font, min, max, axis.getLowerBound(), axis.getUpperBound(),
                                         axis.getTickUnit(), widest, tallest, labels));
    }

    @Override
    public void start(Stage stage) {
        Pane pane = new Pane();
        stage.setScene(new Scene(pane, 1000, 1000));
        stage.show();
        for (double length : new double[] {300, 350, 410, 450, 500})
            for (double max : new double[] {9, 180, 37, 0.37, 2800, 120})
                measure(pane, Side.BOTTOM, length, 0, 0, max);
        for (double font : new double[] {8, 13, 20})
            for (double length : new double[] {200, 300, 410})
                for (double max : new double[] {9, 180, 37})
                    measure(pane, Side.LEFT, length, font, 0, max);
        Platform.exit();
    }
}
