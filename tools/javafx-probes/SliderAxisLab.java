// SPDX-License-Identifier: MIT
// The axis of a Slider in JavaFX 21: its font follows the slider's, its children, and what a label formatter and
// snapToTicks change.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.chart.NumberAxis;
import javafx.scene.control.Slider;
import javafx.scene.layout.VBox;
import javafx.scene.shape.Path;
import javafx.stage.Stage;
import javafx.util.StringConverter;

public class SliderAxisLab extends Application {
    static void axis(String name, Slider s) {
        for (Node n : s.getChildrenUnmodifiable())
            if (n instanceof NumberAxis a) {
                System.out.println(name + ": font " + a.getTickLabelFont() + " fill " + a.getTickLabelFill() + " pref " + a.prefWidth(-1) + "x" + a.prefHeight(-1) + " formatter " + (a.getTickLabelFormatter() != null));
                for (Node c : a.getChildrenUnmodifiable()) {
                    String extra = "";
                    if (c instanceof Path p)
                        extra = " stroke " + p.getStroke() + " width " + p.getStrokeWidth() + " elements " + p.getElements().size() + " first " + (p.getElements().isEmpty() ? "" : p.getElements().get(0) + " " + (p.getElements().size() > 1 ? p.getElements().get(1) : ""));
                    if (c instanceof javafx.scene.text.Text t)
                        extra = " '" + t.getText() + "' visible " + t.isVisible() + " at " + t.getLayoutX() + "," + t.getLayoutY() + " fill " + t.getFill() + " origin " + t.getTextOrigin();
                    System.out.println("  " + c.getClass().getSimpleName() + " " + c.getStyleClass() + extra);
                }
            }
    }

    @Override
    public void start(Stage stage) {
        Slider normal = new Slider(0, 100, 50);
        normal.setShowTickMarks(true);
        normal.setShowTickLabels(true);
        Slider big = new Slider(0, 100, 50);
        big.setShowTickMarks(true);
        big.setShowTickLabels(true);
        big.setStyle("-fx-font-size: 20px");
        Slider formatted = new Slider(0, 100, 50);
        formatted.setShowTickMarks(true);
        formatted.setShowTickLabels(true);
        formatted.setLabelFormatter(new StringConverter<Double>() {
            public String toString(Double d) { return "<" + d.intValue() + ">"; }
            public Double fromString(String s) { return 0.0; }
        });
        Slider fine = new Slider(0, 1, 0.5);
        fine.setShowTickMarks(true);
        fine.setShowTickLabels(true);
        fine.setMajorTickUnit(0.25);
        VBox root = new VBox(10, normal, big, formatted, fine);
        stage.setScene(new Scene(root));
        stage.show();
        axis("normal", normal);
        axis("big font", big);
        axis("formatted", formatted);
        axis("0..1 by 0.25", fine);
        Platform.exit();
    }
}
