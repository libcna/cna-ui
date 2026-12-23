import javafx.application.Application;
import javafx.collections.FXCollections;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.HBox;
import javafx.stage.Stage;

public class ProbeRowLook extends Application {
    @Override
    public void start(Stage stage) {
        ListView<String> list = new ListView<>(FXCollections.observableArrayList("a", "b", "c"));
        TreeItem<String> root = new TreeItem<>("root");
        root.setExpanded(true);
        root.getChildren().add(new TreeItem<>("a"));
        TreeTableView<String> treeTable = new TreeTableView<>(root);
        TreeTableColumn<String, String> column = new TreeTableColumn<>("x");
        column.setCellValueFactory(d -> new javafx.beans.property.ReadOnlyStringWrapper(d.getValue().getValue()));
        treeTable.getColumns().add(column);
        HBox box = new HBox(10, list, treeTable);
        box.setPadding(new javafx.geometry.Insets(10));
        list.focusedProperty().addListener((o, a, b) -> System.out.println("list focused " + b));
        treeTable.focusedProperty().addListener((o, a, b) -> System.out.println("treeTable focused " + b));
        stage.setTitle("Rows");
        stage.setScene(new Scene(box, 520, 200));
        stage.show();
    }
    public static void main(String[] args) { launch(args); }
}
