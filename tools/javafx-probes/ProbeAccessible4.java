import javafx.application.Application;
import javafx.application.Platform;
import javafx.beans.property.SimpleStringProperty;
import javafx.collections.FXCollections;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class ProbeAccessible4 extends Application {
    static final java.util.Set<AccessibleAttribute> COMMON = java.util.EnumSet.of(AccessibleAttribute.BOUNDS, AccessibleAttribute.CHILDREN, AccessibleAttribute.DISABLED, AccessibleAttribute.FOCUSED,
        AccessibleAttribute.PARENT, AccessibleAttribute.ROLE, AccessibleAttribute.SCENE, AccessibleAttribute.VISIBLE, AccessibleAttribute.HELP);
    static void all(String name, Node node, Object... parameters) {
        StringBuilder text = new StringBuilder(name + " (" + node.getAccessibleRole() + "):");
        for (AccessibleAttribute attribute : AccessibleAttribute.values()) {
            if (COMMON.contains(attribute))
                continue;
            Object value;
            try {
                value = node.queryAccessibleAttribute(attribute, parameters);
            } catch (Throwable t) {
                continue;
            }
            if (value != null) {
                String shown = value instanceof Node other ? other.getClass().getSimpleName() : "'" + value + "'";
                if (shown.length() > 40)
                    shown = shown.substring(0, 40) + "...";
                text.append(" " + attribute + "=" + shown);
            }
        }
        System.out.println(text);
    }
    @Override
    public void start(Stage stage) {
        TableView<String> table = new TableView<>(FXCollections.observableArrayList("a", "b", "c"));
        TableColumn<String, String> one = new TableColumn<>("one"), two = new TableColumn<>("two");
        one.setCellValueFactory(d -> new SimpleStringProperty(d.getValue()));
        two.setCellValueFactory(d -> new SimpleStringProperty(d.getValue() + "2"));
        table.getColumns().add(one);
        table.getColumns().add(two);
        table.getSelectionModel().select(1);
        TreeItem<String> root = new TreeItem<>("root");
        root.setExpanded(true);
        TreeItem<String> child = new TreeItem<>("child");
        child.getChildren().add(new TreeItem<>("leaf"));
        root.getChildren().add(child);
        TreeView<String> tree = new TreeView<>(root);
        tree.getSelectionModel().select(1);
        TabPane tabs = new TabPane(new Tab("one"), new Tab("two"));
        ListView<String> list = new ListView<>(FXCollections.observableArrayList("a", "b"));
        list.getSelectionModel().select(1);
        ComboBox<String> combo = new ComboBox<>(FXCollections.observableArrayList("a", "b"));
        combo.setValue("b");
        ChoiceBox<String> choice = new ChoiceBox<>(FXCollections.observableArrayList("a", "b"));
        choice.setValue("a");
        ScrollPane scroll = new ScrollPane(new Label("content"));
        ToolBar bar = new ToolBar(new Button("b"));
        Pagination pagination = new Pagination(5, 2);
        DatePicker date = new DatePicker(java.time.LocalDate.of(2024, 2, 29));
        ColorPicker color = new ColorPicker();
        MenuBar menus = new MenuBar(new Menu("File"));
        Separator separator = new Separator();
        stage.setScene(new Scene(new VBox(table, tree, tabs, list, combo, choice, scroll, bar, pagination, date, color, menus, separator), 500, 1400));
        stage.show();
        Platform.runLater(() -> {
            all("TableView", table);
            all("TreeView", tree);
            all("ListView", list);
            all("ScrollPane", scroll);
            all("ToolBar", bar);
            all("Pagination", pagination);
            all("DatePicker", date);
            all("ColorPicker", color);
            all("MenuBar", menus);
            all("Separator", separator);
            for (String selector : new String[] {".table-row-cell", ".table-cell", ".tree-cell", ".list-cell", ".tab", ".column-header"}) {
                int i = 0;
                for (Node node : stage.getScene().getRoot().lookupAll(selector)) {
                    if (i++ == 1) {
                        all(selector + " [1]", node);
                        break;
                    }
                }
            }
            System.out.println("table ROW_AT_INDEX 1: " + table.queryAccessibleAttribute(AccessibleAttribute.ROW_AT_INDEX, 1) + "; CELL_AT_ROW_COLUMN 1,1: " + table.queryAccessibleAttribute(AccessibleAttribute.CELL_AT_ROW_COLUMN, 1, 1));
            combo.executeAccessibleAction(AccessibleAction.EXPAND);
            System.out.print("combo EXPAND: " + combo.isShowing());
            combo.executeAccessibleAction(AccessibleAction.COLLAPSE);
            System.out.println(", COLLAPSE: " + combo.isShowing());
            Platform.exit();
        });
    }
    public static void main(String[] args) { launch(args); }
}
