// SPDX-License-Identifier: MIT
// Where the minor marks of a NumberAxis stand when its lower bound is no multiple of the unit.
import javafx.animation.PauseTransition;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.chart.NumberAxis;
import javafx.scene.layout.VBox;
import javafx.scene.shape.MoveTo;
import javafx.scene.shape.Path;
import javafx.scene.shape.PathElement;
import javafx.stage.Stage;
import javafx.util.Duration;

public class AxisMinorLab extends Application {
    @Override
    public void start(Stage stage) {
        double[][] cases = {{10, 200, 25, 5}, {0.2, 2.0, 0.2, 4}, {-7, 13, 5, 5}, {0, 100, 30, 3}, {0, 1.0, 0.1, 5}, {0, 1 + 1e-12, 0.25, 5}, {1, 2, 0.4, 4}, {3, 21, 5, 5}};
        VBox root = new VBox();
        NumberAxis[] axes = new NumberAxis[cases.length];
        for (int i = 0; i < cases.length; i++) {
            axes[i] = new NumberAxis(cases[i][0], cases[i][1], cases[i][2]);
            axes[i].setMinorTickCount((int) cases[i][3]);
            axes[i].setPrefWidth(500);
            axes[i].setMaxWidth(500);
            root.getChildren().add(axes[i]);
        }
        stage.setScene(new Scene(root, 600, 600));
        stage.show();
        PauseTransition p = new PauseTransition(Duration.millis(800));
        p.setOnFinished(e -> {
            for (int i = 0; i < cases.length; i++) {
                NumberAxis a = axes[i];
                Path minor = (Path) a.lookup(".axis-minor-tick-mark");
                StringBuilder b = new StringBuilder();
                for (PathElement pe : minor.getElements())
                    if (pe instanceof MoveTo m)
                        b.append(String.format("%.4f ", a.getValueForDisplay(m.getX() + minor.getLayoutX()).doubleValue()));
                StringBuilder majors = new StringBuilder();
                for (javafx.scene.chart.Axis.TickMark<Number> m : a.getTickMarks())
                    majors.append(m.getValue()).append(' ');
                System.out.println(cases[i][0] + ".." + cases[i][1] + " by " + cases[i][2] + " minor " + (int) cases[i][3] + ": " + (minor.getElements().size() / 2) + " minors: " + b.toString().trim() + " | majors " + majors.toString().trim());
            }
            Platform.exit();
        });
        p.play();
    }
}
