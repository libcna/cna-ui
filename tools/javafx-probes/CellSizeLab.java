import javafx.application.Application;
import javafx.application.Platform;
import javafx.beans.property.SimpleStringProperty;
import javafx.collections.FXCollections;
import javafx.geometry.Orientation;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.HBox;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;
import java.nio.file.*;

public class CellSizeLab extends Application {
    static String sizes(Node owner, String selector) {
        StringBuilder b = new StringBuilder();
        int n = 0;
        for (Node cell : owner.lookupAll(selector)) { if (n++ >= 3) break; b.append(String.format("%.1fx%.1f ", cell.getLayoutBounds().getWidth(), cell.getLayoutBounds().getHeight())); }
        return b.toString().trim();
    }
    @Override public void start(Stage stage) throws Exception {
        String[] sheets = {
            "",
            ".list-cell { -fx-cell-size: 40px; } .tree-cell { -fx-cell-size: 36px; } .table-row-cell { -fx-cell-size: 50px; }",
            ".list-cell { -fx-cell-size: 24px; } .tree-cell { -fx-cell-size: 24px; } .table-row-cell { -fx-cell-size: 24px; }",
            ".list-cell { -fx-cell-size: 10px; } .tree-cell { -fx-cell-size: 10px; } .table-row-cell { -fx-cell-size: 10px; }",
            ".list-cell { -fx-cell-size: 3em; -fx-padding: 10px; } .table-cell { -fx-cell-size: 60px; }",
            ".list-view { -fx-fixed-cell-size: 30px; } .list-cell { -fx-cell-size: 40px; }",
            ".rect { -fx-arc-width: 12; -fx-arc-height: 8px; }",
        };
        for (int i = 0; i < sheets.length; ++i) {
            ListView<String> list = new ListView<>(FXCollections.observableArrayList("a", "b", "c"));
            ListView<String> across = new ListView<>(FXCollections.observableArrayList("a", "b", "c"));
            across.setOrientation(Orientation.HORIZONTAL);
            TreeView<String> tree = new TreeView<>(new TreeItem<>("root"));
            tree.getRoot().getChildren().add(new TreeItem<>("child")); tree.getRoot().setExpanded(true);
            TableView<String> table = new TableView<>(FXCollections.observableArrayList("a", "b"));
            TableColumn<String, String> column = new TableColumn<>("c");
            column.setCellValueFactory(d -> new SimpleStringProperty(d.getValue()));
            table.getColumns().add(column);
            Rectangle rect = new Rectangle(40, 20); rect.getStyleClass().add("rect");
            HBox root = new HBox(list, across, tree, table, rect);
            Scene scene = new Scene(root, 1000, 300);
            if (!sheets[i].isEmpty()) { Path f = Files.createTempFile("cell", ".css"); Files.writeString(f, sheets[i]); scene.getStylesheets().add(f.toUri().toString()); }
            Stage s = new Stage(); s.setScene(scene); s.show();
            root.applyCss(); root.layout();
            System.out.println("sheet " + i + ": " + (sheets[i].isEmpty() ? "none" : sheets[i]));
            System.out.println("  list " + sizes(list, ".list-cell") + " | across " + sizes(across, ".list-cell") + " | tree " + sizes(tree, ".tree-cell") + " | rows " + sizes(table, ".table-row-cell") + " | cells " + sizes(table, ".table-row-cell > .table-cell") + " | arcs " + rect.getArcWidth() + " " + rect.getArcHeight());
            s.hide();
        }
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
