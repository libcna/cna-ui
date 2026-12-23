import javafx.application.*;
import javafx.collections.*;
import javafx.geometry.Insets;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.scene.shape.Shape;
import javafx.stage.*;
import java.util.*;

/** The parts of controls once they are laid out at their preferred size: style classes, place, size and padding, with the font DejaVu Sans 13. */
public class PartsLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.1f", v); }
    static void dump(Node node, int depth) {
        StringBuilder b = new StringBuilder();
        for (int i = 0; i < depth; ++i) b.append("  ");
        b.append(node.getClass().getSimpleName()).append(node.getStyleClass().isEmpty() ? "" : "." + String.join(".", node.getStyleClass()));
        b.append(" at ").append(n(node.getLayoutX() + node.getLayoutBounds().getMinX())).append(",").append(n(node.getLayoutY() + node.getLayoutBounds().getMinY()));
        b.append(" size ").append(n(node.getLayoutBounds().getWidth())).append("x").append(n(node.getLayoutBounds().getHeight()));
        if (node instanceof Region r) {
            Insets p = r.getPadding(), i = r.getInsets();
            if (!p.equals(Insets.EMPTY)) b.append(" padding ").append(n(p.getTop())).append(" ").append(n(p.getRight())).append(" ").append(n(p.getBottom())).append(" ").append(n(p.getLeft()));
            if (!i.equals(p)) b.append(" insets ").append(n(i.getTop())).append(" ").append(n(i.getRight())).append(" ").append(n(i.getBottom())).append(" ").append(n(i.getLeft()));
            b.append(" pref ").append(n(r.prefWidth(-1))).append("x").append(n(r.prefHeight(-1)));
        }
        if (node instanceof Labeled l && l.getLabelPadding() != null && !l.getLabelPadding().equals(Insets.EMPTY)) b.append(" labelPadding left ").append(n(l.getLabelPadding().getLeft()));
        if (!node.isVisible()) b.append(" hidden");
        if (!node.isManaged()) b.append(" unmanaged");
        System.out.println(b);
        if (node instanceof Parent p && depth < 10) for (Node child : p.getChildrenUnmodifiable()) dump(child, depth + 1);
    }
    public void start(Stage stage) {
        LinkedHashMap<String, Control> c = new LinkedHashMap<>();
        c.put("MenuButton", new MenuButton("Menu"));
        c.put("SplitMenuButton", new SplitMenuButton());
        c.put("ComboBox empty", new ComboBox<String>());
        ComboBox<String> f = new ComboBox<>(FXCollections.observableArrayList("One", "Two", "Three")); f.setValue("One"); c.put("ComboBox items", f);
        ChoiceBox<String> h = new ChoiceBox<>(FXCollections.observableArrayList("One", "Two", "Three")); h.setValue("One"); c.put("ChoiceBox", h);
        c.put("ColorPicker", new ColorPicker());
        c.put("TitledPane", new TitledPane("Title", new Label("content")));
        c.put("TabPane", new TabPane(new Tab("Tab", new Label("content"))));
        c.put("Pagination", new Pagination(5));
        c.put("ProgressIndicator", new ProgressIndicator(0.5));
        c.put("ProgressIndicator indeterminate", new ProgressIndicator());
        c.put("CheckBox", new CheckBox("Check"));
        c.put("RadioButton", new RadioButton("Radio"));
        c.put("ToggleButton", new ToggleButton("Toggle"));
        c.put("ScrollBar", new ScrollBar());
        c.put("Slider", new Slider());
        c.put("MenuBar", new MenuBar(new Menu("File")));
        c.put("DatePicker", new DatePicker());
        ComboBox<String> g = new ComboBox<>(FXCollections.observableArrayList("One", "Two", "Three")); g.setEditable(true); c.put("ComboBox editable", g);
        c.put("Spinner", new Spinner<Integer>(0, 10, 5));
        c.put("TextField", new TextField());
        VBox box = new VBox();
        box.setFillWidth(false);
        box.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        box.getChildren().addAll(c.values());
        stage.setScene(new Scene(box, 600, 1200)); stage.show();
        box.applyCss(); box.layout();
        for (Map.Entry<String, Control> x : c.entrySet()) { System.out.println("# " + x.getKey()); dump(x.getValue(), 0); }
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
