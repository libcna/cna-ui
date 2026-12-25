// SPDX-License-Identifier: MIT
// Whether a NumberAxis keeps a mark that falls just short of its upper bound, by how much.
import javafx.animation.PauseTransition;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.chart.Axis;
import javafx.scene.chart.NumberAxis;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;
import javafx.util.Duration;

public class AxisEndLab extends Application {
    @Override
    public void start(Stage stage) {
        double[][] cases = {{0, 1 + 1e-12, 0.25}, {0, 1 + 1e-9, 0.25}, {0, 1 + 1e-7, 0.25}, {0, 1 + 1e-6, 0.25}, {0, 1 + 1e-3, 0.25},
            {0, 100.001, 25}, {0, 100.01, 25}, {0, 100.1, 25}, {0, 1000.01, 250}, {0.1, 0.7, 0.1}, {0, 0.3, 0.1}, {0, 1.0, 0.1}, {0.2, 2.0, 0.2}, {0, 0.7, 0.1}, {0, 2.0, 0.2}, {0, 10, 3}, {1, 2, 0.4}};
        VBox root = new VBox();
        NumberAxis[] axes = new NumberAxis[cases.length];
        for (int i = 0; i < cases.length; i++) {
            axes[i] = new NumberAxis(cases[i][0], cases[i][1], cases[i][2]);
            root.getChildren().add(axes[i]);
        }
        stage.setScene(new Scene(root, 600, 900));
        stage.show();
        PauseTransition p = new PauseTransition(Duration.millis(800));
        p.setOnFinished(e -> {
            for (int i = 0; i < cases.length; i++) {
                StringBuilder b = new StringBuilder();
                for (Axis.TickMark<Number> m : axes[i].getTickMarks())
                    b.append(m.getValue()).append(' ');
                System.out.println(cases[i][0] + ".." + cases[i][1] + " by " + cases[i][2] + ": " + b.toString().trim());
            }
            Platform.exit();
        });
        p.play();
    }
}
