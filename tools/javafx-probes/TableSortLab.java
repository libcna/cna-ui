// SPDX-License-Identifier: MIT
// JavaFX 21: the order of the items of a TableView as its sort order, sort types, comparators and items change.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.beans.property.ReadOnlyObjectWrapper;
import javafx.beans.property.ReadOnlyStringWrapper;
import javafx.collections.FXCollections;
import javafx.collections.ObservableList;
import javafx.scene.Scene;
import javafx.scene.control.TableColumn;
import javafx.scene.control.TableView;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;
import java.util.Comparator;

public class TableSortLab extends Application {
    record Row(String name, int n) {
        public String toString() { return name + n; }
    }

    static TableView<Row> t;
    static TableColumn<Row, String> name;
    static TableColumn<Row, Integer> num;

    static void s(String what, Runnable r) {
        try {
            r.run();
            t.getScene().getRoot().applyCss();
            t.getScene().getRoot().layout();
        } catch (Exception e) {
            System.out.println(what + " -> " + e.getClass().getSimpleName() + ": " + e.getMessage());
            return;
        }
        StringBuilder order = new StringBuilder();
        for (TableColumn<Row, ?> c : t.getSortOrder()) order.append(" ").append(c.getText()).append(c.getSortType() == TableColumn.SortType.ASCENDING ? "^" : "v");
        System.out.println(what + " -> " + t.getItems() + " sort order" + order + ", selected " + t.getSelectionModel().getSelectedItem());
    }

    @Override
    public void start(Stage stage) {
        ObservableList<Row> rows = FXCollections.observableArrayList(new Row("b", 2), new Row("a", 3), new Row("c", 1), new Row("a", 1), new Row("b", 1));
        t = new TableView<>(rows);
        name = new TableColumn<>("name");
        name.setCellValueFactory(f -> new ReadOnlyStringWrapper(f.getValue().name()));
        num = new TableColumn<>("n");
        num.setCellValueFactory(f -> new ReadOnlyObjectWrapper<>(f.getValue().n()));
        t.getColumns().setAll(name, num);
        stage.setScene(new Scene(new VBox(t), 300, 300));
        stage.show();
        Platform.runLater(() -> {
            s("made", () -> {});
            s("select c1", () -> t.getSelectionModel().select(2));
            s("sort order name", () -> t.getSortOrder().setAll(name));
            s("name descending", () -> name.setSortType(TableColumn.SortType.DESCENDING));
            s("sort order name, n", () -> { name.setSortType(TableColumn.SortType.ASCENDING); t.getSortOrder().setAll(name, num); });
            s("n descending", () -> num.setSortType(TableColumn.SortType.DESCENDING));
            s("sort order n, name", () -> t.getSortOrder().setAll(num, name));
            s("add z0 at the end", () -> t.getItems().add(new Row("z", 0)));
            s("sort()", () -> t.sort());
            s("n comparator reversed", () -> num.setComparator(Comparator.reverseOrder()));
            s("n not sortable", () -> num.setSortable(false));
            s("sort()", () -> t.sort());
            s("sort order cleared", () -> t.getSortOrder().clear());
            s("n sortable, sort order n", () -> { num.setSortable(true); num.setComparator(TableColumn.DEFAULT_COMPARATOR); t.getSortOrder().setAll(num); });
            s("sort policy refusing, sort order name", () -> { t.setSortPolicy(tv -> false); t.getSortOrder().setAll(name); });
            s("sort policy null, sort()", () -> { t.setSortPolicy(null); t.sort(); });
            Platform.exit();
        });
    }
}
