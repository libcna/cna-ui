import javafx.application.*;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.scene.paint.Color;
import javafx.scene.text.Text;
import javafx.stage.*;
import java.util.*;

/** The sizes of progress indicators and colour pickers with several values and fonts. */
public class IndicatorLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    public void start(Stage stage) {
        VBox root = new VBox(); root.setFillWidth(false);
        List<String> lines = new ArrayList<>();
        List<Runnable> later = new ArrayList<>();
        for (int size : new int[] {13, 20, 9}) {
            VBox box = new VBox(); box.setFillWidth(false);
            box.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: " + size + "px;");
            root.getChildren().add(box);
            for (double value : new double[] {0, 0.05, 0.5, 0.999, 1.0, -1}) {
                ProgressIndicator p = new ProgressIndicator(value); box.getChildren().add(p);
                later.add(() -> {
                    Node text = p.lookup(".percentage"), ind = p.lookup(".indicator"), spinner = p.lookup(".spinner");
                    lines.add("indicator font " + size + " value " + value + ": pref " + n(p.prefWidth(-1)) + " x " + n(p.prefHeight(-1)) + " min " + n(p.minWidth(-1)) + " x " + n(p.minHeight(-1)) + " max " + n(p.maxWidth(-1))
                        + (text instanceof Text t ? " text '" + t.getText() + "' " + n(t.getLayoutBounds().getWidth()) + "x" + n(t.getLayoutBounds().getHeight()) + " at " + n(t.getLayoutX()) + "," + n(t.getLayoutY()) + " font " + t.getFont().getSize() : "")
                        + (ind != null ? " circle at " + n(ind.getLayoutX()) + "," + n(ind.getLayoutY()) : ""));
                });
            }
            for (Color c : new Color[] {Color.WHITE, Color.RED, Color.web("#336699"), Color.LIGHTGOLDENRODYELLOW, null}) {
                ColorPicker p = c == null ? new ColorPicker() : new ColorPicker(c); box.getChildren().add(p);
                later.add(() -> {
                    Labeled label = (Labeled) p.lookup(".color-picker-label");
                    lines.add("picker font " + size + " colour " + c + ": pref " + n(p.prefWidth(-1)) + " x " + n(p.prefHeight(-1)) + " min " + n(p.minWidth(-1)) + " label '" + label.getText() + "' pref " + n(label.prefWidth(-1)));
                });
            }
            ChoiceBox<String> choice = new ChoiceBox<>(javafx.collections.FXCollections.observableArrayList("One", "Two", "Three")); choice.setValue("One"); box.getChildren().add(choice);
            ChoiceBox<String> empty = new ChoiceBox<>(); box.getChildren().add(empty);
            ChoiceBox<String> wide = new ChoiceBox<>(javafx.collections.FXCollections.observableArrayList("i", "A much longer item")); wide.setValue("i"); box.getChildren().add(wide);
            later.add(() -> lines.add("choice font " + size + ": items " + n(choice.prefWidth(-1)) + " x " + n(choice.prefHeight(-1)) + " min " + n(choice.minWidth(-1)) + " | empty " + n(empty.prefWidth(-1)) + " min " + n(empty.minWidth(-1)) + " | wide " + n(wide.prefWidth(-1)) + " label " + n(wide.lookup(".label").prefWidth(-1)) + " button " + n(wide.lookup(".open-button").prefWidth(-1))));
            ScrollBar bar = new ScrollBar(); box.getChildren().add(bar);
            later.add(() -> lines.add("scroll bar font " + size + ": " + n(bar.prefWidth(-1)) + " x " + n(bar.prefHeight(-1)) + " button " + n(bar.lookup(".increment-button").prefWidth(-1)) + "x" + n(bar.lookup(".increment-button").prefHeight(-1)) + " arrow " + n(bar.lookup(".increment-arrow").prefWidth(-1)) + "x" + n(bar.lookup(".increment-arrow").prefHeight(-1))));
        }
        stage.setScene(new Scene(root, 600, 1500)); stage.show();
        root.applyCss(); root.layout();
        for (Runnable r : later) r.run();
        for (String l : lines) System.out.println(l);
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
