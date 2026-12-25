// SPDX-License-Identifier: MIT
// What the node of a series of an AreaChart holds in JavaFX 21, and the elements of its paths after a layout: the
// curve-fitted area chart of Ensemble8 takes the line from child 1, the fill from child 0 and the zero from the first
// element of the fill. Also with points that are not sorted, with a negative range and with a range above zero.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Group;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.chart.AreaChart;
import javafx.scene.chart.NumberAxis;
import javafx.scene.chart.StackedAreaChart;
import javafx.scene.chart.XYChart;
import javafx.scene.layout.VBox;
import javafx.scene.shape.Path;
import javafx.stage.Stage;

public class AreaPathLab extends Application {
    static AreaChart<Number, Number> chart(NumberAxis y, double[][] points) {
        NumberAxis x = new NumberAxis(0, 10, 1);
        AreaChart<Number, Number> chart = new AreaChart<>(x, y);
        chart.setAnimated(false);
        chart.setPrefSize(300, 200);
        XYChart.Series<Number, Number> series = new XYChart.Series<>();
        for (double[] p : points)
            series.getData().add(new XYChart.Data<>(p[0], p[1]));
        chart.getData().add(series);
        return chart;
    }

    static void show(String name, XYChart<Number, Number> chart) {
        Node node = chart.getData().get(0).getNode();
        System.out.println(name + ": " + node.getClass().getSimpleName() + " " + node.getStyleClass());
        if (node instanceof Group group)
            for (Node child : group.getChildren()) {
                System.out.println("  " + child.getClass().getSimpleName() + " " + child.getStyleClass());
                if (child instanceof Path path)
                    path.getElements().forEach(e -> System.out.println("    " + e));
            }
    }

    @Override
    public void start(Stage stage) {
        AreaChart<Number, Number> plain = chart(new NumberAxis(0, 100, 10), new double[][] {{1, 50}, {4, 80}, {8, 20}});
        AreaChart<Number, Number> unsorted = chart(new NumberAxis(0, 100, 10), new double[][] {{8, 20}, {1, 50}, {4, 80}});
        AreaChart<Number, Number> negative = chart(new NumberAxis(-100, -10, 10), new double[][] {{1, -50}, {4, -80}});
        AreaChart<Number, Number> above = chart(new NumberAxis(20, 100, 10), new double[][] {{1, 50}, {4, 80}});
        StackedAreaChart<Number, Number> stacked = new StackedAreaChart<>(new NumberAxis(0, 10, 1), new NumberAxis(0, 100, 10));
        stacked.setAnimated(false);
        stacked.setPrefSize(300, 200);
        XYChart.Series<Number, Number> series = new XYChart.Series<>();
        series.getData().add(new XYChart.Data<>(1, 50));
        series.getData().add(new XYChart.Data<>(4, 80));
        stacked.getData().add(series);
        stage.setScene(new Scene(new VBox(plain, unsorted, negative, above, stacked)));
        stage.show();
        Platform.runLater(() -> {
            show("plain", plain);
            show("unsorted", unsorted);
            show("negative", negative);
            show("above", above);
            show("stacked", stacked);
            Platform.exit();
        });
    }
}
