import javafx.application.*;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.scene.text.Text;
import javafx.stage.*;
import java.util.*;

/** Labels with snapToPixel on and off: sizes, baseline and the place of the text, with one and with three lines. */
public class LabelSnapLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    public void start(Stage stage) {
        VBox root = new VBox(); root.setFillWidth(false);
        root.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        List<Label> labels = new ArrayList<>();
        for (String text : new String[] {"x", "one\ntwo\nthree"})
            for (boolean snap : new boolean[] {true, false})
                for (String padding : new String[] {"0", "2.2 2.2 3.3 3.3"}) {
                    Label l = new Label(text); l.setSnapToPixel(snap); l.setStyle("-fx-padding: " + padding + ";");
                    labels.add(l); root.getChildren().add(l);
                }
        stage.setScene(new Scene(root, 300, 600)); stage.show();
        root.applyCss(); root.layout();
        for (Label l : labels) {
            Text t = (Text) l.lookup(".text");
            System.out.println("'" + l.getText().replace("\n", "|") + "' snap " + l.isSnapToPixel() + " padding " + l.getPadding().getTop() + ": pref " + n(l.prefWidth(-1)) + " x " + n(l.prefHeight(-1))
                + " min " + n(l.minWidth(-1)) + " x " + n(l.minHeight(-1)) + " baseline " + n(l.getBaselineOffset()) + " text at " + n(t.getLayoutX()) + ", " + n(t.getLayoutY()));
        }
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
