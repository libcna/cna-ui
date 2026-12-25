// SPDX-License-Identifier: MIT
// How JavaFX 21's default style sheet makes the fill of an area translucent: the opacity of the fill path and its paint,
// for the first series of an AreaChart and a StackedAreaChart, and for the eight default colours.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Group;
import javafx.scene.Scene;
import javafx.scene.chart.AreaChart;
import javafx.scene.chart.NumberAxis;
import javafx.scene.chart.StackedAreaChart;
import javafx.scene.chart.XYChart;
import javafx.scene.layout.VBox;
import javafx.scene.shape.Path;
import javafx.stage.Stage;

public class AreaFillLab extends Application {
    static <C extends XYChart<Number, Number>> C fill(C chart, int count) {
        chart.setAnimated(false);
        for (int i = 0; i < count; i++) {
            XYChart.Series<Number, Number> series = new XYChart.Series<>();
            series.getData().add(new XYChart.Data<>(1, 10 + i));
            series.getData().add(new XYChart.Data<>(2, 20 + i));
            chart.getData().add(series);
        }
        return chart;
    }

    static void show(String name, XYChart<Number, Number> chart) {
        for (int i = 0; i < chart.getData().size(); i++) {
            Group group = (Group) chart.getData().get(i).getNode();
            Path fill = (Path) group.getChildren().get(0);
            Path line = (Path) group.getChildren().get(1);
            System.out.println(name + " " + i + ": fill opacity " + fill.getOpacity() + " fill " + fill.getFill() + " stroke " + fill.getStroke()
                    + "; line opacity " + line.getOpacity() + " stroke " + line.getStroke() + " width " + line.getStrokeWidth() + " group opacity " + group.getOpacity());
        }
    }

    @Override
    public void start(Stage stage) {
        AreaChart<Number, Number> area = fill(new AreaChart<>(new NumberAxis(), new NumberAxis()), 8);
        StackedAreaChart<Number, Number> stacked = fill(new StackedAreaChart<>(new NumberAxis(), new NumberAxis()), 1);
        stage.setScene(new Scene(new VBox(area, stacked)));
        stage.show();
        Platform.runLater(() -> {
            show("area", area);
            show("stacked", stacked);
            Platform.exit();
        });
    }
}
