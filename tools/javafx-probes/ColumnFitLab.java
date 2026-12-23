import javafx.application.*;
import javafx.collections.FXCollections;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.scene.text.*;
import javafx.stage.*;
import java.util.*;

/**
 * Where the width of a column fitted to its content comes from: the same heading and items under other paddings of
 * cells, headers and labels, other fonts and a graphic in the heading. Each table is new, so each is fitted once.
 */
public class ColumnFitLab extends Application {
    static String n4(double v) { return String.format(Locale.US, "%.4f", v); }
    record Variant(String id, String css) {}
    public void start(Stage stage) {
        List<Variant> variants = List.of(
            new Variant("plain", ""),
            new Variant("cell0", "#cell0 .table-cell { -fx-padding: 0; }"),
            new Variant("cell10", "#cell10 .table-cell { -fx-padding: 0 10 0 10; }"),
            new Variant("header0", "#header0 .column-header { -fx-padding: 0; }"),
            new Variant("header10", "#header10 .column-header { -fx-padding: 0 10 0 10; }"),
            new Variant("label10", "#label10 .column-header .label { -fx-padding: 0 10 0 10; }"),
            new Variant("font20", "#font20 { -fx-font-size: 20px; }"),
            new Variant("font9", "#font9 { -fx-font-size: 9px; }"),
            new Variant("labelfont20", "#labelfont20 .column-header .label { -fx-font-size: 20px; }"),
            new Variant("cellfont20", "#cellfont20 .table-cell { -fx-font-size: 20px; }"),
            new Variant("graphic", ""),
            new Variant("graphiconly", ""),
            new Variant("rows", ""));
        String[][] contents = {{"A longer heading", "x"}, {"", "a rather long item text"}, {"Mid", "middle"}};
        StringBuilder css = new StringBuilder();
        variants.forEach(v -> css.append(v.css()).append('\n'));
        VBox box = new VBox();
        List<Object[]> made = new ArrayList<>();
        for (Variant v : variants)
            for (String[] content : contents) {
                TableView<String> table = new TableView<>(FXCollections.observableArrayList(content[1]));
                table.setId(v.id());
                TableColumn<String, String> column = new TableColumn<>(content[0]);
                column.setCellValueFactory(d -> new javafx.beans.property.SimpleStringProperty(d.getValue()));
                if (v.id().startsWith("graphic")) {
                    final boolean text = v.id().equals("graphic");
                    column.setCellFactory(c -> new TableCell<>() {
                        @Override protected void updateItem(String item, boolean empty) {
                            super.updateItem(item, empty);
                            setText(empty || !text ? null : item);
                            setGraphic(empty ? null : new javafx.scene.shape.Rectangle(30, 10));
                        }
                    });
                }
                if (v.id().equals("rows")) {
                    // the widest item in row 40 and in row 3
                    List<String> items = new ArrayList<>();
                    for (int i = 0; i < 45; i++) items.add(i == 40 ? content[1] + " and much longer still at the end" : i == 3 ? content[1] : "s");
                    table.getItems().setAll(items);
                }
                table.getColumns().add(column);
                table.setPrefSize(400, 80);
                box.getChildren().add(table);
                made.add(new Object[] {v, content, table});
            }
        Scene scene = new Scene(new ScrollPane(box), 500, 900);
        scene.getStylesheets().add("data:text/css;base64," + Base64.getEncoder().encodeToString(css.toString().getBytes()));
        stage.setScene(scene);
        stage.show();
        box.applyCss();
        box.layout();
        for (Object[] m : made) {
            Variant v = (Variant) m[0];
            String[] content = (String[]) m[1];
            @SuppressWarnings("unchecked") TableView<String> t = (TableView<String>) m[2];
            t.applyCss();
            t.layout();
            Region header = (Region) t.lookup(".column-header.table-column");
            Label label = (Label) header.lookup(".label");
            IndexedCell<?> cell = null;
            for (Node c : t.lookupAll(".table-cell"))
                if (c instanceof IndexedCell<?> ic && !ic.isEmpty()) { cell = ic; break; }
            Text headingText = new Text(content[0]);
            headingText.setFont(label.getFont());
            Text headingRegular = new Text(content[0]);
            headingRegular.setFont(Font.font(label.getFont().getFamily(), label.getFont().getSize()));
            Text itemText = new Text(content[1]);
            itemText.setFont(((Labeled) cell).getFont());
            System.out.println(v.id() + " '" + content[0] + "' / '" + content[1] + "': column " + n4(t.getColumns().get(0).getWidth())
                + " | heading in label font " + n4(headingText.getLayoutBounds().getWidth()) + ", regular " + n4(headingRegular.getLayoutBounds().getWidth())
                + " label font " + label.getFont().getStyle() + " " + label.getFont().getSize()
                + " | header padding " + header.getPadding().getLeft() + "," + header.getPadding().getRight() + " label padding " + label.getPadding().getLeft() + "," + label.getPadding().getRight()
                + " | item " + n4(itemText.getLayoutBounds().getWidth()) + " cell padding " + ((Region) cell).getPadding().getLeft() + "," + ((Region) cell).getPadding().getRight()
                + " cell font " + ((Labeled) cell).getFont().getSize());
        }
        Platform.exit();
    }
    public static void main(String[] args) { launch(args); }
}
