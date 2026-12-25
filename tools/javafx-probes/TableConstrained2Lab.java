// SPDX-License-Identifier: MIT
// How CONSTRAINED_RESIZE_POLICY rounds the widths of the columns, first shown at several widths and then resized step by
// step.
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

public class TableConstrained2Lab extends Application {
    static TableView<String[]> table(double width) {
        TableView<String[]> t = new TableView<>(FXCollections.observableArrayList(
            new String[][] {{"layoutBounds", "0.0", "0.0", "50.0", "20.0"}, {"boundsInLocal", "0.0", "0.0", "50.0", "20.0"}, {"boundsInParent", "0.0", "0.0", "50.0", "20.0"}}));
        String[] names = {"Bounds Type", "MinX", "MinY", "Width", "Height"};
        for (int i = 0; i < names.length; i++) {
            final int k = i;
            TableColumn<String[], String> c = new TableColumn<>(names[i]);
            c.setCellValueFactory(d -> new SimpleStringProperty(d.getValue()[k]));
            t.getColumns().add(c);
        }
        t.setColumnResizePolicy(TableView.CONSTRAINED_RESIZE_POLICY_FLEX_LAST_COLUMN);
        t.setPrefSize(200, 100);
        t.setMinWidth(width);
        t.setMaxWidth(width);
        return t;
    }

    static String widths(TableView<String[]> t) {
        StringBuilder b = new StringBuilder();
        double sum = 0;
        for (TableColumn<String[], ?> c : t.getColumns()) {
            b.append(String.format("%.4f ", c.getWidth()));
            sum += c.getWidth();
        }
        return b.toString() + "sum " + sum + " table " + t.getWidth();
    }

    @Override
    public void start(Stage stage) {
        double[] firsts = {952, 951, 950.5, 700, 400, 301};
        double[] steps = {951, 950, 949.5, 949, 800, 799.3, 1100};
        VBox root = new VBox();
        @SuppressWarnings("unchecked")
        TableView<String[]>[] tables = new TableView[firsts.length];
        for (int i = 0; i < firsts.length; i++) {
            tables[i] = table(firsts[i]);
            root.getChildren().add(tables[i]);
        }
        stage.setScene(new Scene(root, 1200, 900));
        stage.show();
        PauseTransition p = new PauseTransition(Duration.millis(800));
        p.setOnFinished(e -> {
            for (int i = 0; i < firsts.length; i++)
                System.out.println("first " + firsts[i] + ": " + widths(tables[i]));
            step(tables[0], steps, 0);
        });
        p.play();
    }

    static void step(TableView<String[]> t, double[] steps, int i) {
        if (i == steps.length) {
            Platform.exit();
            return;
        }
        t.setMinWidth(steps[i]);
        t.setMaxWidth(steps[i]);
        PauseTransition q = new PauseTransition(Duration.millis(300));
        q.setOnFinished(e -> {
            System.out.println("then " + steps[i] + ": " + widths(t));
            step(t, steps, i + 1);
        });
        q.play();
    }
}
