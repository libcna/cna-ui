// SPDX-License-Identifier: MIT
// The preferred width of a TableView against the widths of its columns, empty and with rows, before and after
// show(), with and without a vertical scroll bar.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.beans.property.SimpleStringProperty;
import javafx.collections.FXCollections;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;
import java.util.Locale;

public class TablePrefWidthLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }

    static TableView<String[]> table(int rows) {
        TableView<String[]> t = new TableView<>();
        String[] names = {"Id", "First Name", "Last Name", "Birth Date"};
        for (int c = 0; c < names.length; c++) {
            final int i = c;
            TableColumn<String[], String> col = new TableColumn<>(names[c]);
            col.setCellValueFactory(d -> new SimpleStringProperty(d.getValue()[i]));
            t.getColumns().add(col);
        }
        for (int r = 0; r < rows; r++)
            t.getItems().add(new String[] {"" + (r + 1), "Ashwin", "Sharan", "2012-10-11"});
        return t;
    }

    static void report(String name, TableView<String[]> t) {
        StringBuilder sb = new StringBuilder(name + ": pref " + n(t.prefWidth(-1)) + "x" + n(t.prefHeight(-1)) + " width " + n(t.getWidth()) + " insets " + t.getInsets() + " columns");
        double sum = 0;
        for (TableColumn<String[], ?> c : t.getColumns()) {
            sb.append(" " + n(c.getWidth()) + "/" + n(c.getPrefWidth()));
            sum += c.getWidth();
        }
        System.out.println(sb + " sum " + n(sum));
    }

    @Override
    public void start(Stage stage) {
        TableView<String[]> five = table(5), none = table(0), many = table(40);
        report("five rows before show", five);
        Stage a = new Stage(), b = new Stage(), c = new Stage();
        a.setScene(new Scene(new VBox(five)));
        b.setScene(new Scene(new VBox(none)));
        c.setScene(new Scene(new VBox(many)));
        a.show(); b.show(); c.show();
        report("five rows", five);
        report("no rows", none);
        report("forty rows", many);
        System.out.println("scenes " + a.getScene().getWidth() + " " + b.getScene().getWidth() + " " + c.getScene().getWidth());
        for (int count = 0; count <= 6; count++)
            for (double width : new double[] {80, 40, 150}) {
                TableView<String> t = new TableView<>();
                for (int i = 0; i < count; i++) {
                    TableColumn<String, String> col = new TableColumn<>("c" + i);
                    col.setPrefWidth(width);
                    t.getColumns().add(col);
                }
                Stage s = new Stage();
                s.setScene(new Scene(new VBox(t)));
                s.show();
                System.out.println("columns " + count + " of " + width + ": pref " + n(t.prefWidth(-1)) + " scene " + s.getScene().getWidth());
                s.hide();
            }
        TableView<String> nested = new TableView<>();
        TableColumn<String, String> parent = new TableColumn<>("parent"), x = new TableColumn<>("x"), y = new TableColumn<>("y");
        parent.getColumns().addAll(x, y);
        nested.getColumns().add(parent);
        TableColumn<String, String> hidden = new TableColumn<>("hidden");
        hidden.setVisible(false);
        nested.getColumns().add(hidden);
        Stage s = new Stage();
        s.setScene(new Scene(new VBox(nested)));
        s.show();
        System.out.println("nested 2 under a parent and a hidden one: pref " + n(nested.prefWidth(-1)) + " parent pref " + parent.getPrefWidth());
        TreeTableView<String> tree = new TreeTableView<>();
        for (int i = 0; i < 5; i++)
            tree.getColumns().add(new TreeTableColumn<String, String>("t" + i));
        TableView<String> withHidden = new TableView<>();
        for (int i = 0; i < 5; i++) {
            TableColumn<String, String> col = new TableColumn<>("h" + i);
            col.setVisible(i != 0);
            withHidden.getColumns().add(col);
        }
        Stage t2 = new Stage();
        t2.setScene(new Scene(new VBox(tree, withHidden)));
        t2.show();
        System.out.println("tree table 5 of 80: pref " + n(tree.prefWidth(-1)) + "; table 5 of 80, one hidden: pref " + n(withHidden.prefWidth(-1)));
        javafx.animation.PauseTransition wait = new javafx.animation.PauseTransition(javafx.util.Duration.millis(300));
        wait.setOnFinished(e -> {
            report("five rows, later", five);
            report("forty rows, later", many);
            Platform.exit();
        });
        wait.play();
    }
}
