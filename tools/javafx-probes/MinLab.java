import javafx.application.*;
import javafx.beans.property.SimpleStringProperty;
import javafx.collections.*;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.scene.shape.Rectangle;
import javafx.stage.*;
import java.util.*;

/** The least sizes of some controls with several fonts and contents. */
public class MinLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    static String m(Region r) { return "min " + n(r.minWidth(-1)) + " x " + n(r.minHeight(-1)) + " pref " + n(r.prefWidth(-1)) + " x " + n(r.prefHeight(-1)); }
    public void start(Stage stage) {
        VBox root = new VBox(); root.setFillWidth(false);
        List<Runnable> later = new ArrayList<>();
        for (int size : new int[] {9, 13, 20}) {
            VBox box = new VBox(); box.setFillWidth(false);
            box.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: " + size + "px;");
            root.getChildren().add(box);
            ScrollPane empty = new ScrollPane(), small = new ScrollPane(new Rectangle(10, 10)), large = new ScrollPane(new Rectangle(500, 500));
            ScrollPane always = new ScrollPane(new Rectangle(10, 10)); always.setHbarPolicy(ScrollPane.ScrollBarPolicy.ALWAYS); always.setVbarPolicy(ScrollPane.ScrollBarPolicy.ALWAYS);
            ScrollPane never = new ScrollPane(new Rectangle(10, 10)); never.setHbarPolicy(ScrollPane.ScrollBarPolicy.NEVER); never.setVbarPolicy(ScrollPane.ScrollBarPolicy.NEVER);
            Spinner<Integer> spinner = new Spinner<>(0, 10, 5);
            Pagination one = new Pagination(1), five = new Pagination(5), many = new Pagination(50);
            MenuBar bar = new MenuBar(new Menu("File"), new Menu("Edit"), new Menu("Help"));
            MenuBar single = new MenuBar(new Menu("File"));
            ColorPicker color = new ColorPicker();
            ChoiceBox<String> choice = new ChoiceBox<>(FXCollections.observableArrayList("One", "Two", "Three")); choice.setValue("One");
            TableView<String> table = new TableView<>(), filled = new TableView<>(FXCollections.observableArrayList("a"));
            TableColumn<String, String> c = new TableColumn<>("First"); c.setCellValueFactory(d -> new SimpleStringProperty(d.getValue())); filled.getColumns().add(c);
            TreeTableView<String> treeTable = new TreeTableView<>();
            SplitPane split = new SplitPane(new Label("a"), new Label("b"));
            TabPane tabs = new TabPane(new Tab("Tab", new Label("content")));
            TitledPane titled = new TitledPane("Title", new Label("content"));
            box.getChildren().addAll(empty, small, large, always, never, spinner, one, five, many, bar, single, color, choice, table, filled, treeTable, split, tabs, titled);
            later.add(() -> {
                System.out.println("font " + size + " ScrollPane: empty " + m(empty) + " | small " + m(small) + " | large " + m(large) + " | always " + m(always) + " | never " + m(never));
                System.out.println("font " + size + " Spinner " + m(spinner) + " | Pagination 1 " + m(one) + " | 5 " + m(five) + " | 50 " + m(many));
                System.out.println("font " + size + " MenuBar three " + m(bar) + " | one " + m(single) + " | ColorPicker " + m(color) + " | ChoiceBox " + m(choice));
                System.out.println("font " + size + " TableView empty " + m(table) + " | filled " + m(filled) + " | TreeTableView " + m(treeTable) + " | SplitPane " + m(split) + " | TabPane " + m(tabs) + " | TitledPane " + m(titled));
            });
        }
        stage.setScene(new Scene(root, 900, 3000)); stage.show();
        root.applyCss(); root.layout();
        for (Runnable r : later) r.run();
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
