// SPDX-License-Identifier: MIT
// The widths that CONSTRAINED_RESIZE_POLICY gives the columns of a table when it is first shown and when it is resized
// (the table of the book's NodeBoundsApp).
import javafx.animation.PauseTransition;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.beans.property.SimpleStringProperty;
import javafx.collections.FXCollections;
import javafx.scene.Scene;
import javafx.scene.control.TableColumn;
import javafx.scene.control.TableView;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;
import javafx.util.Duration;

public class TableConstrainedLab extends Application {
    static TableView<String[]> table(Object policy) {
        TableView<String[]> t = new TableView<>(FXCollections.observableArrayList(
            new String[][] {{"layoutBounds", "0.0", "0.0", "50.0", "20.0"}, {"boundsInLocal", "0.0", "0.0", "50.0", "20.0"}, {"boundsInParent", "0.0", "0.0", "50.0", "20.0"}}));
        String[] names = {"Bounds Type", "MinX", "MinY", "Width", "Height"};
        for (int i = 0; i < names.length; i++) {
            final int k = i;
            TableColumn<String[], String> c = new TableColumn<>(names[i]);
            c.setCellValueFactory(d -> new SimpleStringProperty(d.getValue()[k]));
            t.getColumns().add(c);
        }
        @SuppressWarnings("unchecked")
        javafx.util.Callback<TableView.ResizeFeatures, Boolean> p = (javafx.util.Callback<TableView.ResizeFeatures, Boolean>) policy;
        t.setColumnResizePolicy(p);
        t.setPrefSize(200, 100);
        return t;
    }

    static String widths(TableView<String[]> t) {
        StringBuilder b = new StringBuilder();
        for (TableColumn<String[], ?> c : t.getColumns())
            b.append(String.format("%.4f ", c.getWidth()));
        return b.toString().trim();
    }

    @SuppressWarnings("deprecation")
    @Override
    public void start(Stage stage) {
        Object[] policies = {TableView.CONSTRAINED_RESIZE_POLICY, TableView.CONSTRAINED_RESIZE_POLICY_ALL_COLUMNS, TableView.CONSTRAINED_RESIZE_POLICY_SUBSEQUENT_COLUMNS,
            TableView.CONSTRAINED_RESIZE_POLICY_FLEX_LAST_COLUMN, TableView.UNCONSTRAINED_RESIZE_POLICY};
        String[] names = {"CONSTRAINED", "ALL", "SUBSEQUENT", "FLEX_LAST", "UNCONSTRAINED"};
        VBox root = new VBox();
        @SuppressWarnings("unchecked")
        TableView<String[]>[] tables = new TableView[policies.length];
        for (int i = 0; i < policies.length; i++) {
            tables[i] = table(policies[i]);
            tables[i].setMaxWidth(952);
            tables[i].setMinWidth(952);
            root.getChildren().add(tables[i]);
        }
        System.out.println("same as SUBSEQUENT: " + (TableView.CONSTRAINED_RESIZE_POLICY == TableView.CONSTRAINED_RESIZE_POLICY_SUBSEQUENT_COLUMNS)
            + ", as FLEX_LAST: " + (TableView.CONSTRAINED_RESIZE_POLICY == TableView.CONSTRAINED_RESIZE_POLICY_FLEX_LAST_COLUMN));
        stage.setScene(new Scene(root, 1000, 700));
        stage.show();
        PauseTransition p = new PauseTransition(Duration.millis(800));
        p.setOnFinished(e -> {
            for (int i = 0; i < policies.length; i++)
                System.out.println(names[i] + " 952: " + widths(tables[i]) + " pref " + tables[i].getColumns().get(0).getPrefWidth());
            for (TableView<String[]> t : tables) {
                t.setMinWidth(600);
                t.setMaxWidth(600);
            }
            PauseTransition q = new PauseTransition(Duration.millis(500));
            q.setOnFinished(e2 -> {
                for (int i = 0; i < policies.length; i++)
                    System.out.println(names[i] + " 600: " + widths(tables[i]));
                Platform.exit();
            });
            q.play();
        });
        p.play();
    }
}
