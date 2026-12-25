// SPDX-License-Identifier: MIT
// Where JavaFX 21 cuts off what a chart draws in its plot: the clips of the plot content and of its parents, against the
// plot background. Symbols at the edges of the plot are cut in half in Ensemble8's curve-fitted area chart.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Bounds;
import javafx.scene.Node;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.scene.chart.LineChart;
import javafx.scene.chart.NumberAxis;
import javafx.scene.chart.XYChart;
import javafx.stage.Stage;

public class PlotClipLab extends Application {
    static String text(Bounds b) {
        return String.format("%.2f,%.2f %.2fx%.2f", b.getMinX(), b.getMinY(), b.getWidth(), b.getHeight());
    }

    @Override
    public void start(Stage stage) {
        LineChart<Number, Number> chart = new LineChart<>(new NumberAxis(0, 10, 1), new NumberAxis(0, 100, 10));
        chart.setAnimated(false);
        XYChart.Series<Number, Number> series = new XYChart.Series<>();
        series.getData().add(new XYChart.Data<>(0, 100));
        series.getData().add(new XYChart.Data<>(10, 0));
        chart.getData().add(series);
        stage.setScene(new Scene(chart, 400, 300));
        stage.show();
        Platform.runLater(() -> {
            Node background = chart.lookup(".chart-plot-background");
            Node content = chart.lookup(".plot-content");
            System.out.println("background in chart: " + text(chart.sceneToLocal(background.localToScene(background.getLayoutBounds()))));
            for (Node node = content; node != null && node != chart.getParent(); node = node.getParent()) {
                Node clip = node.getClip();
                System.out.println(node.getClass().getSimpleName() + " " + node.getStyleClass() + " clip "
                        + (clip == null ? "none" : clip.getClass().getSimpleName() + " " + text(chart.sceneToLocal(node.localToScene(clip.getBoundsInParent())))));
            }
            Platform.exit();
        });
    }
}
