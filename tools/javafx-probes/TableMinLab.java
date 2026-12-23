import javafx.application.*;
import javafx.beans.property.SimpleStringProperty;
import javafx.collections.*;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.stage.*;
import java.util.*;

/** The least and preferred sizes of tables with and without columns and items, and of their parts. */
public class TableMinLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    static String m(Region r) { return "min " + n(r.minWidth(-1)) + " x " + n(r.minHeight(-1)) + " pref " + n(r.prefWidth(-1)) + " x " + n(r.prefHeight(-1)); }
    static TableView<String> table(int columns, String... items) {
        TableView<String> t = new TableView<>(FXCollections.observableArrayList(items));
        for (int i = 0; i < columns; ++i) {
            TableColumn<String, String> c = new TableColumn<>(i == 0 ? "First" : "A longer heading");
            c.setCellValueFactory(d -> new SimpleStringProperty(d.getValue()));
            t.getColumns().add(c);
        }
        return t;
    }
    public void start(Stage stage) {
        VBox root = new VBox(); root.setFillWidth(false);
        List<Runnable> later = new ArrayList<>();
        for (int size : new int[] {9, 13, 20}) {
            VBox box = new VBox(); box.setFillWidth(false);
            box.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: " + size + "px;");
            Map<String, TableView<String>> all = new LinkedHashMap<>();
            all.put("no columns, empty", table(0));
            all.put("no columns, items", table(0, "a", "b"));
            all.put("one column, empty", table(1));
            all.put("one column, items", table(1, "a", "b"));
            all.put("two columns, items", table(2, "a", "b"));
            TableView<String> placeholder = table(1); placeholder.setPlaceholder(new Label("Nothing here at all")); all.put("own placeholder", placeholder);
            TableView<String> none = table(1); none.setPlaceholder(null); all.put("no placeholder", none);
            box.getChildren().addAll(all.values());
            root.getChildren().add(box);
            later.add(() -> {
                for (var e : all.entrySet()) {
                    TableView<String> t = e.getValue();
                    StringBuilder b = new StringBuilder("font " + size + " " + e.getKey() + ": " + m(t) + " insets " + t.getInsets());
                    for (String part : new String[] {".column-header-background", ".nested-column-header", ".column-header", ".filler", ".placeholder", ".virtual-flow", ".table-row-cell"}) {
                        Node node = t.lookup(part);
                        if (node instanceof Region r) b.append(" | ").append(part).append(" ").append(m(r));
                    }
                    System.out.println(b);
                    if (e.getKey().equals("one column, items") || e.getKey().equals("no columns, empty"))
                        for (Node child : ((Parent) t.lookup(".column-header-background")).getChildrenUnmodifiable())
                            System.out.println("    header child " + child.getClass().getSimpleName() + " ." + String.join(".", child.getStyleClass()) + " managed " + child.isManaged() + " visible " + child.isVisible()
                                + (child instanceof Region r ? " " + m(r) + " padding " + r.getPadding() : ""));
                    if (e.getKey().equals("one column, items"))
                        for (String part : new String[] {".table-column", ".table-column > .label", ".column-header > .label"})
                            for (Node node : t.lookupAll(part))
                                if (node instanceof Region r && r.getStyleClass().size() > 0)
                                    System.out.println("    " + part + " " + r.getClass().getSimpleName() + " ." + String.join(".", r.getStyleClass()) + " " + m(r) + " size " + n(r.getWidth()) + " x " + n(r.getHeight()) + " padding " + r.getPadding());
                    if (e.getKey().equals("one column, items"))
                        for (Node image : t.lookupAll(".show-hide-column-image"))
                            System.out.println("    image " + m((Region) image) + " padding " + ((Region) image).getPadding() + " shape " + (((Region) image).getShape() != null));
                }
            });
        }
        stage.setScene(new Scene(root, 900, 3000)); stage.show();
        root.applyCss(); root.layout();
        for (Runnable r : later) r.run();
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
