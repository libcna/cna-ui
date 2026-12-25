// SPDX-License-Identifier: MIT
// The minor marks of a NumberAxis next to its major marks, at full precision, for ranges whose sums of the units are
// not exact.
import javafx.animation.PauseTransition;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.chart.Axis;
import javafx.scene.chart.NumberAxis;
import javafx.scene.layout.VBox;
import javafx.scene.shape.MoveTo;
import javafx.scene.shape.Path;
import javafx.scene.shape.PathElement;
import javafx.stage.Stage;
import javafx.util.Duration;

public class AxisMinor2Lab extends Application {
    @Override
    public void start(Stage stage) {
        double[][] cases = {{0.2, 2.0, 0.2, 4}, {0, 2.0, 0.2, 4}, {0.2, 2.0, 0.2, 2}, {0.2, 2.0, 0.2, 5}, {0.3, 3.0, 0.3, 3}, {0, 1, 0.1, 4}, {0, 1, 0.1, 2}, {0.1, 1.1, 0.1, 5}, {0.3, 3.0, 0.3, 1}, {0.7, 7.0, 0.7, 1}};
        VBox root = new VBox();
        NumberAxis[] axes = new NumberAxis[cases.length];
        for (int i = 0; i < cases.length; i++) {
            axes[i] = new NumberAxis(cases[i][0], cases[i][1], cases[i][2]);
            axes[i].setMinorTickCount((int) cases[i][3]);
            axes[i].setPrefWidth(500);
            axes[i].setMaxWidth(500);
            root.getChildren().add(axes[i]);
        }
        stage.setScene(new Scene(root, 600, 700));
        stage.show();
        PauseTransition p = new PauseTransition(Duration.millis(800));
        p.setOnFinished(e -> {
            for (int i = 0; i < cases.length; i++) {
                NumberAxis a = axes[i];
                Path minor = (Path) a.lookup(".axis-minor-tick-mark");
                StringBuilder b = new StringBuilder();
                for (PathElement pe : minor.getElements())
                    if (pe instanceof MoveTo m)
                        b.append(a.getValueForDisplay(m.getX()).doubleValue()).append(' ');
                StringBuilder majors = new StringBuilder();
                for (Axis.TickMark<Number> m : a.getTickMarks())
                    majors.append(m.getValue()).append(' ');
                System.out.println(cases[i][0] + ".." + cases[i][1] + " by " + cases[i][2] + " minor " + (int) cases[i][3] + ": " + (minor.getElements().size() / 2) + ": " + b.toString().trim() + " | majors " + majors.toString().trim());
            }
            Platform.exit();
        });
        p.play();
    }
}
