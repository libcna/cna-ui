import javafx.application.*;
import javafx.beans.property.SimpleStringProperty;
import javafx.collections.FXCollections;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.stage.*;
import java.util.*;

/** The table of ProbeSizes2 (two columns, items "a" and "b"): its column widths alone, in a box, and measured before it is shown. */
public class TwoColumnLab extends Application {
    static String n4(double v) { return String.format(Locale.US, "%.4f", v); }
    static TableView<String> make() {
        TableView<String> table = new TableView<>(FXCollections.observableArrayList("a", "b"));
        TableColumn<String, String> first = new TableColumn<>("First"), second = new TableColumn<>("Second column");
        first.setCellValueFactory(d -> new SimpleStringProperty(d.getValue()));
        second.setCellValueFactory(d -> new SimpleStringProperty(d.getValue() + d.getValue()));
        table.getColumns().add(first);
        table.getColumns().add(second);
        return table;
    }
    static void print(String what, TableView<String> t) {
        System.out.println(what + ": columns " + n4(t.getColumns().get(0).getWidth()) + " " + n4(t.getColumns().get(1).getWidth()) + " table " + n4(t.getWidth()) + " x " + n4(t.getHeight()));
    }
    public void start(Stage stage) {
        TableView<String> alone = make();
        TableView<String> measured = make();
        TableView<String> boxed = make();
        // as ProbeSizes does: measured in a scene before the stage shows, then shown in a box with others
        Group group = new Group(measured);
        new Scene(group);
        measured.applyCss();
        System.out.println("measured before showing: pref " + n4(measured.prefWidth(-1)) + " x " + n4(measured.prefHeight(-1)));
        print("measured before showing", measured);
        VBox box = new VBox(new Button("before"), boxed, new Label("after"));
        HBox root = new HBox(alone, box);
        group.getChildren().clear();
        box.getChildren().add(measured);
        stage.setScene(new Scene(root, 900, 900));
        stage.show();
        root.applyCss();
        root.layout();
        print("alone", alone);
        print("in a box", boxed);
        print("measured first, then shown", measured);
        for (String style : new String[] {"-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;", "-fx-font-family: 'DejaVu Sans'; -fx-font-size: 20px;", "-fx-font-family: 'DejaVu Serif';"}) {
            TableView<String> styled = make();
            styled.setStyle(style);
            box.getChildren().add(styled);
            root.applyCss();
            root.layout();
            print(style, styled);
            for (String text : new String[] {"First", "Second column"})
                for (String family : new String[] {"DejaVu Sans", "DejaVu Serif", "System"}) {
                    javafx.scene.text.Text t = new javafx.scene.text.Text(text);
                    t.setFont(javafx.scene.text.Font.font(family));
                    System.out.println("  '" + text + "' in Font.font(\"" + family + "\") " + t.getFont().getSize() + ": " + n4(t.getLayoutBounds().getWidth()));
                }
        }
        for (Node h : boxed.lookupAll(".column-header"))
            if (h instanceof Region r) System.out.println("  header ." + String.join(".", r.getStyleClass()) + " x " + n4(r.getLayoutX()) + " w " + n4(r.getWidth()));
        for (Node c : boxed.lookupAll(".table-cell"))
            if (c instanceof IndexedCell<?> ic && ic.getIndex() == 0 && c instanceof Region r) System.out.println("  cell of row 0 x " + n4(r.getLayoutX()) + " w " + n4(r.getWidth()));
        Region filler = (Region) boxed.lookup(".filler");
        System.out.println("  filler x " + n4(filler.getLayoutX()) + " w " + n4(filler.getWidth()));
        TableView<String> late = make();
        late.getItems().clear();
        box.getChildren().add(late);
        root.applyCss();
        root.layout();
        print("empty when shown", late);
        late.getItems().addAll("a", "b");
        root.applyCss();
        root.layout();
        print("items added later", late);
        TableView<String> again = make();
        box.getChildren().add(again);
        root.applyCss();
        root.layout();
        again.getColumns().get(0).setPrefWidth(80);
        again.getItems().add("a rather long item text");
        root.applyCss();
        root.layout();
        print("fitted, then a long item", again);
        TableColumn<String, String> third = new TableColumn<>("Third, added later");
        third.setCellValueFactory(d -> new javafx.beans.property.SimpleStringProperty(d.getValue()));
        again.getColumns().add(third);
        root.applyCss();
        root.layout();
        System.out.println("a column added later: " + n4(third.getWidth()));
        Platform.exit();
    }
    public static void main(String[] args) { launch(args); }
}
