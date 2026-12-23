import javafx.application.Application;
import javafx.application.Platform;
import javafx.collections.FXCollections;
import javafx.collections.ObservableList;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class ProbeReverseSelection extends Application {
    @Override
    public void start(Stage stage) {
        ObservableList<String> items = FXCollections.observableArrayList("x", "w", "z");
        ListView<String> list = new ListView<>(items);
        TableView<String> table = new TableView<>(FXCollections.observableArrayList("x", "w", "z"));
        table.getColumns().add(new TableColumn<String, String>("c"));
        stage.setScene(new Scene(new VBox(list, table), 200, 300));
        stage.show();
        Platform.runLater(() -> {
            list.getSelectionModel().clearAndSelect(0);
            FXCollections.reverse(items);
            System.out.println("list after reverse: selected " + list.getSelectionModel().getSelectedIndex() + " " + list.getSelectionModel().getSelectedItem() + " focused " + list.getFocusModel().getFocusedIndex());
            list.getSelectionModel().clearAndSelect(0);
            FXCollections.rotate(items, 1);
            System.out.println("list after rotate: selected " + list.getSelectionModel().getSelectedIndex() + " " + list.getSelectionModel().getSelectedItem() + " focused " + list.getFocusModel().getFocusedIndex() + " items " + items);
            list.getSelectionModel().clearAndSelect(0);
            FXCollections.sort(items);
            System.out.println("list after sort: selected " + list.getSelectionModel().getSelectedIndex() + " " + list.getSelectionModel().getSelectedItem() + " focused " + list.getFocusModel().getFocusedIndex() + " items " + items);
            table.getSelectionModel().clearAndSelect(0);
            FXCollections.reverse(table.getItems());
            System.out.println("table after reverse: selected " + table.getSelectionModel().getSelectedIndex() + " " + table.getSelectionModel().getSelectedItem() + " focused " + table.getFocusModel().getFocusedIndex());
            Platform.exit();
        });
    }
    public static void main(String[] args) { launch(args); }
}
