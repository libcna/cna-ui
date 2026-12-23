import javafx.application.Application;
import javafx.application.Platform;
import javafx.collections.FXCollections;
import javafx.event.Event;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.input.*;
import javafx.scene.layout.HBox;
import javafx.stage.Stage;

public class ProbeFirstFocus extends Application {
    static void down(Control c) { Event.fireEvent(c, new KeyEvent(KeyEvent.KEY_PRESSED, "", "", KeyCode.DOWN, false, false, false, false)); }
    @Override
    public void start(Stage stage) {
        ListView<String> list = new ListView<>(FXCollections.observableArrayList("a", "b", "c"));
        TableView<String> table = new TableView<>(FXCollections.observableArrayList("a", "b", "c"));
        table.getColumns().add(new TableColumn<String, String>("x"));
        TreeItem<String> root = new TreeItem<>("root");
        root.setExpanded(true);
        root.getChildren().add(new TreeItem<>("a"));
        root.getChildren().add(new TreeItem<>("b"));
        TreeView<String> tree = new TreeView<>(root);
        TreeItem<String> root2 = new TreeItem<>("root");
        root2.setExpanded(true);
        root2.getChildren().add(new TreeItem<>("a"));
        root2.getChildren().add(new TreeItem<>("b"));
        TreeTableView<String> treeTable = new TreeTableView<>(root2);
        treeTable.getColumns().add(new TreeTableColumn<String, String>("x"));
        tree.setShowRoot(false);
        treeTable.setShowRoot(false);
        System.out.println("before scene: list " + list.getFocusModel().getFocusedIndex() + " table " + table.getFocusModel().getFocusedIndex() + " tree " + tree.getFocusModel().getFocusedIndex() + " treeTable " + treeTable.getFocusModel().getFocusedIndex());
        stage.setScene(new Scene(new HBox(list, table, tree, treeTable), 800, 200));
        stage.show();
        Platform.runLater(() -> {
            System.out.println("shown: list " + list.getFocusModel().getFocusedIndex() + " table " + table.getFocusModel().getFocusedIndex() + " tree " + tree.getFocusModel().getFocusedIndex() + " treeTable " + treeTable.getFocusModel().getFocusedIndex());
            for (Control c : new Control[] {list, table, tree, treeTable}) {
                c.requestFocus();
                MultipleSelectionModel<?> m = c instanceof ListView<?> l ? l.getSelectionModel() : c instanceof TreeView<?> t ? t.getSelectionModel() : null;
                TableSelectionModel<?> tm = c instanceof TableView<?> t ? t.getSelectionModel() : c instanceof TreeTableView<?> t ? t.getSelectionModel() : null;
                FocusModel<?> f = c instanceof ListView<?> l ? l.getFocusModel() : c instanceof TreeView<?> t ? t.getFocusModel() : c instanceof TableView<?> t ? t.getFocusModel() : ((TreeTableView<?>) c).getFocusModel();
                System.out.print(c.getClass().getSimpleName() + ": focused " + f.getFocusedIndex());
                down(c);
                System.out.print("; Down: selected " + (m != null ? m.getSelectedIndex() : tm.getSelectedIndex()) + " focused " + f.getFocusedIndex());
                down(c);
                System.out.println("; Down: selected " + (m != null ? m.getSelectedIndex() : tm.getSelectedIndex()) + " focused " + f.getFocusedIndex());
            }
            Platform.exit();
        });
    }
    public static void main(String[] args) { launch(args); }
}
