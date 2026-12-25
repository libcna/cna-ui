// SPDX-License-Identifier: MIT
// Which tick labels of a Slider's axis JavaFX 21 shows, for many lengths, ranges and units: every label with its
// place, width and whether it is visible, and the number of tick marks.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.chart.NumberAxis;
import javafx.scene.control.Slider;
import javafx.scene.layout.VBox;
import javafx.scene.shape.Path;
import javafx.stage.Stage;

public class SliderLabelsLab extends Application {
    record Case(double min, double max, double unit, int minor, double width) {}

    @Override
    public void start(Stage stage) {
        Case[] cases = {
            new Case(0, 360, 25, 3, 300), new Case(100, 300, 25, 3, 300), new Case(0, 100, 25, 3, 140), new Case(0, 100, 25, 3, 90),
            new Case(0, 100, 25, 3, 70), new Case(0, 100, 10, 3, 140), new Case(0, 100, 10, 3, 200), new Case(0, 100, 10, 3, 300),
            new Case(0, 1000, 100, 3, 200), new Case(0, 1000, 100, 3, 300), new Case(0, 1000, 50, 3, 300), new Case(0, 1000, 50, 3, 500),
            new Case(0, 360, 25, 3, 200), new Case(0, 360, 25, 3, 400), new Case(0, 360, 25, 3, 500), new Case(0, 360, 30, 3, 300),
            new Case(0, 110, 25, 3, 140), new Case(0, 10, 3, 3, 140), new Case(0, 100, 25, 0, 140), new Case(0, 100, 30, 2, 140)};
        VBox root = new VBox();
        Slider[] sliders = new Slider[cases.length];
        for (int i = 0; i < cases.length; ++i) {
            Case c = cases[i];
            Slider s = new Slider(c.min(), c.max(), c.min());
            s.setMajorTickUnit(c.unit());
            s.setMinorTickCount(c.minor());
            s.setShowTickMarks(true);
            s.setShowTickLabels(true);
            s.setMinWidth(c.width());
            s.setMaxWidth(c.width());
            s.setPrefWidth(c.width());
            sliders[i] = s;
            root.getChildren().add(s);
        }
        stage.setScene(new Scene(root, 600, 1200));
        stage.show();
        for (int i = 0; i < cases.length; ++i) {
            Case c = cases[i];
            StringBuilder out = new StringBuilder(c.min() + ".." + c.max() + " by " + c.unit() + " minor " + c.minor() + " width " + sliders[i].getWidth() + ":");
            for (Node n : sliders[i].getChildrenUnmodifiable())
                if (n instanceof NumberAxis a) {
                    out.append(" length ").append(a.getWidth());
                    for (Node t : a.getChildrenUnmodifiable()) {
                        if (t instanceof Path p)
                            out.append(" ").append(p.getStyleClass().get(0).equals("axis-tick-mark") ? "marks " : "minor ").append(p.getElements().size() / 2);
                        if (t instanceof javafx.scene.text.Text text)
                            out.append(" ").append(text.isVisible() ? "" : "-").append(text.getText()).append("@").append(String.format("%.3f", text.getLayoutX())).append("+")
                                .append(String.format("%.3f", text.getLayoutBounds().getWidth()));
                    }
                }
            System.out.println(out);
        }
        Platform.exit();
    }
}
