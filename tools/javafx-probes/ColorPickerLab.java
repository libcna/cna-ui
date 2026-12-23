import javafx.application.*;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.scene.paint.Color;
import javafx.stage.*;
import java.lang.reflect.*;
import java.util.*;

/** The sizes of a ColorPicker and of its parts at several sizes of the font, and the text that it shows for every
 *  named colour of javafx.scene.paint.Color and for some others. */
public class ColorPickerLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    static String m(Region r) { return "min " + n(r.minWidth(-1)) + " x " + n(r.minHeight(-1)) + " pref " + n(r.prefWidth(-1)) + " x " + n(r.prefHeight(-1)); }
    public void start(Stage stage) throws Exception {
        VBox root = new VBox(); root.setFillWidth(false);
        List<Runnable> later = new ArrayList<>();
        for (int size : new int[] {9, 10, 11, 12, 13, 14, 16, 20}) {
            VBox box = new VBox(); box.setFillWidth(false);
            box.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: " + size + "px;");
            ColorPicker white = new ColorPicker(), other = new ColorPicker(Color.web("#123456"));
            box.getChildren().addAll(white, other);
            root.getChildren().add(box);
            later.add(() -> {
                Region label = (Region) white.lookup(".color-picker-label"), button = (Region) white.lookup(".arrow-button");
                System.out.println("font " + size + " " + m(white) + " | #123456 " + m(other) + " | label " + m(label) + " padding " + label.getPadding()
                    + " | arrow-button " + m(button) + " padding " + button.getPadding());
            });
        }
        ColorPicker named = new ColorPicker();
        root.getChildren().add(named);
        stage.setScene(new Scene(root, 900, 900)); stage.show();
        root.applyCss(); root.layout();
        for (Runnable r : later) r.run();
        Label label = (Label) named.lookup(".color-picker-label");
        List<String> names = new ArrayList<>();
        List<Color> colors = new ArrayList<>();
        for (Field f : Color.class.getFields())
            if (f.getType() == Color.class && Modifier.isStatic(f.getModifiers())) { names.add(f.getName()); colors.add((Color) f.get(null)); }
        for (String web : new String[] {"#8b008b80", "#12345600", "#123456", "#ff0000fe"}) { names.add(web); colors.add(Color.web(web)); }
        for (int i = 0; i < names.size(); ++i) {
            named.setValue(colors.get(i)); root.applyCss(); root.layout();
            System.out.println(names.get(i) + " '" + label.getText() + "'");
        }
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
