// SPDX-License-Identifier: MIT
// The legend items of each kind of chart in JavaFX 21: the size, place and style classes of their symbols.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.chart.*;
import javafx.scene.layout.Region;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class LegendSymbolLab extends Application {
    @SuppressWarnings({"unchecked", "rawtypes"})
    @Override
    public void start(Stage stage) {
        Chart[] charts = {new LineChart<>(new NumberAxis(), new NumberAxis()), new AreaChart<>(new NumberAxis(), new NumberAxis()), new StackedAreaChart<>(new NumberAxis(), new NumberAxis()),
            new ScatterChart<>(new NumberAxis(), new NumberAxis()), new BubbleChart<>(new NumberAxis(), new NumberAxis()), new BarChart<>(new CategoryAxis(), new NumberAxis()),
            new StackedBarChart<>(new CategoryAxis(), new NumberAxis()), new PieChart()};
        for (Chart c : charts) {
            if (c instanceof XYChart xy) {
                XYChart.Series s = new XYChart.Series();
                s.setName("China");
                s.getData().add(xy.getXAxis() instanceof CategoryAxis ? new XYChart.Data("a", 1) : new XYChart.Data(1, 1, 3));
                xy.getData().add(s);
            } else
                ((PieChart) c).getData().add(new PieChart.Data("China", 1));
            c.setAnimated(false);
            c.setPrefSize(250, 150);
        }
        stage.setScene(new Scene(new VBox(charts), 300, 1300));
        stage.show();
        javafx.animation.PauseTransition wait = new javafx.animation.PauseTransition(javafx.util.Duration.seconds(1));
        wait.setOnFinished(e -> {
            for (Chart c : charts) {
                Region legend = (Region) c.lookup(".chart-legend");
                javafx.scene.control.Label l = (javafx.scene.control.Label) legend.getChildrenUnmodifiable().get(0);
                Region g = (Region) l.getGraphic();
                System.out.println(c.getClass().getSimpleName() + ": item " + l.getWidth() + "x" + l.getHeight() + " gap " + l.getGraphicTextGap() + " symbol " + g.getStyleClass() + " " + g.getWidth() + "x" + g.getHeight() + " at "
                    + g.getLayoutX() + "," + g.getLayoutY() + " padding " + g.getPadding() + " legend " + legend.getWidth() + "x" + legend.getHeight());
            }
            Platform.exit();
        });
        wait.play();
    }
}
