import javafx.application.*;
import javafx.beans.property.SimpleStringProperty;
import javafx.collections.FXCollections;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.stage.*;
import java.util.*;

/** Rows and cells of tables, tree tables, lists and trees at three fonts: heights, paddings, insets, text heights. */
public class CellPadLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    public void start(Stage stage) {
        VBox box = new VBox();
        Map<String, Control> all = new LinkedHashMap<>();
        for (String font : new String[] {"9", "13", "20"}) {
            TableView<String> table = new TableView<>(FXCollections.observableArrayList("a", "b"));
            TableColumn<String, String> c = new TableColumn<>("C");
            c.setCellValueFactory(d -> new SimpleStringProperty(d.getValue()));
            table.getColumns().add(c);
            TreeItem<String> root = new TreeItem<>("r");
            root.getChildren().add(new TreeItem<>("c"));
            root.setExpanded(true);
            TreeTableView<String> tree = new TreeTableView<>(root);
            TreeTableColumn<String, String> tc = new TreeTableColumn<>("C");
            tc.setCellValueFactory(d -> new SimpleStringProperty(d.getValue().getValue()));
            tree.getColumns().add(tc);
            ListView<String> list = new ListView<>(FXCollections.observableArrayList("a", "b"));
            TreeView<String> treeView = new TreeView<>(root);
            for (Control k : new Control[] {table, tree, list, treeView}) {
                k.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: " + font + "px;");
                k.setPrefSize(200, 120);
                all.put(k.getClass().getSimpleName() + " " + font, k);
                box.getChildren().add(k);
            }
        }
        stage.setScene(new Scene(new ScrollPane(box), 400, 900));
        stage.show();
        box.applyCss();
        box.layout();
        for (var e : all.entrySet()) {
            Control k = e.getValue();
            k.applyCss();
            k.layout();
            StringBuilder s = new StringBuilder(e.getKey() + ":");
            for (String part : new String[] {".table-row-cell", ".tree-table-row-cell", ".table-cell", ".tree-table-cell", ".list-cell", ".tree-cell"})
                for (Node node : k.lookupAll(part))
                    if (node instanceof IndexedCell<?> cell && cell.getIndex() == 0 && !cell.isEmpty()) {
                        Region r = (Region) node;
                        s.append(" ").append(part).append(" h ").append(n(r.getHeight())).append(" pref ").append(n(r.prefHeight(-1))).append(" min ").append(n(r.minHeight(-1)))
                         .append(" padding ").append(r.getPadding().getTop()).append("/").append(r.getPadding().getRight()).append("/").append(r.getPadding().getBottom()).append("/").append(r.getPadding().getLeft())
                         .append(" insets ").append(n(r.getInsets().getTop())).append("/").append(n(r.getInsets().getRight())).append("/").append(n(r.getInsets().getBottom())).append("/").append(n(r.getInsets().getLeft()));
                        break;
                    }
            System.out.println(s);
        }
        Platform.exit();
    }
    public static void main(String[] args) { launch(args); }
}
