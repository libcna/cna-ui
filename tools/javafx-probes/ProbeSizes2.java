import javafx.application.*;
import javafx.beans.property.SimpleStringProperty;
import javafx.collections.*;
import javafx.geometry.Orientation;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.scene.shape.Rectangle;
import javafx.stage.*;
import java.util.*;

/** Sizes of controls that hold something, with the font DejaVu Sans 13: preferred sizes, and the sizes of their parts after layout. */
public class ProbeSizes2 extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    static String part(Node owner, String selector) {
        Node p = owner.lookup(selector);
        return p == null ? selector + " none" : selector + " " + n(p.getLayoutBounds().getWidth()) + "x" + n(p.getLayoutBounds().getHeight());
    }
    public void start(Stage stage) {
        LinkedHashMap<String, Control> c = new LinkedHashMap<>();
        LinkedHashMap<String, String[]> parts = new LinkedHashMap<>();
        Button graphic = new Button("Save", new Rectangle(16, 16)); c.put("Button with a graphic", graphic);
        Button onlyGraphic = new Button(null, new Rectangle(16, 16)); c.put("Button of a graphic", onlyGraphic);
        Button top = new Button("Save", new Rectangle(16, 16)); top.setContentDisplay(ContentDisplay.TOP); c.put("Button graphic on top", top);
        Label wrapped = new Label("A text of several words that is wrapped"); wrapped.setWrapText(true); wrapped.setPrefWidth(100); c.put("Label wrapped at 100", wrapped);
        Label two = new Label("two\nlines"); c.put("Label of two lines", two);
        CheckBox noText = new CheckBox(); c.put("CheckBox without a text", noText);
        ToggleButton selected = new ToggleButton("On"); selected.setSelected(true); c.put("ToggleButton selected", selected);
        ListView<String> list = new ListView<>(FXCollections.observableArrayList("One", "Two", "Three")); c.put("ListView of three", list); parts.put("ListView of three", new String[] {".list-cell", ".virtual-flow"});
        ListView<String> across = new ListView<>(FXCollections.observableArrayList("One", "Two", "Three")); across.setOrientation(Orientation.HORIZONTAL); c.put("ListView across", across); parts.put("ListView across", new String[] {".list-cell"});
        TreeItem<String> root = new TreeItem<>("Root"); root.getChildren().add(new TreeItem<>("Child")); root.setExpanded(true);
        TreeView<String> tree = new TreeView<>(root); c.put("TreeView of two", tree); parts.put("TreeView of two", new String[] {".tree-cell", ".tree-disclosure-node", ".tree-disclosure-node > .arrow"});
        TableView<String> table = new TableView<>(FXCollections.observableArrayList("a", "b"));
        TableColumn<String, String> first = new TableColumn<>("First"), second = new TableColumn<>("Second column");
        first.setCellValueFactory(d -> new SimpleStringProperty(d.getValue())); second.setCellValueFactory(d -> new SimpleStringProperty(d.getValue() + d.getValue()));
        table.getColumns().add(first); table.getColumns().add(second); c.put("TableView of two columns", table);
        parts.put("TableView of two columns", new String[] {".column-header-background", ".column-header", ".column-header .label", ".table-row-cell", ".table-cell", ".filler"});
        TitledPane pane = new TitledPane("Title", new VBox(new Label("one"), new Label("two"))); c.put("TitledPane with a box", pane); parts.put("TitledPane with a box", new String[] {".title", ".content"});
        TitledPane closed = new TitledPane("Title", new Label("content")); closed.setExpanded(false); closed.setAnimated(false); c.put("TitledPane collapsed", closed);
        TabPane tabs = new TabPane(new Tab("First", new Label("content")), new Tab("Second", new Label("more content")));
        tabs.setTabClosingPolicy(TabPane.TabClosingPolicy.UNAVAILABLE); c.put("TabPane of two", tabs); parts.put("TabPane of two", new String[] {".tab-header-area", ".tab", ".tab-label"});
        ToolBar bar = new ToolBar(new Button("New"), new Separator(Orientation.VERTICAL), new Button("Open"), new TextField()); c.put("ToolBar of four", bar); parts.put("ToolBar of four", new String[] {".separator", ".button"});
        MenuBar menus = new MenuBar(new Menu("File"), new Menu("Edit"), new Menu("Help")); c.put("MenuBar of three", menus); parts.put("MenuBar of three", new String[] {".menu-button", ".container"});
        ButtonBar buttons = new ButtonBar(); buttons.getButtons().addAll(new Button("OK"), new Button("Cancel")); c.put("ButtonBar of two", buttons); parts.put("ButtonBar of two", new String[] {".button"});
        SplitPane split = new SplitPane(new Label("left"), new Label("right")); c.put("SplitPane of two labels", split); parts.put("SplitPane of two labels", new String[] {".split-pane-divider"});
        ScrollPane scroll = new ScrollPane(new Rectangle(300, 200)); scroll.setPrefSize(100, 80); c.put("ScrollPane 100x80 of 300x200", scroll); parts.put("ScrollPane 100x80 of 300x200", new String[] {".viewport", ".scroll-bar:vertical", ".scroll-bar:horizontal", ".corner"});
        Slider ticks = new Slider(0, 100, 40); ticks.setShowTickMarks(true); ticks.setShowTickLabels(true); c.put("Slider with ticks", ticks); parts.put("Slider with ticks", new String[] {".thumb", ".track", ".axis"});
        Spinner<Integer> spinner = new Spinner<>(0, 100, 5); spinner.setEditable(true); c.put("Spinner editable", spinner);
        Accordion accordion = new Accordion(new TitledPane("One", new Label("a")), new TitledPane("Two", new Label("b"))); c.put("Accordion of two", accordion);
        Separator line = new Separator(); c.put("Separator", line); parts.put("Separator", new String[] {".line"});
        Separator upright = new Separator(Orientation.VERTICAL); c.put("Separator vertical", upright);
        TextArea area = new TextArea("one\ntwo"); area.setPrefRowCount(3); area.setPrefColumnCount(10); c.put("TextArea 3 rows 10 columns", area); parts.put("TextArea 3 rows 10 columns", new String[] {".content", ".viewport"});
        ProgressBar prog = new ProgressBar(0.3); c.put("ProgressBar 30%", prog); parts.put("ProgressBar 30%", new String[] {".track", ".bar"});
        Pagination pages = new Pagination(3); pages.setPageFactory(i -> new Label("Page " + i)); c.put("Pagination of three with pages", pages);
        Hyperlink link = new Hyperlink("A link"); c.put("Hyperlink", link);
        VBox box = new VBox(); box.setFillWidth(false);
        box.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        box.getChildren().addAll(c.values());
        stage.setScene(new Scene(box, 900, 4000)); stage.show();
        box.applyCss(); box.layout();
        for (Map.Entry<String, Control> x : c.entrySet()) {
            Control k = x.getValue();
            StringBuilder b = new StringBuilder(String.format(Locale.US, "%-32s pref %7.2f x %7.2f  min %7.2f x %7.2f  size %7.2f x %7.2f", x.getKey(), k.prefWidth(-1), k.prefHeight(-1), k.minWidth(-1), k.minHeight(-1), k.getWidth(), k.getHeight()));
            String[] wanted = parts.get(x.getKey());
            if (wanted != null) for (String s : wanted) b.append(" | ").append(part(k, s));
            System.out.println(b);
        }
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
