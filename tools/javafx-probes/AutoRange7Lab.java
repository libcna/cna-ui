// SPDX-License-Identifier: MIT
// Whether the tick unit a horizontal NumberAxis of JavaFX 21 chooses depends on what it showed before: the same data on a
// fresh axis and on one that first showed other data. Prints before -> data: unit | labels.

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

public class AutoRange7Lab extends Application {
    static void show(Pane pane, NumberAxis axis, double min, double max) {
        axis.invalidateRange(List.of(min, max));
        for (int i = 0; i < 3; i++) {
            axis.requestAxisLayout();
            pane.applyCss();
            axis.layout();
        }
    }

    @Override
    public void start(Stage stage) {
        Pane pane = new Pane();
        stage.setScene(new Scene(pane, 1000, 1000));
        stage.show();
        double[][] cases = {{330, 0, 12345}, {340, 0, 12345}, {210, 0, 0.37}, {510, 0, 0.37}, {160, -0.37, 0.12}, {270, 0, 2800}, {130, 0, 2800}, {240, -7, 3}, {370, 0, 37}};
        double[][] before = {{}, {0, 9}, {0, 0.375}, {-1500, 13000}};
        for (double[] c : cases) {
            StringBuilder sb = new StringBuilder(c[0] + " " + c[1] + ".." + c[2] + ":");
            for (double[] b : before) {
                NumberAxis axis = new NumberAxis();
                axis.setSide(Side.BOTTOM);
                axis.setAnimated(false);
                pane.getChildren().setAll(axis);
                axis.resize(c[0], 40);
                if (b.length > 0) show(pane, axis, b[0], b[1]);
                show(pane, axis, c[1], c[2]);
                sb.append(String.format(" | after %s: u=%s", b.length == 0 ? "nothing" : b[0] + ".." + b[1], axis.getTickUnit()));
            }
            System.out.println(sb);
        }
        Platform.exit();
    }
}
