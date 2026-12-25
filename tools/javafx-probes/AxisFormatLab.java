// SPDX-License-Identifier: MIT
// How the default formatter of a NumberAxis writes tick labels in JavaFX 21: for fixed ranges and for ranges a chart
// finds itself, with units that are whole, a half, a quarter, a tenth and large.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.chart.Axis;
import javafx.scene.chart.LineChart;
import javafx.scene.chart.NumberAxis;
import javafx.scene.chart.XYChart;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class AxisFormatLab extends Application {
    static String labels(NumberAxis a) {
        StringBuilder out = new StringBuilder("lower " + a.getLowerBound() + " upper " + a.getUpperBound() + " unit " + a.getTickUnit() + ":");
        for (javafx.scene.Node n : a.getChildrenUnmodifiable())
            if (n instanceof javafx.scene.text.Text t)
                out.append(" '").append(t.getText()).append("'");
        return out.toString();
    }

    @Override
    public void start(Stage stage) {
        double[][] fixed = {{-5, 5, 2.5}, {0, 1, 0.25}, {0, 1, 0.1}, {0, 2000, 500}, {0, 10, 3}, {0.5, 3.5, 0.5}, {-1, 1, 0.125}, {0, 1e7, 2.5e6}, {0, 1, 1.0 / 3}, {0, 0.001, 0.0001}, {0, 1, 0.123456789}, {1e-7, 5e-7, 1e-7}};
        VBox root = new VBox();
        NumberAxis[] axes = new NumberAxis[fixed.length];
        for (int i = 0; i < fixed.length; ++i) {
            axes[i] = new NumberAxis(fixed[i][0], fixed[i][1], fixed[i][2]);
            axes[i].setPrefWidth(400);
            root.getChildren().add(axes[i]);
        }
        double[][] data = {{0, 1}, {3, 17}, {100, 103}, {-30, -10}, {0, 12345}, {5, 5}};
        @SuppressWarnings("unchecked")
        LineChart<Number, Number>[] charts = new LineChart[data.length];
        for (int i = 0; i < data.length; ++i) {
            NumberAxis y = new NumberAxis();
            y.setForceZeroInRange(false);
            charts[i] = new LineChart<>(new NumberAxis(), y);
            charts[i].setAnimated(false);
            charts[i].setPrefSize(300, 300);
            XYChart.Series<Number, Number> series = new XYChart.Series<>();
            series.getData().add(new XYChart.Data<>(0, data[i][0]));
            series.getData().add(new XYChart.Data<>(1, data[i][1]));
            charts[i].getData().add(series);
        }
        VBox chartsBox = new VBox();
        chartsBox.getChildren().addAll(charts);
        stage.setScene(new Scene(new VBox(root, chartsBox), 500, 2200));
        stage.show();
        javafx.animation.PauseTransition wait = new javafx.animation.PauseTransition(javafx.util.Duration.seconds(1));
        wait.setOnFinished(e -> {
            for (NumberAxis a : axes)
                System.out.println("fixed " + labels(a));
            for (int i = 0; i < data.length; ++i)
                System.out.println("chart " + data[i][0] + ".." + data[i][1] + " " + labels((NumberAxis) charts[i].getYAxis()));
            Platform.exit();
        });
        wait.play();
    }
}
