import javafx.application.*;
import javafx.geometry.*;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.stage.*;
import java.util.*;

/** The width of a ContextMenu and of its parts, with radio, check and plain items, with JavaFX's default font. */
public class MenuWidthLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    static void dump(Node node, String indent) {
        String classes = String.join(".", node.getStyleClass());
        String size = node instanceof Region r ? n(r.getWidth()) + " x " + n(r.getHeight()) + " pref " + n(r.prefWidth(-1)) + " x " + n(r.prefHeight(-1)) + " padding " + r.getPadding() : n(node.getLayoutBounds().getWidth()) + " x " + n(node.getLayoutBounds().getHeight());
        System.out.println(indent + node.getClass().getSimpleName() + (classes.isEmpty() ? "" : " ." + classes) + " at " + n(node.getLayoutX()) + ", " + n(node.getLayoutY()) + " " + size);
        if (node instanceof Parent p)
            for (Node child : p.getChildrenUnmodifiable())
                dump(child, indent + "  ");
    }
    List<ContextMenu> menus = new ArrayList<>();
    List<String> names = new ArrayList<>();
    void add(String name, MenuItem... items) { menus.add(new ContextMenu(items)); names.add(name); }
    public void start(Stage stage) {
        add("radio One Two Three", new RadioMenuItem("One"), new RadioMenuItem("Two"), new RadioMenuItem("Three"));
        add("radio a b", new RadioMenuItem("a"), new RadioMenuItem("b"));
        add("radio long", new RadioMenuItem("One"), new RadioMenuItem("A rather long item"));
        add("plain One Two Three", new MenuItem("One"), new MenuItem("Two"), new MenuItem("Three"));
        add("check Three", new CheckMenuItem("Three"));
        RadioMenuItem on = new RadioMenuItem("Two"); on.setSelected(true);
        add("radio selected", new RadioMenuItem("One"), on);
        CheckMenuItem ticked = new CheckMenuItem("Two"); ticked.setSelected(true);
        add("check selected", new CheckMenuItem("One"), ticked);
        add("empty");
        MenuItem saved = new MenuItem("Save"); saved.setAccelerator(javafx.scene.input.KeyCombination.keyCombination("Shortcut+S"));
        add("accelerator", saved, new MenuItem("Open"));
        add("submenu", new Menu("More", null, new MenuItem("x")), new MenuItem("Open"));
        add("graphic", new MenuItem("Open", new javafx.scene.shape.Rectangle(10, 10)), new MenuItem("Close"));
        add("separator", new MenuItem("Open"), new SeparatorMenuItem(), new MenuItem("Close"));
        for (int size : new int[] {9, 20}) {
            add("radio One Two Three at " + size, new RadioMenuItem("One"), new RadioMenuItem("Two"), new RadioMenuItem("Three"));
            menus.get(menus.size() - 1).setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: " + size + "px;");
            add("plain One Two Three at " + size, new MenuItem("One"), new MenuItem("Two"), new MenuItem("Three"));
            menus.get(menus.size() - 1).setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: " + size + "px;");
        }
        Button anchor = new Button("anchor");
        stage.setScene(new Scene(new StackPane(anchor), 300, 200)); stage.show();
        next(anchor, 0);
    }
    void next(Button anchor, int i) {
        if (i == menus.size()) { Platform.exit(); return; }
        ContextMenu menu = menus.get(i);
        menu.show(anchor, Side.BOTTOM, 0, 0);
        Platform.runLater(() -> {
            Parent root = menu.getScene().getRoot();
            System.out.println(names.get(i) + ": window " + n(menu.getWidth()) + " x " + n(menu.getHeight()));
            dump(root, "  ");
            menu.hide();
            Platform.runLater(() -> next(anchor, i + 1));
        });
    }
    public static void main(String[] a) { launch(a); }
}
