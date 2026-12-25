// SPDX-License-Identifier: MIT
// How JavaFX 21 draws the marks of a Slider's axis and of a chart's axis: the paths (their place and first elements),
// their colours with the default and another -fx-base, the axis's border, and the size of fonts given in em.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Orientation;
import javafx.scene.Node;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.scene.chart.LineChart;
import javafx.scene.chart.NumberAxis;
import javafx.scene.control.Label;
import javafx.scene.control.Slider;
import javafx.scene.layout.VBox;
import javafx.scene.shape.Path;
import javafx.stage.Stage;

public class SliderMarksLab extends Application {
    static void axis(String name, NumberAxis a) {
        System.out.println(name + ": axis at " + a.getLayoutX() + "," + a.getLayoutY() + " size " + a.getWidth() + "x" + a.getHeight() + " border " + (a.getBorder() == null ? "null" : a.getBorder().getStrokes().size() + " strokes " + a.getBorder().getStrokes().get(0).getBottomStroke() + "/" + a.getBorder().getStrokes().get(0).getTopStroke() + "/" + a.getBorder().getStrokes().get(0).getLeftStroke() + "/" + a.getBorder().getStrokes().get(0).getRightStroke())
            + " label fill " + a.getTickLabelFill());
        for (Node n : a.getChildrenUnmodifiable())
            if (n instanceof Path p) {
                StringBuilder e = new StringBuilder();
                for (int i = 0; i < Math.min(6, p.getElements().size()); ++i)
                    e.append(" ").append(p.getElements().get(i));
                System.out.println("  " + p.getStyleClass() + " layout " + p.getLayoutX() + "," + p.getLayoutY() + " translate " + p.getTranslateX() + "," + p.getTranslateY() + " stroke " + p.getStroke() + " width "
                    + p.getStrokeWidth() + " type " + p.getStrokeType() + " smooth " + p.isSmooth() + " visible " + p.isVisible() + " elements " + p.getElements().size() + ":" + e);
            }
    }

    @Override
    public void start(Stage stage) {
        Slider normal = new Slider(0, 100, 50);
        normal.setShowTickMarks(true);
        normal.setShowTickLabels(true);
        Slider based = new Slider(0, 100, 50);
        based.setShowTickMarks(true);
        based.setShowTickLabels(true);
        based.setStyle("-fx-base: #336699");
        Slider backed = new Slider(0, 100, 50);
        backed.setShowTickMarks(true);
        backed.setShowTickLabels(true);
        backed.setStyle("-fx-background: #ffcc00");
        Slider vertical = new Slider(0, 100, 50);
        vertical.setOrientation(Orientation.VERTICAL);
        vertical.setShowTickMarks(true);
        vertical.setShowTickLabels(true);
        LineChart<Number, Number> chart = new LineChart<>(new NumberAxis(0, 100, 25), new NumberAxis(0, 100, 25));
        chart.setAnimated(false);
        chart.setPrefSize(300, 200);
        Label em = new Label("em");
        em.setStyle("-fx-font-size: 0.833333em");
        Label em2 = new Label("em");
        em2.setStyle("-fx-font-size: 0.9em");
        Label px = new Label("px");
        px.setStyle("-fx-font-size: 10.83px");
        VBox root = new VBox(10, normal, based, backed, vertical, chart, em, em2, px);
        stage.setScene(new Scene(root));
        stage.show();
        javafx.animation.PauseTransition wait = new javafx.animation.PauseTransition(javafx.util.Duration.seconds(1));
        wait.setOnFinished(ev -> {
            axis("slider", (NumberAxis) normal.lookup(".axis"));
            axis("slider -fx-base #336699", (NumberAxis) based.lookup(".axis"));
            axis("slider -fx-background #ffcc00", (NumberAxis) backed.lookup(".axis"));
            axis("vertical slider", (NumberAxis) vertical.lookup(".axis"));
            axis("chart x", (NumberAxis) chart.getXAxis());
            axis("chart y", (NumberAxis) chart.getYAxis());
            System.out.println("label 0.833333em: " + em.getFont().getSize() + ", 0.9em: " + em2.getFont().getSize() + ", 10.83px: " + px.getFont().getSize());
            Platform.exit();
        });
        wait.play();
    }
}
