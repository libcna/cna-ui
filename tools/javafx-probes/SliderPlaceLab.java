// SPDX-License-Identifier: MIT
// Where JavaFX 21 puts the parts of a Slider that is larger across than it asks for, with padding, and where the thumb
// stands for values that do not fall on a pixel; and whether a NumberAxis outside a chart has a border.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Orientation;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.chart.NumberAxis;
import javafx.scene.control.Slider;
import javafx.scene.layout.HBox;
import javafx.scene.layout.Region;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class SliderPlaceLab extends Application {
    static Slider slider(boolean ticks, Orientation o, double across, String style, double value) {
        Slider s = new Slider(0, 100, value);
        s.setOrientation(o);
        s.setShowTickMarks(ticks);
        s.setShowTickLabels(ticks);
        if (o == Orientation.HORIZONTAL) {
            s.setPrefWidth(200);
            if (across > 0) { s.setMinHeight(across); s.setPrefHeight(across); s.setMaxHeight(across); }
        } else {
            s.setPrefHeight(200);
            if (across > 0) { s.setMinWidth(across); s.setPrefWidth(across); s.setMaxWidth(across); }
        }
        if (style != null)
            s.setStyle(style);
        return s;
    }

    @Override
    public void start(Stage stage) {
        Object[][] cases = {
            {"plain high 40", slider(false, Orientation.HORIZONTAL, 40, null, 0)},
            {"ticks high 60", slider(true, Orientation.HORIZONTAL, 60, null, 0)},
            {"ticks high 41", slider(true, Orientation.HORIZONTAL, 41, null, 0)},
            {"ticks padding 5 10", slider(true, Orientation.HORIZONTAL, -1, "-fx-padding: 5 10 5 10", 0)},
            {"value 1.5", slider(true, Orientation.HORIZONTAL, -1, null, 1.5)},
            {"value 33.3", slider(false, Orientation.HORIZONTAL, -1, null, 33.3)},
            {"vertical wide 80", slider(true, Orientation.VERTICAL, 80, null, 0)},
            {"vertical plain wide 30", slider(false, Orientation.VERTICAL, 30, null, 0)},
            {"vertical value 33.3", slider(true, Orientation.VERTICAL, -1, null, 33.3)}};
        VBox horizontal = new VBox(5);
        HBox vertical = new HBox(5);
        for (Object[] c : cases)
            (((Slider) c[1]).getOrientation() == Orientation.HORIZONTAL ? horizontal.getChildren() : vertical.getChildren()).add((Slider) c[1]);
        NumberAxis alone = new NumberAxis(0, 100, 25);
        alone.setPrefWidth(200);
        stage.setScene(new Scene(new VBox(horizontal, vertical, alone)));
        stage.show();
        javafx.animation.PauseTransition wait = new javafx.animation.PauseTransition(javafx.util.Duration.seconds(1));
        wait.setOnFinished(e -> {
            for (Object[] c : cases) {
                Slider s = (Slider) c[1];
                StringBuilder out = new StringBuilder(c[0] + ": size " + s.getWidth() + "x" + s.getHeight() + " pref " + s.prefWidth(-1) + "x" + s.prefHeight(-1) + " min " + s.minWidth(-1) + "x" + s.minHeight(-1)
                    + " max " + s.maxWidth(-1) + "x" + s.maxHeight(-1));
                for (Node n : s.getChildrenUnmodifiable())
                    out.append(" | ").append(n.getStyleClass()).append(" ").append(n.getLayoutX()).append(",").append(n.getLayoutY()).append(" ").append(((Region) n).getWidth()).append("x")
                        .append(((Region) n).getHeight());
                System.out.println(out);
            }
            System.out.println("NumberAxis alone: border " + (alone.getBorder() == null ? "null" : alone.getBorder().getStrokes().get(0).getTopStroke() + " widths " + alone.getBorder().getStrokes().get(0).getWidths() + " insets " + alone.getBorder().getInsets()) + " size " + alone.getWidth() + "x" + alone.getHeight());
            Platform.exit();
        });
        wait.play();
    }
}
