// SPDX-License-Identifier: MIT
// Which tick labels a Slider's axis hides in JavaFX 21 when some labels are wide (a label formatter gives each value
// its text): wide first, middle or last pairs, two or three ticks, and vertical sliders.
import java.util.Map;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Orientation;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.chart.NumberAxis;
import javafx.scene.control.Slider;
import javafx.scene.layout.HBox;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;
import javafx.util.StringConverter;

public class SliderLabels3Lab extends Application {
    record Case(String name, double min, double max, double unit, double length, boolean vertical, Map<Double, String> texts) {}

    @Override
    public void start(Stage stage) {
        String w = "WWWWW";
        Case[] cases = {
            new Case("wide first pair", 0, 100, 25, 200, false, Map.of(0.0, w, 25.0, w)),
            new Case("wide middle pair", 0, 100, 25, 200, false, Map.of(25.0, w, 50.0, w)),
            new Case("wide last pair", 0, 100, 25, 200, false, Map.of(75.0, w, 100.0, w)),
            new Case("wide second and third of six", 0, 125, 25, 250, false, Map.of(25.0, w, 50.0, w)),
            new Case("two ticks", 0, 25, 25, 60, false, Map.of(0.0, w, 25.0, w)),
            new Case("three ticks, first pair", 0, 50, 25, 100, false, Map.of(0.0, w, 25.0, w)),
            new Case("three ticks, last pair", 0, 50, 25, 100, false, Map.of(25.0, w, 50.0, w)),
            new Case("three ticks, all", 0, 50, 25, 80, false, Map.of(0.0, w, 25.0, w, 50.0, w)),
            new Case("wide first pair, skipping", 0, 100, 10, 120, false, Map.of(0.0, w, 10.0, w)),
            new Case("vertical 0..100 by 10, 100", 0, 100, 10, 100, true, Map.of()),
            new Case("vertical 0..100 by 10, 150", 0, 100, 10, 150, true, Map.of()),
            new Case("vertical 0..100 by 10, 160", 0, 100, 10, 160, true, Map.of()),
            new Case("vertical 0..100 by 25, 60", 0, 100, 25, 60, true, Map.of()),
            new Case("vertical 0..100 by 25, 80", 0, 100, 25, 80, true, Map.of())};
        VBox horizontal = new VBox();
        HBox vertical = new HBox();
        Slider[] sliders = new Slider[cases.length];
        for (int i = 0; i < cases.length; ++i) {
            Case c = cases[i];
            Slider s = new Slider(c.min(), c.max(), c.min());
            s.setMajorTickUnit(c.unit());
            s.setShowTickMarks(true);
            s.setShowTickLabels(true);
            if (!c.texts().isEmpty())
                s.setLabelFormatter(new StringConverter<Double>() {
                    public String toString(Double d) { return c.texts().getOrDefault(d, "."); }
                    public Double fromString(String t) { return 0.0; }
                });
            if (c.vertical()) {
                s.setOrientation(Orientation.VERTICAL);
                s.setMinHeight(c.length());
                s.setMaxHeight(c.length());
                s.setPrefHeight(c.length());
                vertical.getChildren().add(s);
            } else {
                s.setMinWidth(c.length());
                s.setMaxWidth(c.length());
                s.setPrefWidth(c.length());
                horizontal.getChildren().add(s);
            }
            sliders[i] = s;
        }
        stage.setScene(new Scene(new VBox(horizontal, vertical), 600, 900));
        stage.show();
        javafx.animation.PauseTransition wait = new javafx.animation.PauseTransition(javafx.util.Duration.seconds(2));
        wait.setOnFinished(e -> {
            for (int i = 0; i < cases.length; ++i) {
                StringBuilder out = new StringBuilder(cases[i].name() + ":");
                for (Node n : sliders[i].getChildrenUnmodifiable())
                    if (n instanceof NumberAxis a) {
                        out.append(" axis ").append(a.getWidth()).append("x").append(a.getHeight());
                        for (Node t : a.getChildrenUnmodifiable())
                            if (t instanceof javafx.scene.text.Text text)
                                out.append(" ").append(text.isVisible() ? "" : "-").append(text.getText()).append("@").append(String.format("%.3f,%.3f", text.getLayoutX(), text.getLayoutY()))
                                    .append("+").append(String.format("%.3fx%.3f", text.getLayoutBounds().getWidth(), text.getLayoutBounds().getHeight()));
                    }
                System.out.println(out);
            }
            Platform.exit();
        });
        wait.play();
    }
}
