// SPDX-License-Identifier: MIT
// JavaFX 21: a TableView whose SortEvent is consumed; what becomes of its sort order and its items when a column is added to the sort
// order, by the program and by a click on the header.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.beans.property.ReadOnlyObjectWrapper;
import javafx.collections.FXCollections;
import javafx.event.Event;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.TableColumn;
import javafx.scene.control.TableView;
import javafx.scene.input.MouseButton;
import javafx.scene.input.MouseEvent;
import javafx.stage.Stage;

public class SortConsumeLab extends Application {
    @Override
    public void start(Stage stage) {
        TableView<Integer> table = new TableView<>(FXCollections.observableArrayList(30, 10, 20));
        TableColumn<Integer, Integer> value = new TableColumn<>("value");
        value.setCellValueFactory(d -> new ReadOnlyObjectWrapper<>(d.getValue()));
        TableColumn<Integer, Integer> negative = new TableColumn<>("negative");
        negative.setCellValueFactory(d -> new ReadOnlyObjectWrapper<>(-d.getValue()));
        table.getColumns().addAll(value, negative);
        boolean[] consume = {false};
        table.setOnSort(e -> {
            System.out.println("  SortEvent, sort order " + names(table) + ", consumed " + consume[0]);
            if (consume[0]) e.consume();
        });
        stage.setScene(new Scene(table, 300, 200));
        stage.show();
        Platform.runLater(() -> {
            System.out.println("program sorts by value:");
            table.getSortOrder().add(value);
            System.out.println("  items " + table.getItems() + ", sort order " + names(table) + ", value " + value.getSortType());
            consume[0] = true;
            System.out.println("program sets the sort order to negative, sort consumed:");
            table.getSortOrder().setAll(negative);
            System.out.println("  items " + table.getItems() + ", sort order " + names(table));
            System.out.println("a click on the header of value, sort consumed:");
            Node header = table.lookup(".column-header.table-column");
            for (Node n : table.lookupAll(".column-header")) if (n.getId() != null || n.toString().contains("value")) { }
            Node valueHeader = table.lookupAll(".table-column").stream().filter(n -> n.toString().contains("value") || (n.getUserData() == null && n.lookup(".label") != null && ((javafx.scene.control.Label) n.lookup(".label")).getText().equals("value"))).findFirst().orElse(header);
            var b = valueHeader.localToScene(valueHeader.getLayoutBounds());
            double x = b.getCenterX(), y = b.getCenterY();
            Event.fireEvent(valueHeader, new MouseEvent(MouseEvent.MOUSE_PRESSED, x, y, x, y, MouseButton.PRIMARY, 1, false, false, false, false, true, false, false, false, false, true, null));
            Event.fireEvent(valueHeader, new MouseEvent(MouseEvent.MOUSE_RELEASED, x, y, x, y, MouseButton.PRIMARY, 1, false, false, false, false, false, false, false, false, false, true, null));
            Event.fireEvent(valueHeader, new MouseEvent(MouseEvent.MOUSE_CLICKED, x, y, x, y, MouseButton.PRIMARY, 1, false, false, false, false, false, false, false, false, false, true, null));
            System.out.println("  items " + table.getItems() + ", sort order " + names(table) + ", value " + value.getSortType());
            Platform.exit();
        });
    }

    static String names(TableView<Integer> t) {
        return t.getSortOrder().stream().map(TableColumn::getText).toList().toString();
    }
}
