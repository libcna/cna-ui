import javafx.application.*;
import javafx.geometry.VPos;
import javafx.scene.text.*;
import javafx.stage.*;
import java.util.*;

/** The height of lines of text: one line and three lines, the baseline, for many sizes of several fonts. */
public class LineLab extends Application {
    public void start(Stage stage) {
        double[] sizes = {6, 7, 8, 8.3, 9, 10, 11, 11.9, 12, 13, 13.5, 14, 15, 15.2, 16, 17, 18, 18.3, 20, 22, 24, 28, 32, 40, 48};
        for (String family : new String[] {"DejaVu Sans", "DejaVu Serif", "DejaVu Sans Mono"}) for (FontWeight weight : new FontWeight[] {FontWeight.NORMAL, FontWeight.BOLD}) {
            StringBuilder b = new StringBuilder(family + (weight == FontWeight.BOLD ? " Bold" : "") + ":");
            for (double size : sizes) {
                Font font = Font.font(family, weight, size);
                Text one = new Text("Xg"); one.setFont(font);
                Text three = new Text("Xg\nXg\nXg"); three.setFont(font);
                Text spaced = new Text("Xg\nXg"); spaced.setFont(font); spaced.setLineSpacing(2.5);
                b.append(String.format(Locale.US, " %s=%.3f/%.3f/%.3f/%.3f", size, one.getLayoutBounds().getHeight(), three.getLayoutBounds().getHeight(), one.getBaselineOffset(), spaced.getLayoutBounds().getHeight()));
            }
            System.out.println(b);
        }
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
