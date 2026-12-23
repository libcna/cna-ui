import javafx.application.*;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.stage.*;
import java.util.*;

/** The box of a check box and the circle of a radio button with their marks, at several sizes of the font. */
public class MarkLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.3f", v); }
    static String r(Region r) { return r.getClass().getSimpleName() + " pref " + n(r.prefWidth(-1)) + " x " + n(r.prefHeight(-1)) + " size " + n(r.getWidth()) + " x " + n(r.getHeight()) + " padding " + r.getPadding() + " snap " + r.isSnapToPixel(); }
    public void start(Stage stage) {
        VBox root = new VBox(); root.setFillWidth(false);
        List<Runnable> later = new ArrayList<>();
        for (int size : new int[] {9, 10, 11, 12, 13, 14, 15, 16, 18, 20}) {
            RadioButton radio = new RadioButton("Radio"); CheckBox check = new CheckBox("Check");
            HBox box = new HBox(radio, check);
            box.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: " + size + "px;");
            root.getChildren().add(box);
            later.add(() -> {
                System.out.println("font " + size + " RadioButton pref " + n(radio.prefWidth(-1)) + " x " + n(radio.prefHeight(-1)) + " | .radio " + r((Region) radio.lookup(".radio")) + " | .dot " + r((Region) radio.lookup(".dot")));
                System.out.println("font " + size + " CheckBox pref " + n(check.prefWidth(-1)) + " x " + n(check.prefHeight(-1)) + " | .box " + r((Region) check.lookup(".box")) + " | .mark " + r((Region) check.lookup(".mark")));
            });
        }
        stage.setScene(new Scene(root, 600, 900)); stage.show();
        root.applyCss(); root.layout();
        for (Runnable x : later) x.run();
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
