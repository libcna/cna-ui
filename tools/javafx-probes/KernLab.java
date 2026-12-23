import javafx.application.*;
import javafx.scene.*;
import javafx.scene.layout.*;
import javafx.scene.text.*;
import javafx.stage.*;
import java.util.*;

/** The widths of texts in DejaVu Sans 13: whether pairs of letters are moved together and letters joined. */
public class KernLab extends Application {
    public void start(Stage stage) {
        String[] texts = {"Tab", "T", "a", "b", "Ta", "ab", "AVATAR", "A", "V", "AV", "VA", "fi", "f", "i", "ffi", "fl", "office", "To", "o", "WA", "W", "Te", "e", "Toggle", "Yo.", "Y", ".", "P.", "P", "r.", "r", "11", "1", "LT", "L", "ÁV", "Á"};
        Font[] fonts = {Font.font("DejaVu Sans", 13), Font.font("DejaVu Sans", 20), Font.font("DejaVu Sans", FontWeight.BOLD, 13), Font.font("DejaVu Serif", 13)};
        for (Font font : fonts) {
            StringBuilder b = new StringBuilder(font.getName() + " " + font.getSize() + ":");
            for (String s : texts) { Text t = new Text(s); t.setFont(font); b.append(" ").append(s).append("=").append(String.format(Locale.US, "%.3f", t.getLayoutBounds().getWidth())); }
            System.out.println(b);
        }
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
