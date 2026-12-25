// SPDX-License-Identifier: MIT
// Where the marks of a NumberAxis stand when its lower bound is no multiple of the unit, on a Slider and on a chart
// axis, and what text cells show for Double and Float items.
import javafx.animation.PauseTransition;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.collections.FXCollections;
import javafx.scene.Scene;
import javafx.scene.chart.Axis;
import javafx.scene.chart.LineChart;
import javafx.scene.chart.NumberAxis;
import javafx.scene.control.ListView;
import javafx.scene.control.Slider;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;
import javafx.util.Duration;

public class AxisFromLowerLab extends Application {
    static String marks(Axis<Number> axis) {
        StringBuilder b = new StringBuilder();
        for (Axis.TickMark<Number> m : axis.getTickMarks())
            b.append(m.getValue()).append(m.isTextVisible() ? "" : "(hidden)").append(' ');
        return b.toString().trim();
    }

    @Override
    public void start(Stage stage) {
        Slider a = new Slider(10, 200, 50);
        a.setShowTickMarks(true);
        a.setShowTickLabels(true);
        Slider b = new Slider(0.2, 2.0, 1.0);
        b.setShowTickLabels(true);
        b.setMajorTickUnit(0.2);
        Slider c = new Slider(-7, 13, 0);
        c.setShowTickLabels(true);
        c.setMajorTickUnit(5);
        NumberAxis x = new NumberAxis(10, 200, 25);
        NumberAxis y = new NumberAxis(-7, 13, 5);
        LineChart<Number, Number> chart = new LineChart<>(x, y);
        ListView<Double> doubles = new ListView<>(FXCollections.observableArrayList(50.0, 0.1, 1e7, 1.5e-4, -0.0));
        ListView<Float> floats = new ListView<>(FXCollections.observableArrayList(50f, 0.1f, 1e7f));
        doubles.setPrefHeight(150);
        floats.setPrefHeight(100);
        VBox root = new VBox(a, b, c, chart, doubles, floats);
        stage.setScene(new Scene(root, 600, 900));
        stage.show();
        PauseTransition p = new PauseTransition(Duration.millis(800));
        p.setOnFinished(e -> {
            for (Slider s : new Slider[] {a, b, c}) {
                @SuppressWarnings("unchecked")
                NumberAxis axis = (NumberAxis) s.lookup(".axis");
                System.out.println("slider " + s.getMin() + ".." + s.getMax() + " unit " + s.getMajorTickUnit() + " width " + s.getWidth() + ": " + marks(axis));
            }
            System.out.println("chart x " + x.getWidth() + ": " + marks(x));
            System.out.println("chart y " + y.getHeight() + ": " + marks(y));
            for (javafx.scene.Node n : doubles.lookupAll(".list-cell"))
                if (((javafx.scene.control.ListCell<?>) n).getItem() != null)
                    System.out.println("double cell: " + ((javafx.scene.control.ListCell<?>) n).getText());
            for (javafx.scene.Node n : floats.lookupAll(".list-cell"))
                if (((javafx.scene.control.ListCell<?>) n).getItem() != null)
                    System.out.println("float cell: " + ((javafx.scene.control.ListCell<?>) n).getText());
            Platform.exit();
        });
        p.play();
    }
}
