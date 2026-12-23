import javafx.application.*;
import javafx.collections.FXCollections;
import javafx.geometry.Orientation;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.stage.*;
import java.util.*;

/** Where the cells of a list lie and how long they are, across and down, with lengths that are not whole pixels. */
public class ListCellLengthLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.4f", v); }
    public void start(Stage stage) {
        ListView<String> across = new ListView<>(FXCollections.observableArrayList("One", "Two", "Three", "Four"));
        across.setOrientation(Orientation.HORIZONTAL);
        ListView<String> down = new ListView<>(FXCollections.observableArrayList("One", "Two", "Three", "Four"));
        ListView<String> downOdd = new ListView<>(FXCollections.observableArrayList("One", "Two", "Three", "Four"));
        downOdd.setStyle("-fx-font-size: 9.5px;");
        ListView<String> acrossOdd = new ListView<>(FXCollections.observableArrayList("One", "Two", "Three", "Four"));
        acrossOdd.setOrientation(Orientation.HORIZONTAL);
        acrossOdd.setStyle("-fx-font-size: 9.5px;");
        VBox box = new VBox(across, down, downOdd, acrossOdd);
        box.setStyle("-fx-font-family: 'DejaVu Sans';");
        for (ListView<String> l : List.of(across, down, downOdd, acrossOdd)) l.setPrefSize(300, 120);
        stage.setScene(new Scene(box, 400, 600));
        stage.show();
        box.applyCss();
        box.layout();
        String[] names = {"across 13", "down 13", "down 9.5", "across 9.5"};
        int k = 0;
        for (ListView<String> l : List.of(across, down, downOdd, acrossOdd)) {
            StringBuilder s = new StringBuilder(names[k++] + ":");
            for (Node node : l.lookupAll(".list-cell"))
                if (node instanceof ListCell<?> c && !c.isEmpty() && c.isVisible())
                    s.append(" ").append(c.getItem()).append(" at ").append(n(c.getLayoutX())).append(",").append(n(c.getLayoutY()))
                     .append(" size ").append(n(c.getWidth())).append("x").append(n(c.getHeight())).append(" pref ").append(n(c.prefWidth(-1))).append("x").append(n(c.prefHeight(-1)));
            System.out.println(s);
        }
        Platform.exit();
    }
    public static void main(String[] args) { launch(args); }
}
