import javafx.application.Application;
import javafx.application.Platform;
import javafx.collections.FXCollections;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.HBox;
import javafx.stage.Stage;

public class ProbeRowFocus extends Application {
    static void rows(String name, Control view, String selector) {
        StringBuilder text = new StringBuilder(name + " focused=" + view.isFocused() + ":");
        int i = 0;
        for (Node node : view.lookupAll(selector)) {
            if (i++ > 1)
                break;
            text.append(" [" + ((IndexedCell<?>) node).getIndex() + " focused=" + node.isFocused() + " " + node.getPseudoClassStates() + "]");
        }
        System.out.println(text);
    }
    @Override
    public void start(Stage stage) {
        ListView<String> list = new ListView<>(FXCollections.observableArrayList("a", "b", "c"));
        TableView<String> table = new TableView<>(FXCollections.observableArrayList("a", "b", "c"));
        table.getColumns().add(new TableColumn<String, String>("x"));
        TreeItem<String> root = new TreeItem<>("root");
        root.setExpanded(true);
        root.getChildren().add(new TreeItem<>("a"));
        TreeView<String> tree = new TreeView<>(root);
        TreeItem<String> root2 = new TreeItem<>("root");
        root2.setExpanded(true);
        root2.getChildren().add(new TreeItem<>("a"));
        TreeTableView<String> treeTable = new TreeTableView<>(root2);
        treeTable.getColumns().add(new TreeTableColumn<String, String>("x"));
        Button button = new Button("b");
        stage.setScene(new Scene(new HBox(button, list, table, tree, treeTable), 900, 200));
        stage.show();
        Platform.runLater(() -> {
            System.out.println("stage focused " + stage.isFocused() + ", owner " + stage.getScene().getFocusOwner());
            rows("list unfocused", list, ".list-cell");
            list.requestFocus();
            rows("list", list, ".list-cell");
            table.requestFocus();
            rows("table", table, ".table-row-cell");
            tree.requestFocus();
            rows("tree", tree, ".tree-cell");
            treeTable.requestFocus();
            rows("treeTable", treeTable, ".tree-table-row-cell");
            treeTable.getSelectionModel().select(1);
            rows("treeTable selected 1", treeTable, ".tree-table-row-cell");
            list.requestFocus();
            list.getSelectionModel().select(1);
            rows("list selected 1", list, ".list-cell");
            Platform.exit();
        });
    }
    public static void main(String[] args) { launch(args); }
}
