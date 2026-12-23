import javafx.application.*;
import javafx.scene.*;
import javafx.scene.control.Label;
import javafx.scene.layout.*;
import javafx.scene.text.*;
import javafx.stage.*;
import java.util.*;

/** The height of a text in a scene with each kind of bounds, and of the text inside a label, for many sizes. */
public class LineLab2 extends Application {
    public void start(Stage stage) {
        double[] sizes = {6, 7, 8, 8.3, 9, 10, 11, 11.9, 12, 13, 13.5, 14, 15, 15.2, 16, 17, 18, 18.3, 20, 22, 24, 28, 32, 40, 48};
        Pane root = new Pane();
        stage.setScene(new Scene(root, 300, 300)); stage.show();
        for (TextBoundsType type : TextBoundsType.values()) {
            StringBuilder b = new StringBuilder(type + ":");
            for (double size : sizes) {
                Text one = new Text("Xg"); one.setFont(Font.font("DejaVu Sans", size)); one.setBoundsType(type);
                Text two = new Text("Xg\nXg"); two.setFont(Font.font("DejaVu Sans", size)); two.setBoundsType(type);
                root.getChildren().setAll(one, two); root.applyCss(); root.layout();
                b.append(String.format(Locale.US, " %s=%.3f/%.3f/%.3f", size, one.getLayoutBounds().getHeight(), two.getLayoutBounds().getHeight(), one.getLayoutBounds().getMinY()));
            }
            System.out.println(b);
        }
        StringBuilder b = new StringBuilder("label:");
        for (double size : sizes) {
            Label one = new Label("Xg"), two = new Label("Xg\nXg");
            one.setFont(Font.font("DejaVu Sans", size)); two.setFont(Font.font("DejaVu Sans", size));
            root.getChildren().setAll(one, two); root.applyCss(); root.layout();
            Node text = one.lookup(".text");
            b.append(String.format(Locale.US, " %s=%.3f/%.3f/%.3f/%.3f", size, one.prefHeight(-1), two.prefHeight(-1), text.getLayoutBounds().getHeight(), one.getBaselineOffset()));
        }
        System.out.println(b);
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
