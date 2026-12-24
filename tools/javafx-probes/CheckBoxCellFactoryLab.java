// SPDX-License-Identifier: MIT
// What the cells of CheckBoxTableCell.forTableColumn(column) and forTableColumn(callback, showLabel) show: the
// text beside the box and whether the box follows the value of the column.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.beans.property.SimpleBooleanProperty;
import javafx.collections.FXCollections;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.control.cell.CheckBoxTableCell;
import javafx.stage.Stage;

public class CheckBoxCellFactoryLab extends Application {
    @Override
    public void start(Stage stage) {
        SimpleBooleanProperty[] values = {new SimpleBooleanProperty(true), new SimpleBooleanProperty(false)};
        TableView<Integer> table = new TableView<>(FXCollections.observableArrayList(0, 1));
        table.setEditable(true);
        TableColumn<Integer, Boolean> byColumn = new TableColumn<>("column"), labelled = new TableColumn<>("labelled"), plain = new TableColumn<>("plain");
        for (TableColumn<Integer, Boolean> c : java.util.List.of(byColumn, labelled, plain))
            c.setCellValueFactory(d -> values[d.getValue()]);
        byColumn.setCellFactory(CheckBoxTableCell.forTableColumn(byColumn));
        labelled.setCellFactory(CheckBoxTableCell.forTableColumn(i -> values[i], true));
        plain.setCellFactory(CheckBoxTableCell.forTableColumn(i -> values[i], false));
        table.getColumns().addAll(byColumn, labelled, plain);
        stage.setScene(new Scene(table));
        stage.show();
        for (javafx.scene.Node n : table.lookupAll(".table-cell")) {
            if (!(n instanceof TableCell<?, ?> cell) || cell.getIndex() < 0 || cell.getIndex() > 1 || cell.isEmpty()) continue;
            CheckBox box = (CheckBox) cell.getGraphic();
            System.out.println(cell.getTableColumn().getText() + " row " + cell.getIndex() + ": text '" + cell.getText() + "' box " + (box == null ? "none" : box.isSelected() + " disabled " + box.isDisabled()));
        }
        Platform.exit();
    }
}
