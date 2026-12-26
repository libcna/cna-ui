// SPDX-License-Identifier: MIT
// JavaFX 21: a TableView of a list with an extractor, its column giving a snapshot of the name (not the property itself): after the name
// changes, does the cell show the new one, and how often do updateItem of the cells and of the rows run.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.beans.Observable;
import javafx.beans.property.ReadOnlyStringWrapper;
import javafx.beans.property.SimpleStringProperty;
import javafx.collections.FXCollections;
import javafx.collections.ObservableList;
import javafx.scene.Scene;
import javafx.scene.control.TableCell;
import javafx.scene.control.TableColumn;
import javafx.scene.control.TableRow;
import javafx.scene.control.TableView;
import javafx.stage.Stage;

public class ExtractorTableLab extends Application {
    static int cellUpdates = 0, rowUpdates = 0;

    @Override
    public void start(Stage stage) {
        ObservableList<SimpleStringProperty> people = FXCollections.observableArrayList(p -> new Observable[] {p});
        people.addAll(new SimpleStringProperty("Ada"), new SimpleStringProperty("Grace"), new SimpleStringProperty("Linus"));
        TableView<SimpleStringProperty> table = new TableView<>(people);
        TableColumn<SimpleStringProperty, String> name = new TableColumn<>("Name");
        name.setCellValueFactory(d -> new ReadOnlyStringWrapper(d.getValue().get()));
        name.setCellFactory(c -> new TableCell<>() {
            @Override
            protected void updateItem(String item, boolean empty) {
                super.updateItem(item, empty);
                cellUpdates++;
                setText(empty ? null : item);
            }
        });
        table.setRowFactory(t -> new TableRow<>() {
            @Override
            protected void updateItem(SimpleStringProperty item, boolean empty) {
                super.updateItem(item, empty);
                rowUpdates++;
            }
        });
        table.getColumns().add(name);
        stage.setScene(new Scene(table, 200, 200));
        stage.show();
        Platform.runLater(() -> {
            int cells = cellUpdates, rows = rowUpdates;
            people.get(1).set("Barbara");
            table.applyCss();
            table.layout();
            String shown = table.lookupAll(".table-cell").stream().map(n -> ((TableCell<?, ?>) n).getText()).filter(t -> t != null).sorted().toList().toString();
            System.out.println("after renaming Grace: cells show " + shown + ", cell updateItem ran " + (cellUpdates - cells) + " times, row updateItem " + (rowUpdates - rows) + " times");
            Platform.exit();
        });
    }
}
