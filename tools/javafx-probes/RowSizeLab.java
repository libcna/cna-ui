import javafx.application.*;
import javafx.beans.property.SimpleStringProperty;
import javafx.collections.FXCollections;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.stage.*;
import java.util.*;

/** How high the rows of a table are with -fx-cell-size of their rows set, against the height of their cells. */
public class RowSizeLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    public void start(Stage stage) {
        VBox box = new VBox();
        String css = "";
        Map<String, TableView<String>> all = new LinkedHashMap<>();
        for (String size : new String[] {"none", "18", "30", "2em"})
            for (String font : new String[] {"9", "13", "20"}) {
                TableView<String> table = new TableView<>(FXCollections.observableArrayList("a", "b"));
                TableColumn<String, String> c = new TableColumn<>("C");
                c.setCellValueFactory(d -> new SimpleStringProperty(d.getValue()));
                table.getColumns().add(c);
                String id = "t" + all.size();
                table.setId(id);
                table.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: " + font + "px;");
                if (!size.equals("none")) css += "#" + id + " .table-row-cell { -fx-cell-size: " + size + "; }\n";
                table.setPrefSize(200, 100);
                all.put("cell-size " + size + " font " + font, table);
                box.getChildren().add(table);
            }
        Scene scene = new Scene(new ScrollPane(box), 400, 900);
        scene.getStylesheets().add("data:text/css;base64," + Base64.getEncoder().encodeToString(css.getBytes()));
        stage.setScene(scene);
        stage.show();
        box.applyCss();
        box.layout();
        for (var e : all.entrySet()) {
            e.getValue().layout();
            Region row = null, cell = null;
            for (Node node : e.getValue().lookupAll(".table-row-cell"))
                if (node instanceof IndexedCell<?> ic && ic.getIndex() == 0) { row = (Region) node; break; }
            for (Node node : e.getValue().lookupAll(".table-cell"))
                if (node instanceof IndexedCell<?> ic && ic.getIndex() == 0 && !ic.isEmpty()) { cell = (Region) node; break; }
            System.out.println(e.getKey() + ": row " + n(row.getHeight()) + " pref " + n(row.prefHeight(-1)) + " | cell " + n(cell.getHeight()) + " pref " + n(cell.prefHeight(-1)));
        }
        Platform.exit();
    }
    public static void main(String[] args) { launch(args); }
}
