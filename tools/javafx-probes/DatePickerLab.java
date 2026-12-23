import javafx.application.*;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.stage.*;
import java.time.LocalDate;
import java.util.*;

/** The sizes of a DatePicker and of its parts at several sizes of the font, empty and with a date. */
public class DatePickerLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    static String m(Region r) { return "min " + n(r.minWidth(-1)) + " x " + n(r.minHeight(-1)) + " pref " + n(r.prefWidth(-1)) + " x " + n(r.prefHeight(-1)); }
    public void start(Stage stage) {
        Locale.setDefault(Locale.US);
        VBox root = new VBox(); root.setFillWidth(false);
        List<Runnable> later = new ArrayList<>();
        for (int size : new int[] {9, 10, 11, 12, 13, 14, 16, 20}) {
            VBox box = new VBox(); box.setFillWidth(false);
            box.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: " + size + "px;");
            DatePicker empty = new DatePicker(), dated = new DatePicker(LocalDate.of(2026, 12, 23));
            DatePicker columns = new DatePicker(); columns.getEditor().setPrefColumnCount(5);
            box.getChildren().addAll(empty, dated, columns);
            root.getChildren().add(box);
            later.add(() -> {
                for (DatePicker d : List.of(empty, dated, columns)) {
                    Region editor = d.getEditor(), button = (Region) d.lookup(".arrow-button"), arrow = (Region) d.lookup(".arrow");
                    System.out.println("font " + size + " '" + d.getEditor().getText() + "' columns " + d.getEditor().getPrefColumnCount() + ": " + m(d) + " padding " + d.getPadding()
                        + " | editor " + m(editor) + " padding " + editor.getPadding() + " | arrow-button " + m(button) + " padding " + button.getPadding() + " | arrow " + m(arrow));
                }
            });
        }
        stage.setScene(new Scene(root, 900, 900)); stage.show();
        root.applyCss(); root.layout();
        for (Runnable r : later) r.run();
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
