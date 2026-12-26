// SPDX-License-Identifier: MIT
// The preferred width of a table whose columns have least or largest widths beside their preferred ones, in JavaFX 21: as
// Ensemble8's Task sample makes one (32, 60 and a column at least 240 wide), and with a column at most 20 wide. Also the
// widths that the columns get.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.TableColumn;
import javafx.scene.control.TableView;
import javafx.scene.layout.HBox;
import javafx.stage.Stage;

public class TablePrefWidth2Lab extends Application {
    static TableView<String> table(double... spec) {
        TableView<String> t = new TableView<>();
        for (int i = 0; i < spec.length; i += 3) {
            TableColumn<String, String> c = new TableColumn<>("C" + i / 3);
            if (spec[i] >= 0) c.setPrefWidth(spec[i]);
            if (spec[i + 1] >= 0) c.setMinWidth(spec[i + 1]);
            if (spec[i + 2] >= 0) c.setMaxWidth(spec[i + 2]);
            t.getColumns().add(c);
        }
        return t;
    }

    @Override
    public void start(Stage stage) {
        TableView<String> task = table(32, -1, -1, 60, -1, -1, -1, 240, -1);
        TableView<String> narrow = table(100, -1, 20, 60, -1, -1);
        TableView<String> wide = table(300, -1, -1, 300, -1, -1, 300, -1, -1);
        HBox root = new HBox(task, narrow, wide);
        stage.setScene(new Scene(root));
        stage.show();
        Platform.runLater(() -> {
            for (TableView<String> t : java.util.List.of(task, narrow, wide)) {
                StringBuilder s = new StringBuilder("table pref " + t.prefWidth(-1) + " width " + t.getWidth() + " columns");
                for (TableColumn<String, ?> c : t.getColumns())
                    s.append(" ").append(c.getWidth()).append(" (pref ").append(c.getPrefWidth()).append(")");
                System.out.println(s);
            }
            Platform.exit();
        });
    }
}
