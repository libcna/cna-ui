import javafx.application.*;
import javafx.beans.property.SimpleStringProperty;
import javafx.collections.*;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.stage.*;
import java.util.*;

/** Button bars, menu bars, tool bars and tables of several sizes with the font DejaVu Sans 13: their sizes and those of their parts. */
public class BarsLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    static String all(Node owner, String selector) {
        StringBuilder b = new StringBuilder(selector + ":");
        for (Node p : owner.lookupAll(selector)) b.append(" ").append(n(p.getLayoutX())).append("+").append(n(p.getLayoutBounds().getWidth())).append("x").append(n(p.getLayoutBounds().getHeight()));
        return b.toString();
    }
    public void start(Stage stage) {
        VBox box = new VBox(); box.setFillWidth(false);
        box.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        List<Runnable> later = new ArrayList<>();
        for (String[] names : new String[][] {{}, {"OK"}, {"OK", "Cancel"}, {"OK", "Cancel", "A much longer button"}}) {
            ButtonBar bar = new ButtonBar(); for (String s : names) bar.getButtons().add(new Button(s)); box.getChildren().add(bar);
            later.add(() -> System.out.println("ButtonBar " + names.length + ": pref " + n(bar.prefWidth(-1)) + " x " + n(bar.prefHeight(-1)) + " min " + n(bar.minWidth(-1)) + " buttonMinWidth " + bar.getButtonMinWidth() + " " + all(bar, ".button")));
        }
        for (String[] names : new String[][] {{}, {"File"}, {"File", "Edit"}, {"File", "Edit", "Help"}, {"i"}}) {
            MenuBar bar = new MenuBar(); for (String s : names) bar.getMenus().add(new Menu(s)); box.getChildren().add(bar);
            later.add(() -> System.out.println("MenuBar " + String.join("|", names) + ": pref " + n(bar.prefWidth(-1)) + " x " + n(bar.prefHeight(-1)) + " min " + n(bar.minWidth(-1)) + " x " + n(bar.minHeight(-1)) + " padding " + bar.getPadding() + " " + all(bar, ".menu-button") + " " + all(bar, ".menu-button > .label")));
        }
        for (int count : new int[] {0, 1, 2, 3}) {
            ToolBar bar = new ToolBar(); for (int i = 0; i < count; ++i) bar.getItems().add(new Button("B" + i)); box.getChildren().add(bar);
            later.add(() -> System.out.println("ToolBar " + count + ": pref " + n(bar.prefWidth(-1)) + " x " + n(bar.prefHeight(-1)) + " min " + n(bar.minWidth(-1)) + " x " + n(bar.minHeight(-1)) + " padding " + bar.getPadding() + " " + all(bar, ".button")));
        }
        for (String[] heads : new String[][] {{}, {"A"}, {"First", "Second column"}, {"i", "A much longer heading than the others"}}) {
            TableView<String> table = new TableView<>(FXCollections.observableArrayList("a", "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"));
            for (String h : heads) { TableColumn<String, String> c = new TableColumn<>(h); c.setCellValueFactory(d -> new SimpleStringProperty(d.getValue())); table.getColumns().add(c); }
            table.setPrefSize(400, 120); box.getChildren().add(table);
            later.add(() -> { StringBuilder b = new StringBuilder("Table " + String.join("|", heads) + ": min " + n(table.minWidth(-1)) + " x " + n(table.minHeight(-1)));
                for (TableColumn<String, ?> c : table.getColumns()) b.append(" column ").append(n(c.getWidth())).append(" pref ").append(n(c.getPrefWidth())).append(" min ").append(n(c.getMinWidth()));
                b.append(" ").append(all(table, ".column-header")).append(" ").append(all(table, ".column-header > .label")).append(" ").append(all(table, ".table-row-cell")).append(" ").append(all(table, ".column-header-background"));
                Node label = table.lookup(".column-header > .label"); if (label instanceof Label l) b.append(" label padding ").append(l.getPadding()).append(" font ").append(l.getFont().getName()).append(" ").append(l.getFont().getSize());
                System.out.println(b); });
        }
        Slider ticks = new Slider(0, 100, 40); ticks.setShowTickMarks(true); ticks.setShowTickLabels(true); box.getChildren().add(ticks);
        Slider marks = new Slider(0, 100, 40); marks.setShowTickMarks(true); box.getChildren().add(marks);
        later.add(() -> { for (Slider s : new Slider[] {ticks, marks}) { Node axis = s.lookup(".axis"), track = s.lookup(".track"), thumb = s.lookup(".thumb");
            System.out.println("Slider labels " + s.isShowTickLabels() + ": pref " + n(s.prefWidth(-1)) + " x " + n(s.prefHeight(-1)) + " track at " + n(track.getLayoutX()) + "," + n(track.getLayoutY()) + " " + n(track.getLayoutBounds().getWidth()) + "x" + n(track.getLayoutBounds().getHeight())
                + " thumb at " + n(thumb.getLayoutX()) + "," + n(thumb.getLayoutY()) + " axis at " + n(axis.getLayoutX()) + "," + n(axis.getLayoutY()) + " " + n(axis.getLayoutBounds().getWidth()) + "x" + n(axis.getLayoutBounds().getHeight()) + " padding " + s.getPadding()); } });
        stage.setScene(new Scene(box, 900, 1500)); stage.show();
        box.applyCss(); box.layout();
        for (Runnable r : later) r.run();
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
