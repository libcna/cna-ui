// SPDX-License-Identifier: MIT
// The legend of a chart of its own (a subclass of XYChart, as Ensemble8's candle stick chart) in JavaFX 21: its items,
// the style classes and size of their symbols, beside those of a LineChart and a ScatterChart for comparison.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Node;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.scene.chart.LineChart;
import javafx.scene.chart.NumberAxis;
import javafx.scene.chart.ScatterChart;
import javafx.scene.chart.XYChart;
import javafx.scene.control.Label;
import javafx.scene.layout.Region;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class CustomLegendLab extends Application {
    static class Own extends XYChart<Number, Number> {
        Own() {
            super(new NumberAxis(), new NumberAxis());
        }

        @Override protected void dataItemAdded(Series<Number, Number> series, int itemIndex, Data<Number, Number> item) {}
        @Override protected void dataItemRemoved(Data<Number, Number> item, Series<Number, Number> series) {}
        @Override protected void dataItemChanged(Data<Number, Number> item) {}
        @Override protected void seriesAdded(Series<Number, Number> series, int seriesIndex) {}
        @Override protected void seriesRemoved(Series<Number, Number> series) {}
        @Override protected void layoutPlotChildren() {}
    }

    static <C extends XYChart<Number, Number>> C fill(C chart, String name) {
        chart.setAnimated(false);
        XYChart.Series<Number, Number> series = new XYChart.Series<>();
        if (name != null)
            series.setName(name);
        series.getData().add(new XYChart.Data<>(1, 2));
        if (chart.getData() == null) // the data of XYChart itself are null at first
            chart.setData(javafx.collections.FXCollections.observableArrayList());
        chart.getData().add(series);
        return chart;
    }

    static void show(String name, XYChart<Number, Number> chart) {
        Node legend = chart.lookup(".chart-legend");
        System.out.println(name + ": legend " + (legend == null ? "none" : legend.getClass().getSimpleName() + " " + legend.getStyleClass() + " visible " + legend.isVisible()
                + " " + legend.getLayoutBounds().getWidth() + "x" + legend.getLayoutBounds().getHeight()));
        if (legend instanceof Parent parent)
            for (Node item : parent.getChildrenUnmodifiable()) {
                System.out.print("  item " + item.getClass().getSimpleName() + " " + item.getStyleClass());
                if (item instanceof Label label) {
                    System.out.print(" text '" + label.getText() + "'");
                    Node symbol = label.getGraphic();
                    if (symbol != null)
                        System.out.print(" symbol " + symbol.getStyleClass() + " " + symbol.getLayoutBounds().getWidth() + "x" + symbol.getLayoutBounds().getHeight()
                                + (symbol instanceof Region r ? " background " + (r.getBackground() == null ? "null" : r.getBackground().getFills().size() + " fills") : ""));
                }
                System.out.println();
            }
    }

    @Override
    public void start(Stage stage) {
        System.out.println("data of a new XYChart: " + new Own().getData());
        Own own = fill(new Own(), null);
        Own named = fill(new Own(), "Prices");
        LineChart<Number, Number> line = fill(new LineChart<>(new NumberAxis(), new NumberAxis()), null);
        ScatterChart<Number, Number> scatter = fill(new ScatterChart<>(new NumberAxis(), new NumberAxis()), null);
        stage.setScene(new Scene(new VBox(own, named, line, scatter)));
        stage.show();
        Platform.runLater(() -> {
            show("own", own);
            show("own named", named);
            show("line", line);
            show("scatter", scatter);
            Platform.exit();
        });
    }
}
