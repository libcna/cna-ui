// SPDX-License-Identifier: MIT
// The tick unit a horizontal NumberAxis of JavaFX 21 chooses by itself, for many lengths and data ranges, with the labels
// it shows: an axis alone in a pane, laid out. Prints length, min, max -> lower, upper, unit | the labels.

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

public class AutoRange6Lab extends Application {
    @Override
    public void start(Stage stage) {
        Pane pane = new Pane();
        stage.setScene(new Scene(pane, 1000, 1000));
        stage.show();
        // the widths of the characters of labels in the axis's font
        Text probe = new Text();
        probe.setFont(new NumberAxis().getTickLabelFont());
        StringBuilder chars = new StringBuilder("widths");
        for (String s : new String[] {"0", ".", ",", "-", "E"}) {
            probe.setText(s);
            chars.append(' ').append(s).append('=').append(probe.getLayoutBounds().getWidth());
        }
        System.out.println(chars + " font " + probe.getFont().getSize());
        double[][] data = {{0, 9}, {0, 37}, {0, 180}, {0, 2800}, {0, 0.37}, {-40, 60}, {-1300, 2700}, {0, 12345}, {0, 1.2}, {-0.37, 0.12}, {0, 77}, {-7, 3}};
        for (double length = 100; length <= 800; length += 10)
            for (double[] d : data) {
                NumberAxis axis = new NumberAxis();
                axis.setSide(Side.BOTTOM);
                axis.setAnimated(false);
                pane.getChildren().setAll(axis);
                axis.resize(length, 40);
                axis.invalidateRange(List.of(d[0], d[1]));
                axis.requestAxisLayout();
                pane.applyCss();
                axis.layout();
                StringBuilder labels = new StringBuilder();
                for (Node n : axis.getChildrenUnmodifiable())
                    if (n instanceof Text t)
                        labels.append(' ').append(t.getText());
                System.out.println(length + " " + d[0] + " " + d[1] + " -> " + axis.getLowerBound() + " " + axis.getUpperBound() + " " + axis.getTickUnit() + " |" + labels);
            }
        Platform.exit();
    }
}
