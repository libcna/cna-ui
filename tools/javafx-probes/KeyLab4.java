import javafx.application.Application;
import javafx.beans.property.SimpleStringProperty;
import javafx.collections.FXCollections;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.control.cell.TextFieldTableCell;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class KeyLab4 extends Application {
    static void log(String text) { System.out.println(text); }
    public static class Row {
        final SimpleStringProperty a, b, c;
        Row(String a, String b, String c) { this.a = new SimpleStringProperty(a); this.b = new SimpleStringProperty(b); this.c = new SimpleStringProperty(c); }
    }
    static TableView<Row> table(boolean cells, boolean multiple) {
        TableView<Row> table = new TableView<>(FXCollections.observableArrayList(new Row("a0", "b0", "c0"), new Row("a1", "b1", "c1"), new Row("a2", "b2", "c2"), new Row("a3", "b3", "c3")));
        TableColumn<Row, String> a = new TableColumn<>("A"), b = new TableColumn<>("B"), c = new TableColumn<>("C");
        a.setCellValueFactory(d -> d.getValue().a); b.setCellValueFactory(d -> d.getValue().b); c.setCellValueFactory(d -> d.getValue().c);
        table.getColumns().add(a); table.getColumns().add(b); table.getColumns().add(c);
        table.getSelectionModel().setCellSelectionEnabled(cells);
        table.getSelectionModel().setSelectionMode(multiple ? SelectionMode.MULTIPLE : SelectionMode.SINGLE);
        table.setPrefHeight(150);
        return table;
    }
    static String state(TableView<Row> table) {
        StringBuilder text = new StringBuilder();
        for (TablePosition<?, ?> p : table.getSelectionModel().getSelectedCells())
            text.append(p.getRow()).append(p.getTableColumn() == null ? "" : p.getTableColumn().getText()).append(' ');
        TablePosition<?, ?> f = table.getFocusModel().getFocusedCell();
        return text.toString().trim() + " at " + f.getRow() + (f.getTableColumn() == null ? "" : f.getTableColumn().getText()) + (table.getEditingCell() == null ? "" : " editing " + table.getEditingCell().getRow() + table.getEditingCell().getTableColumn().getText());
    }
    @Override
    public void start(Stage stage) {
        TableView<Row> rows = table(false, true), cells = table(true, true), edit = table(true, false);
        edit.setEditable(true);
        for (TableColumn<Row, ?> column : edit.getColumns()) {
            @SuppressWarnings("unchecked") TableColumn<Row, String> typed = (TableColumn<Row, String>) column;
            typed.setCellFactory(TextFieldTableCell.forTableColumn());
            typed.setOnEditCommit(e -> { log("commit " + e.getTablePosition().getRow() + e.getTableColumn().getText() + " " + e.getOldValue() + "->" + e.getNewValue()); });
            typed.setOnEditCancel(e -> log("cancel"));
            typed.setOnEditStart(e -> log("start " + e.getTablePosition().getRow() + e.getTableColumn().getText()));
        }
        VBox box = new VBox(4, rows, cells, edit);
        stage.setTitle("KeyLab4");
        stage.setScene(new Scene(box, 300, 480));
        stage.show();
        TableView<?>[] targets = {rows, cells, edit};
        String[] names = {"rows", "cells", "edit"};
        int[] next = {0};
        stage.getScene().addEventFilter(javafx.scene.input.KeyEvent.KEY_PRESSED, e -> {
            if (e.getCode() == javafx.scene.input.KeyCode.F12) {
                @SuppressWarnings("unchecked") TableView<Row> current = (TableView<Row>) targets[next[0] - 1];
                log("| " + state(current));
                e.consume();
            }
            if (e.getCode() == javafx.scene.input.KeyCode.F11) {
                log("== " + names[next[0]]);
                targets[next[0]++].requestFocus();
                e.consume();
            }
        });
    }
    public static void main(String[] args) { launch(args); }
}
