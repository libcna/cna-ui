import javafx.application.*;
import javafx.scene.*;
import javafx.scene.chart.NumberAxis;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.stage.*;
import java.util.*;

/** The parts of a slider with marks and numbers: where they lie, how large they are, and what the axis says. */
public class SliderTicksLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    static void parts(String name, Slider s) {
        StringBuilder b = new StringBuilder(name + ": pref " + n(s.prefWidth(-1)) + " x " + n(s.prefHeight(-1)) + " min " + n(s.minWidth(-1)) + " x " + n(s.minHeight(-1))
            + " size " + n(s.getWidth()) + " x " + n(s.getHeight()) + " padding " + s.getPadding());
        System.out.println(b);
        for (Node child : s.getChildrenUnmodifiable()) {
            StringBuilder c = new StringBuilder("    " + child.getClass().getSimpleName() + " ." + String.join(".", child.getStyleClass()) + " at " + n(child.getLayoutX()) + "," + n(child.getLayoutY()));
            if (child instanceof Region r) c.append(" size ").append(n(r.getWidth())).append(" x ").append(n(r.getHeight())).append(" pref ").append(n(r.prefWidth(-1))).append(" x ").append(n(r.prefHeight(-1))).append(" padding ").append(r.getPadding());
            if (child instanceof NumberAxis a) c.append(" side ").append(a.getSide()).append(" tickLength ").append(a.getTickLength()).append(" minorTickLength ").append(a.getMinorTickLength())
                .append(" tickLabelGap ").append(a.getTickLabelGap()).append(" tickLabelFont ").append(a.getTickLabelFont()).append(" minorTickCount ").append(a.getMinorTickCount())
                .append(" tickUnit ").append(a.getTickUnit()).append(" bounds ").append(a.getLowerBound()).append("..").append(a.getUpperBound()).append(" autoRanging ").append(a.isAutoRanging());
            System.out.println(c);
            if (child instanceof Parent p)
                for (Node g : p.getChildrenUnmodifiable())
                    System.out.println("        " + g.getClass().getSimpleName() + " ." + String.join(".", g.getStyleClass()) + " at " + n(g.getLayoutX()) + "," + n(g.getLayoutY()) + " bounds " + g.getBoundsInParent()
                        + (g instanceof javafx.scene.text.Text t ? " text '" + t.getText() + "' font " + t.getFont() : ""));
        }
    }
    public void start(Stage stage) {
        Slider ticks = new Slider();
        ticks.setShowTickMarks(true);
        ticks.setShowTickLabels(true);
        Slider marks = new Slider();
        marks.setShowTickMarks(true);
        Slider labels = new Slider();
        labels.setShowTickLabels(true);
        Slider plain = new Slider();
        Slider vertical = new Slider();
        vertical.setOrientation(javafx.geometry.Orientation.VERTICAL);
        vertical.setShowTickMarks(true);
        vertical.setShowTickLabels(true);
        VBox box = new VBox(ticks, marks, labels, plain, vertical);
        box.setFillWidth(false);
        box.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        stage.setScene(new Scene(box, 400, 600));
        stage.show();
        box.applyCss();
        box.layout();
        parts("ticks", ticks);
        parts("marks", marks);
        parts("labels", labels);
        parts("plain", plain);
        parts("vertical", vertical);
        Platform.exit();
    }
    public static void main(String[] args) { launch(args); }
}
