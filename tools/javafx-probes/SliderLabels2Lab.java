// SPDX-License-Identifier: MIT
// More about the axis of a Slider in JavaFX 21: where the rule that hides tick labels changes (how many it skips, how
// near two labels may come), with another tick label gap, the parts of the slider for other fonts, and the tick label
// font for other font sizes.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.chart.NumberAxis;
import javafx.scene.control.Slider;
import javafx.scene.layout.Region;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class SliderLabels2Lab extends Application {
    record Case(double min, double max, double unit, double width, double gap, String font) {}

    static Slider make(Case c) {
        Slider s = new Slider(c.min(), c.max(), c.min());
        s.setMajorTickUnit(c.unit());
        s.setShowTickMarks(true);
        s.setShowTickLabels(true);
        s.setMinWidth(c.width());
        s.setMaxWidth(c.width());
        s.setPrefWidth(c.width());
        if (c.font() != null)
            s.setStyle("-fx-font-size: " + c.font());
        return s;
    }

    @Override
    public void start(Stage stage) {
        Case[] cases = {
            new Case(0, 900, 50, 214, 3, null), new Case(0, 900, 50, 210, 3, null), new Case(0, 900, 50, 218, 3, null), new Case(0, 900, 50, 230, 3, null),
            new Case(0, 900, 50, 160, 3, null), new Case(0, 900, 50, 140, 3, null),
            new Case(0, 1000, 100, 301.5, 3, null), new Case(0, 1000, 100, 302, 3, null), new Case(0, 1000, 100, 302.5, 3, null), new Case(0, 1000, 100, 303, 3, null),
            new Case(0, 1000, 100, 303.5, 3, null), new Case(0, 1000, 100, 304, 3, null),
            new Case(0, 100, 25, 81, 3, null), new Case(0, 100, 25, 82, 3, null), new Case(0, 100, 25, 82.5, 3, null), new Case(0, 100, 25, 83, 3, null), new Case(0, 100, 25, 84, 3, null),
            new Case(0, 100, 25, 86, 3, null),
            new Case(0, 1000, 100, 310, 10, null), new Case(0, 1000, 100, 330, 10, null), new Case(0, 100, 25, 100, 10, null), new Case(0, 100, 25, 90, 0, null),
            new Case(0, 360, 25, 500, 3, null), new Case(0, 360, 25, 300, 3, null), new Case(0, 100, 25, 140, 3, "20px"), new Case(0, 100, 25, 150, 3, "24px"), new Case(0, 100, 25, 160, 3, "24px"),
            new Case(0, 100, 25, 140, 3, "8px"), new Case(0, 100, 25, 140, 3, "13px"), new Case(0, 100, 25, 140, 3, "16px"), new Case(0, 100, 25, 140, 3, "24px")};
        VBox root = new VBox();
        Slider[] sliders = new Slider[cases.length];
        for (int i = 0; i < cases.length; ++i)
            root.getChildren().add(sliders[i] = make(cases[i]));
        stage.setScene(new Scene(root, 600, 1600));
        stage.show();
        for (int i = 0; i < cases.length; ++i)
            if (cases[i].gap() != 3)
                ((NumberAxis) sliders[i].lookup(".axis")).setTickLabelGap(cases[i].gap());
        root.applyCss();
        root.layout();
        javafx.animation.PauseTransition wait = new javafx.animation.PauseTransition(javafx.util.Duration.seconds(2));
        wait.setOnFinished(e -> print(cases, sliders));
        wait.play();
    }

    static void print(Case[] cases, Slider[] sliders) {
        for (int i = 0; i < cases.length; ++i) {
            Case c = cases[i];
            Slider s = sliders[i];
            StringBuilder out = new StringBuilder(c.min() + ".." + c.max() + " by " + c.unit() + " width " + s.getWidth() + " gap " + c.gap() + (c.font() != null ? " font " + c.font() : "") + ": pref "
                + s.prefWidth(-1) + "x" + s.prefHeight(-1));
            for (Node n : s.getChildrenUnmodifiable()) {
                if (n instanceof NumberAxis a) {
                    out.append(" axis ").append(a.getLayoutX()).append(",").append(a.getLayoutY()).append(" ").append(a.getWidth()).append("x").append(a.getHeight()).append(" font ")
                        .append(a.getTickLabelFont().getSize()).append(" baseline ").append(s.getBaselineOffset()).append(" labels");
                    for (Node t : a.getChildrenUnmodifiable()) {
                        if (t instanceof javafx.scene.shape.Path p)
                            out.append(" ").append(p.getStyleClass().get(0).equals("axis-tick-mark") ? "marks " : "minor ").append(p.getElements().size() / 2);
                        if (t instanceof javafx.scene.control.Label l)
                            out.append(" axis-label ").append(l.getLayoutX()).append(",").append(l.getLayoutY()).append(" ").append(l.getWidth()).append("x").append(l.getHeight()).append(" font ")
                                .append(l.getFont().getSize()).append(" baseline ").append(l.getBaselineOffset()).append(" visible ").append(l.isVisible());
                        if (t instanceof javafx.scene.text.Text text)
                            out.append(" ").append(text.isVisible() ? "" : "-").append(text.getText()).append("@").append(String.format("%.3f", text.getLayoutX())).append("+")
                                .append(String.format("%.3f", text.getLayoutBounds().getWidth()));
                    }
                } else if (n instanceof Region r)
                    out.append(" ").append(r.getStyleClass()).append(" ").append(r.getLayoutX()).append(",").append(r.getLayoutY()).append(" ").append(r.getWidth()).append("x").append(r.getHeight())
                        .append(" pref ").append(r.prefWidth(-1)).append("x").append(r.prefHeight(-1)).append(" padding ").append(r.getPadding());
            }
            System.out.println(out);
        }
        Platform.exit();
    }
}
