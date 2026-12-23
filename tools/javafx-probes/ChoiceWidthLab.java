import javafx.application.*;
import javafx.collections.*;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.scene.text.*;
import javafx.stage.*;
import java.util.*;

/** What the preferred width of a ChoiceBox follows: its value, its items, the font of the scene and the default font. */
public class ChoiceWidthLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    static String m(Region r) { return "min " + n(r.minWidth(-1)) + " x " + n(r.minHeight(-1)) + " pref " + n(r.prefWidth(-1)) + " x " + n(r.prefHeight(-1)); }
    static ChoiceBox<String> choice(String value, String... items) {
        ChoiceBox<String> c = new ChoiceBox<>(FXCollections.observableArrayList(items));
        if (value != null) c.setValue(value);
        return c;
    }
    public void start(Stage stage) {
        System.out.println("default font " + Font.getDefault());
        for (Font f : new Font[] {Font.getDefault(), Font.font("DejaVu Sans", 13)})
            for (String t : new String[] {"One", "Three", "A rather long item"}) {
                Text text = new Text(t); text.setFont(f);
                System.out.println("text " + f.getFamily() + " " + n(f.getSize()) + " '" + t + "' " + n(text.getLayoutBounds().getWidth()) + " x " + n(text.getLayoutBounds().getHeight()));
            }
        VBox root = new VBox(); root.setFillWidth(false);
        List<Runnable> later = new ArrayList<>();
        for (int size : new int[] {9, 13, 20, 40}) {
            VBox box = new VBox(); box.setFillWidth(false);
            box.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: " + size + "px;");
            root.getChildren().add(box);
            ChoiceBox<String> empty = choice(null), none = choice(null, "One", "Two", "Three"), one = choice("One", "One", "Two", "Three");
            ChoiceBox<String> three = choice("Three", "One", "Two", "Three"), wide = choice("One", "One", "A rather long item");
            ChoiceBox<String> shortItems = choice("a", "a", "b"), longValue = choice("A rather long item", "a", "A rather long item");
            box.getChildren().addAll(empty, none, one, three, wide, shortItems, longValue);
            later.add(() -> {
                System.out.println("font " + size + " empty " + m(empty) + " | no value " + m(none) + " | One " + m(one) + " | Three " + m(three));
                System.out.println("font " + size + " wide item " + m(wide) + " | short items " + m(shortItems) + " | long value " + m(longValue));
                for (ChoiceBox<String> c : List.of(empty, one, three)) {
                    Region label = (Region) c.lookup(".label"), button = (Region) c.lookup(".open-button"), arrow = (Region) c.lookup(".arrow");
                    System.out.println("font " + size + " parts of " + c.getValue() + ": padding " + c.getPadding() + " | label " + m(label) + " padding " + label.getPadding()
                        + " | open-button " + m(button) + " padding " + button.getPadding() + " | arrow " + m(arrow) + " padding " + arrow.getPadding());
                }
            });
        }
        Scene scene = new Scene(root, 900, 2000);
        // With "styled", a style sheet of the scene gives popups another font; does the width follow it?
        if (getParameters().getRaw().contains("styled"))
            scene.getStylesheets().add("data:text/css," + java.net.URLEncoder.encode(".context-menu { -fx-font-size: 20px; }", java.nio.charset.StandardCharsets.UTF_8).replace("+", "%20"));
        stage.setScene(scene); stage.show();
        root.applyCss(); root.layout();
        for (Runnable r : later) r.run();
        if (getParameters().getRaw().contains("styled")) { Platform.exit(); return; }
        // The popup, when it is open.
        ChoiceBox<String> open = (ChoiceBox<String>) ((VBox) root.getChildren().get(1)).getChildren().get(3);
        open.show();
        Platform.runLater(() -> {
            for (Window w : Window.getWindows())
                if (w instanceof ContextMenu menu) {
                    Region content = (Region) menu.getScene().getRoot();
                    System.out.println("open popup of Three at font 13: window " + n(w.getWidth()) + " x " + n(w.getHeight()) + ", root " + n(content.getWidth()) + " x " + n(content.getHeight())
                        + " pref " + n(content.prefWidth(-1)) + ", font of an item " + ((Labeled) content.lookup(".label")).getFont());
                }
            System.out.println("after showing: " + m(open));
            Platform.exit();
        });
    }
    public static void main(String[] a) { launch(a); }
}
