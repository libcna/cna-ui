import java.util.*;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.beans.property.SimpleStringProperty;
import javafx.collections.FXCollections;
import javafx.scene.Node;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class StructureLab extends Application {
    static void collect(Node node, String path, Set<String> out, int depth) {
        if (depth > 0) {
            List<String> classes = new ArrayList<>(node.getStyleClass());
            String own = classes.isEmpty() ? "(" + node.getClass().getSimpleName() + ")" : String.join(".", classes);
            path = path.isEmpty() ? own : path + " > " + own;
            out.add(path);
        }
        if (node instanceof Parent parent)
            for (Node child : parent.getChildrenUnmodifiable())
                collect(child, path, out, depth + 1);
    }
    @Override
    public void start(Stage stage) {
        Map<String, Control> controls = new LinkedHashMap<>();
        controls.put("Button", new Button("b"));
        controls.put("CheckBox", new CheckBox("c"));
        controls.put("RadioButton", new RadioButton("r"));
        controls.put("ToggleButton", new ToggleButton("t"));
        controls.put("Hyperlink", new Hyperlink("h"));
        controls.put("Label", new Label("l"));
        controls.put("TextField", new TextField("t"));
        controls.put("PasswordField", new PasswordField());
        controls.put("TextArea", new TextArea("a"));
        ComboBox<String> combo = new ComboBox<>(FXCollections.observableArrayList("a", "b")); combo.setValue("a");
        controls.put("ComboBox", combo);
        ComboBox<String> editable = new ComboBox<>(FXCollections.observableArrayList("a", "b")); editable.setEditable(true);
        controls.put("ComboBox editable", editable);
        ChoiceBox<String> choice = new ChoiceBox<>(FXCollections.observableArrayList("a", "b")); choice.setValue("a");
        controls.put("ChoiceBox", choice);
        controls.put("Spinner", new Spinner<Integer>(0, 5, 1));
        controls.put("DatePicker", new DatePicker());
        controls.put("ColorPicker", new ColorPicker());
        controls.put("Slider", new Slider());
        Slider ticks = new Slider(); ticks.setShowTickMarks(true); ticks.setShowTickLabels(true);
        controls.put("Slider with ticks", ticks);
        controls.put("ProgressBar", new ProgressBar(0.5));
        controls.put("ProgressIndicator", new ProgressIndicator(0.5));
        controls.put("ProgressIndicator indeterminate", new ProgressIndicator());
        controls.put("ScrollBar", new ScrollBar());
        ScrollPane scroll = new ScrollPane(new Label("content")); scroll.setPrefSize(50, 30);
        controls.put("ScrollPane", scroll);
        ListView<String> list = new ListView<>(FXCollections.observableArrayList("a", "b")); list.setPrefHeight(80);
        controls.put("ListView", list);
        TableView<String> table = new TableView<>(FXCollections.observableArrayList("a", "b"));
        TableColumn<String, String> column = new TableColumn<>("x"); column.setCellValueFactory(d -> new SimpleStringProperty(d.getValue()));
        table.getColumns().add(column); table.setPrefHeight(100);
        controls.put("TableView", table);
        TreeItem<String> root = new TreeItem<>("root"); root.setExpanded(true); root.getChildren().add(new TreeItem<>("a"));
        TreeView<String> tree = new TreeView<>(root); tree.setPrefHeight(80);
        controls.put("TreeView", tree);
        TreeItem<String> root2 = new TreeItem<>("root"); root2.setExpanded(true); root2.getChildren().add(new TreeItem<>("a"));
        TreeTableView<String> treeTable = new TreeTableView<>(root2);
        TreeTableColumn<String, String> c2 = new TreeTableColumn<>("x"); c2.setCellValueFactory(d -> new SimpleStringProperty(d.getValue().getValue()));
        treeTable.getColumns().add(c2); treeTable.setPrefHeight(100);
        controls.put("TreeTableView", treeTable);
        controls.put("TabPane", new TabPane(new Tab("one", new Label("1")), new Tab("two", new Label("2"))));
        controls.put("TitledPane", new TitledPane("t", new Label("in")));
        controls.put("Accordion", new Accordion(new TitledPane("t", new Label("in"))));
        controls.put("SplitPane", new SplitPane(new Label("a"), new Label("b")));
        controls.put("ToolBar", new ToolBar(new Button("b"), new Separator()));
        controls.put("MenuBar", new MenuBar(new Menu("File", null, new MenuItem("New"))));
        controls.put("MenuButton", new MenuButton("m", null, new MenuItem("i")));
        controls.put("SplitMenuButton", new SplitMenuButton(new MenuItem("i")));
        controls.put("Separator", new Separator());
        controls.put("Pagination", new Pagination(3));
        ButtonBar bar = new ButtonBar(); bar.getButtons().add(new Button("ok"));
        controls.put("ButtonBar", bar);
        VBox box = new VBox();
        box.getChildren().addAll(controls.values());
        stage.setScene(new Scene(new ScrollPane(box), 400, 600));
        stage.show();
        Platform.runLater(() -> Platform.runLater(() -> {
            for (Map.Entry<String, Control> entry : controls.entrySet()) {
                Set<String> paths = new TreeSet<>();
                collect(entry.getValue(), "", paths, 0);
                System.out.println("## " + entry.getKey() + " [" + String.join(".", entry.getValue().getStyleClass()) + "]");
                for (String path : paths) System.out.println("  " + path);
            }
            Platform.exit();
        }));
    }
    public static void main(String[] args) { launch(args); }
}
