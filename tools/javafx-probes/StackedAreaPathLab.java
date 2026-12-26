// SPDX-License-Identifier: MIT
// The paths of a StackedAreaChart of two series in JavaFX 21 after a layout: how the fill and the line of the second series
// follow the top of the first, with x values that the two share and do not share; of one series in a range that does
// not hold zero; and of three series whose points lie inside the ranges of the others.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Group;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.chart.NumberAxis;
import javafx.scene.chart.StackedAreaChart;
import javafx.scene.chart.XYChart;
import javafx.scene.layout.VBox;
import javafx.scene.shape.Path;
import javafx.stage.Stage;

public class StackedAreaPathLab extends Application {
    static StackedAreaChart<Number, Number> chart(NumberAxis y, double[][]... series) {
        StackedAreaChart<Number, Number> chart = new StackedAreaChart<>(new NumberAxis(0, 10, 1), y);
        chart.setAnimated(false);
        chart.setPrefSize(300, 200);
        for (double[][] points : series) {
            XYChart.Series<Number, Number> s = new XYChart.Series<>();
            for (double[] p : points)
                s.getData().add(new XYChart.Data<>(p[0], p[1]));
            chart.getData().add(s);
        }
        return chart;
    }

    static void show(String name, StackedAreaChart<Number, Number> chart) {
        for (int i = 0; i < chart.getData().size(); i++) {
            Node node = chart.getData().get(i).getNode();
            System.out.println(name + " series " + i + ":");
            if (node instanceof Group group)
                for (Node child : group.getChildren()) {
                    System.out.println("  " + child.getClass().getSimpleName() + " " + child.getStyleClass());
                    if (child instanceof Path path)
                        path.getElements().forEach(e -> System.out.println("    " + e));
                }
        }
    }

    @Override
    public void start(Stage stage) {
        StackedAreaChart<Number, Number> same = chart(new NumberAxis(0, 100, 10), new double[][] {{1, 20}, {4, 30}, {8, 10}}, new double[][] {{1, 10}, {4, 20}, {8, 30}});
        StackedAreaChart<Number, Number> apart = chart(new NumberAxis(0, 100, 10), new double[][] {{1, 20}, {8, 10}}, new double[][] {{2, 10}, {4, 20}, {6, 30}});
        StackedAreaChart<Number, Number> above = chart(new NumberAxis(20, 100, 10), new double[][] {{1, 50}, {4, 80}});
        StackedAreaChart<Number, Number> inside = chart(new NumberAxis(0, 100, 10), new double[][] {{1, 10}, {3, 20}, {5, 10}, {7, 20}, {9, 10}}, new double[][] {{2, 10}, {4, 20}, {6, 10}},
                new double[][] {{4, 5}, {8, 15}});
        StackedAreaChart<Number, Number> negative = chart(new NumberAxis(-100, -10, 10), new double[][] {{1, -50}, {4, -80}});
        stage.setScene(new Scene(new VBox(same, apart, above, inside, negative)));
        stage.show();
        Platform.runLater(() -> {
            show("same", same);
            show("apart", apart);
            show("above", above);
            show("inside", inside);
            show("negative", negative);
            Platform.exit();
        });
    }
}
