import javafx.animation.*;
import javafx.application.*;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.stage.*;
import java.util.*;

/** The preferred size of an indeterminate ProgressIndicator made in several ways and at several fonts. */
public class SpinnerSizeLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    public void start(Stage stage) {
        VBox root = new VBox(); root.setFillWidth(false);
        Map<String, ProgressIndicator> all = new LinkedHashMap<>();
        for (int size : new int[] {9, 13, 20}) {
            VBox box = new VBox(); box.setFillWidth(false);
            box.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: " + size + "px;");
            ProgressIndicator a = new ProgressIndicator(), b = new ProgressIndicator(-1), c = new ProgressIndicator(0.5);
            box.getChildren().addAll(a, b, c);
            all.put("font " + size + " new ProgressIndicator()", a);
            all.put("font " + size + " new ProgressIndicator(-1)", b);
            all.put("font " + size + " 0.5 then -1", c);
            root.getChildren().add(box);
        }
        ProgressIndicator plain = new ProgressIndicator();
        root.getChildren().add(plain);
        all.put("default font", plain);
        stage.setScene(new Scene(root, 300, 900)); stage.show();
        root.applyCss(); root.layout();
        for (var e : all.entrySet()) if (e.getKey().endsWith("then -1")) e.getValue().setProgress(-1);
        root.applyCss(); root.layout();
        for (var e : all.entrySet())
            System.out.println(e.getKey() + ": pref " + n(e.getValue().prefWidth(-1)) + " x " + n(e.getValue().prefHeight(-1)));
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
