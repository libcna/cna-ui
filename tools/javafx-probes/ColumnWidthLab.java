import javafx.application.*;
import javafx.collections.FXCollections;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.stage.*;
import java.util.*;

/** How wide the columns of a table are after the first layout: by their heading, their cells, an own width. */
public class ColumnWidthLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    static String n4(double v) { return String.format(Locale.US, "%.4f", v); }
    static List<String> concat(String first, List<String> rest) { List<String> all = new ArrayList<>(); all.add(first); all.addAll(rest); return all; }
    record Case(String name, String heading, List<String> items, double prefWidth) {}
    public void start(Stage stage) {
        List<Case> cases = List.of(
            new Case("short heading, no items", "First", List.of(), -1),
            new Case("short heading, short items", "First", List.of("a", "bb"), -1),
            new Case("short heading, long item", "First", List.of("a rather long item text"), -1),
            new Case("long heading, no items", "A longer heading", List.of(), -1),
            new Case("long heading, short items", "A longer heading", List.of("x"), -1),
            new Case("very long heading", "A heading that is longer than eighty", List.of("x"), -1),
            new Case("empty heading, items", "", List.of("item"), -1),
            new Case("own width 120", "First", List.of("a rather long item text"), 120),
            new Case("own width 80", "First", List.of("a rather long item text"), 80));
        VBox box = new VBox();
        Map<String, TableView<String>> tables = new LinkedHashMap<>();
        for (Case c : cases) {
            TableView<String> table = new TableView<>(FXCollections.observableArrayList(c.items()));
            TableColumn<String, String> column = new TableColumn<>(c.heading());
            column.setCellValueFactory(d -> new javafx.beans.property.SimpleStringProperty(d.getValue()));
            if (c.prefWidth() > 0) column.setPrefWidth(c.prefWidth());
            table.getColumns().add(column);
            table.setPrefSize(400, 150);
            tables.put(c.name(), table);
            box.getChildren().add(table);
        }
        for (String font : new String[] {"default"}) {
            stage.setScene(new Scene(new ScrollPane(box), 500, 900));
            stage.show();
            box.applyCss();
            box.layout();
            Platform.runLater(() -> Platform.runLater(() -> {}));
            for (var e : tables.entrySet()) {
                TableView<String> t = e.getValue();
                t.applyCss();
                t.layout();
                TableColumn<String, ?> column = t.getColumns().get(0);
                StringBuilder s = new StringBuilder("font " + font + " " + e.getKey() + ": column width " + n(column.getWidth()) + " pref " + n(column.getPrefWidth()));
                Node header = t.lookup(".column-header.table-column");
                if (header instanceof Region r) s.append(" | header ").append(n(r.getWidth())).append(" pref ").append(n(r.prefWidth(-1))).append(" padding ").append(r.getPadding());
                Node label = header == null ? null : ((Parent) header).lookup(".label");
                if (label instanceof Region r) s.append(" | label ").append(n(r.getWidth())).append(" pref ").append(n(r.prefWidth(-1))).append(" padding ").append(r.getPadding());
                for (Node cell : t.lookupAll(".table-cell"))
                    if (cell instanceof IndexedCell<?> ic && !ic.isEmpty() && cell instanceof Region r) {
                        s.append(" | cell ").append(n(r.getWidth())).append(" pref ").append(n(r.prefWidth(-1))).append(" padding ").append(r.getPadding());
                        break;
                    }
                System.out.println(s);
            }
        }
        Label probe = new Label();
        System.out.println("default font " + javafx.scene.text.Font.getDefault());
        for (Case c : cases) {
            TableView<String> t = tables.get(c.name());
            Node header = t.lookup(".column-header.table-column");
            Label label = header == null ? null : (Label) ((Parent) header).lookup(".label");
            StringBuilder s = new StringBuilder("texts of " + c.name() + ":");
            for (String text : concat(c.heading(), c.items())) {
                javafx.scene.text.Text plain = new javafx.scene.text.Text(text);
                javafx.scene.text.Text bold = new javafx.scene.text.Text(text);
                if (label != null) bold.setFont(label.getFont());
                s.append(" '").append(text).append("' regular ").append(n4(plain.getLayoutBounds().getWidth())).append(" header font ").append(n4(bold.getLayoutBounds().getWidth()));
            }
            if (label != null) s.append(" | label font ").append(label.getFont());
            System.out.println(s);
        }
        Platform.exit();
    }
    public static void main(String[] args) { launch(args); }
}
