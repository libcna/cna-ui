// SPDX-License-Identifier: MIT
// Controls whose items are bound to a property that holds null in JavaFX 21, as Ensemble8's Task sample binds a table to
// the value of a task before it has one: what getItems() gives, whether the table shows its placeholder, and what they
// show when the property gets a list. A ChoiceBox is left out: its skin throws a NullPointerException for null items.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.beans.property.SimpleObjectProperty;
import javafx.collections.FXCollections;
import javafx.collections.ObservableList;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.ComboBox;
import javafx.scene.control.ListView;
import javafx.scene.control.TableColumn;
import javafx.scene.control.TableView;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class NullItemsLab extends Application {
    @Override
    public void start(Stage stage) {
        SimpleObjectProperty<ObservableList<String>> source = new SimpleObjectProperty<>();
        TableView<String> table = new TableView<>();
        table.getColumns().add(new TableColumn<String, String>("A"));
        ListView<String> list = new ListView<>();
        ComboBox<String> combo = new ComboBox<>();
        table.itemsProperty().bind(source);
        list.itemsProperty().bind(source);
        combo.itemsProperty().bind(source);
        stage.setScene(new Scene(new VBox(table, list, combo), 300, 500));
        stage.show();
        Platform.runLater(() -> {
            System.out.println("bound to null: table " + table.getItems() + " list " + list.getItems() + " combo " + combo.getItems());
            Node placeholder = table.lookup(".placeholder");
            System.out.println("table placeholder " + (placeholder == null ? "none" : "visible " + placeholder.isVisible()));
            System.out.println("table cells " + table.lookupAll(".table-row-cell").stream().filter(n -> n.isVisible() && ((javafx.scene.control.TableRow<?>) n).getItem() != null).count());
            source.set(FXCollections.observableArrayList("x", "y"));
            table.layout();
            list.layout();
            System.out.println("bound to a list: table " + table.getItems() + " list " + list.getItems() + " combo " + combo.getItems());
            source.set(null);
            System.out.println("null again: table " + table.getItems() + " selected " + table.getSelectionModel().getSelectedIndex());
            Platform.exit();
        });
    }
}
