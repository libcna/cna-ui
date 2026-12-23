import javafx.application.*;
import javafx.beans.property.*;
import javafx.collections.FXCollections;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.control.cell.PropertyValueFactory;
import javafx.stage.*;

/** What a column of texts shows for a property of another type (erasure): an int, a double, an object with toString(), null. */
public class ErasedCellLab extends Application {
    public static class Data {
        private final String text;
        Data(String text) { this.text = text; }
        @Override public String toString() { return "data " + text; }
    }
    public static class Row {
        private final IntegerProperty count = new SimpleIntegerProperty(3);
        private final DoubleProperty price = new SimpleDoubleProperty(2);
        private final ObjectProperty<Data> data = new SimpleObjectProperty<>(new Data("x"));
        private final ObjectProperty<Data> none = new SimpleObjectProperty<>(null);
        public IntegerProperty countProperty() { return count; }
        public DoubleProperty priceProperty() { return price; }
        public ObjectProperty<Data> dataProperty() { return data; }
        public ObjectProperty<Data> noneProperty() { return none; }
    }
    public void start(Stage stage) {
        TableView<Row> table = new TableView<>(FXCollections.observableArrayList(new Row()));
        for (String name : new String[] {"count", "price", "data", "none"}) {
            TableColumn<Row, String> column = new TableColumn<>(name);
            column.setCellValueFactory(new PropertyValueFactory<>(name));
            table.getColumns().add(column);
        }
        stage.setScene(new Scene(table, 400, 200));
        stage.show();
        table.applyCss();
        table.layout();
        StringBuilder s = new StringBuilder();
        for (Node node : table.lookupAll(".table-cell"))
            if (node instanceof TableCell<?, ?> cell && cell.getIndex() == 0)
                s.append(cell.getTableColumn().getText()).append(" '").append(cell.getText()).append("' ");
        System.out.println(s);
        Platform.exit();
    }
    public static void main(String[] args) { launch(args); }
}
