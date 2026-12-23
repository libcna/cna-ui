import javafx.application.*;
import javafx.collections.*;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.scene.text.*;
import javafx.stage.*;
import java.util.*;

/** What the preferred width of a ComboBox follows: its value, its items, its font; its button cell and its arrow button. */
public class ComboWidthLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    static String m(Region r) { return "min " + n(r.minWidth(-1)) + " x " + n(r.minHeight(-1)) + " pref " + n(r.prefWidth(-1)) + " x " + n(r.prefHeight(-1)); }
    static ComboBox<String> combo(String value, String... items) {
        ComboBox<String> c = new ComboBox<>(FXCollections.observableArrayList(items));
        if (value != null) c.setValue(value);
        return c;
    }
    public void start(Stage stage) {
        VBox root = new VBox(); root.setFillWidth(false);
        List<Runnable> later = new ArrayList<>();
        for (int size : new int[] {9, 13, 20, 40}) {
            VBox box = new VBox(); box.setFillWidth(false);
            box.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: " + size + "px;");
            root.getChildren().add(box);
            ComboBox<String> empty = combo(null), none = combo(null, "One", "Two", "Three"), one = combo("One", "One", "Two", "Three");
            ComboBox<String> three = combo("Three", "One", "Two", "Three"), wide = combo("One", "One", "A rather long item");
            ComboBox<String> shortItems = combo("a", "a", "b"), longValue = combo("A rather long item", "a", "A rather long item");
            ComboBox<String> outside = combo("Not an item", "a", "b");
            box.getChildren().addAll(empty, none, one, three, wide, shortItems, longValue, outside);
            later.add(() -> {
                System.out.println("font " + size + " empty " + m(empty) + " | no value " + m(none) + " | One " + m(one) + " | Three " + m(three));
                System.out.println("font " + size + " wide item " + m(wide) + " | short items " + m(shortItems) + " | long value " + m(longValue) + " | value outside " + m(outside));
                for (String t : new String[] {"Three", "A rather long item", "b", "Not an item", "One"}) {
                    Text text = new Text(t); text.setFont(Font.font("DejaVu Sans", size));
                    System.out.println("font " + size + " text '" + t + "' " + n(text.getLayoutBounds().getWidth()));
                }
                for (ComboBox<String> c : List.of(empty, none, one, three, wide, shortItems, longValue, outside)) {
                    Region list = (Region) ((javafx.scene.control.skin.ComboBoxListViewSkin<?>) c.getSkin()).getPopupContent();
                    System.out.println("font " + size + " popup list of " + c.getItems() + ": " + m(list) + " insets " + list.getInsets() + " in scene " + (list.getScene() != null));
                }
                for (ComboBox<String> c : List.of(empty, one, three, wide)) {
                    ListCell<?> cell = c.getButtonCell() != null ? c.getButtonCell() : null;
                    Region button = (Region) c.lookup(".arrow-button");
                    for (Node child : c.getChildrenUnmodifiable())
                        if (child instanceof ListCell<?> l) cell = l;
                    System.out.println("font " + size + " parts of " + c.getValue() + ": button cell '" + (cell == null ? "?" : cell.getText()) + "' " + (cell == null ? "" : m(cell) + " padding " + cell.getPadding())
                        + " | arrow-button " + m(button) + " padding " + button.getPadding());
                }
            });
        }
        stage.setScene(new Scene(root, 900, 2000)); stage.show();
        root.applyCss(); root.layout();
        for (Runnable r : later) r.run();
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
