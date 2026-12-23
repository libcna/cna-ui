import javafx.application.*;
import javafx.scene.*;
import javafx.scene.control.Label;
import javafx.scene.layout.*;
import javafx.scene.text.*;
import javafx.stage.*;
import java.util.*;

/** The height and the baseline of labels in several fonts and sizes. */
public class LineLab3 extends Application {
    public void start(Stage stage) {
        double[] sizes = {6, 7, 8, 8.3, 9, 10, 11, 11.9, 12, 13, 13.5, 14, 15, 15.2, 16, 17, 18, 18.3, 20, 22, 24, 28, 32, 40, 48};
        Pane root = new Pane();
        stage.setScene(new Scene(root, 300, 300)); stage.show();
        for (String family : new String[] {"DejaVu Sans", "DejaVu Serif", "DejaVu Sans Mono", "Liberation Sans", "Noto Sans", "FreeSans"}) for (FontWeight weight : new FontWeight[] {FontWeight.NORMAL, FontWeight.BOLD}) {
            Font probe = Font.font(family, weight, 13);
            StringBuilder b = new StringBuilder(probe.getName() + " (" + probe.getFamily() + "):");
            for (double size : sizes) {
                Label one = new Label("Xg"), two = new Label("Xg\nXg");
                one.setFont(Font.font(family, weight, size)); two.setFont(Font.font(family, weight, size));
                root.getChildren().setAll(one, two); root.applyCss(); root.layout();
                Text plain = new Text("Xg"); plain.setFont(Font.font(family, weight, size));
                b.append(String.format(Locale.US, " %s=%.0f/%.0f/%.0f/%.3f/%.3f", size, one.prefHeight(-1), two.prefHeight(-1), one.getBaselineOffset(), plain.getLayoutBounds().getHeight(), plain.getBaselineOffset()));
            }
            System.out.println(b);
        }
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
