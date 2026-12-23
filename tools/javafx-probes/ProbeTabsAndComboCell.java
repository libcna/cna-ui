import javafx.application.Application;
import javafx.application.Platform;
import javafx.beans.property.SimpleStringProperty;
import javafx.collections.FXCollections;
import javafx.event.Event;
import javafx.geometry.Side;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.control.cell.ComboBoxTableCell;
import javafx.scene.input.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class ProbeTabsAndComboCell extends Application {
    static void key(Node node, KeyCode code) {
        Event.fireEvent(node, new KeyEvent(KeyEvent.KEY_PRESSED, "", "", code, false, false, false, false));
        Event.fireEvent(node, new KeyEvent(KeyEvent.KEY_RELEASED, "", "", code, false, false, false, false));
    }
    @Override
    public void start(Stage stage) {
        TabPane tabs = new TabPane(new Tab("General"), new Tab("Appearance"), new Tab("Shortcuts"), new Tab("Advanced"), new Tab("i"));
        tabs.setTabClosingPolicy(TabPane.TabClosingPolicy.UNAVAILABLE);
        TabPane closable = new TabPane(new Tab("General"), new Tab("Appearance"));
        TabPane left = new TabPane(new Tab("General"), new Tab("Appearance"));
        left.setSide(Side.LEFT);
        left.setTabClosingPolicy(TabPane.TabClosingPolicy.UNAVAILABLE);
        TableView<String> table = new TableView<>(FXCollections.observableArrayList("a", "b"));
        table.setEditable(true);
        TableColumn<String, String> column = new TableColumn<>("x");
        column.setCellValueFactory(d -> new SimpleStringProperty(d.getValue()));
        column.setCellFactory(ComboBoxTableCell.forTableColumn("a", "b", "c"));
        table.getColumns().add(column);
        stage.setScene(new Scene(new VBox(tabs, closable, left, table), 600, 700));
        stage.show();
        Platform.runLater(() -> {
            for (TabPane pane : new TabPane[] {tabs, closable, left}) {
                StringBuilder text = new StringBuilder("tabs:");
                for (Node tab : pane.lookupAll(".tab"))
                    text.append(" " + tab.getBoundsInParent().getWidth() + "x" + tab.getBoundsInParent().getHeight());
                Node area = pane.lookup(".tab-header-area");
                text.append("; header area " + area.getBoundsInParent().getWidth() + "x" + area.getBoundsInParent().getHeight());
                System.out.println(text);
            }
            table.requestFocus();
            table.edit(1, column);
            Platform.runLater(() -> {
                Node box = table.lookup(".combo-box");
                ComboBox<?> combo = (ComboBox<?>) box;
                System.out.println("editing " + table.getEditingCell().getRow() + ", combo focused " + combo.isFocused() + " showing " + combo.isShowing() + ", table focused " + table.isFocused());
                combo.show();
                key(combo, KeyCode.ESCAPE);
                System.out.println("Escape: showing " + combo.isShowing() + " editing " + (table.getEditingCell() == null ? -1 : table.getEditingCell().getRow()) + " table focused " + table.isFocused());
                if (table.getEditingCell() != null) {
                    key(combo, KeyCode.ESCAPE);
                    System.out.println("Escape again: editing " + (table.getEditingCell() == null ? -1 : table.getEditingCell().getRow()) + " table focused " + table.isFocused() + " owner " + stage.getScene().getFocusOwner().getClass().getSimpleName());
                }
                Platform.exit();
            });
        });
    }
    public static void main(String[] args) { launch(args); }
}
