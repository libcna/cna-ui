// SPDX-License-Identifier: MIT
// In which order a ComboBox reports the selected index, the selected item and the value when the value becomes one
// that is not among the items, one that is, and null.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.control.ComboBox;
import javafx.scene.control.ChoiceBox;
import javafx.stage.Stage;

public class ComboValueOrderLab extends Application {
    @Override
    public void start(Stage stage) {
        ComboBox<String> combo = new ComboBox<>();
        combo.getItems().addAll("a", "b");
        combo.getSelectionModel().selectedIndexProperty().addListener((o, x, y) -> System.out.println("  index " + x + " -> " + y));
        combo.getSelectionModel().selectedItemProperty().addListener((o, x, y) -> System.out.println("  item " + x + " -> " + y));
        combo.valueProperty().addListener((o, x, y) -> System.out.println("  value " + x + " -> " + y));
        System.out.println("select b");
        combo.getSelectionModel().select(1);
        System.out.println("value z (not an item)");
        combo.setValue("z");
        System.out.println("value a (an item)");
        combo.setValue("a");
        System.out.println("value y (not an item)");
        combo.setValue("y");
        System.out.println("value null");
        combo.setValue(null);
        Platform.exit();
    }
}
