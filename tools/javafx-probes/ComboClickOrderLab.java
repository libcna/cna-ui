// SPDX-License-Identifier: MIT
// In which order a ComboBox reports the value, its action and the hiding of its list when an item of the open list is
// clicked for real (Robot).
import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Bounds;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.ComboBox;
import javafx.scene.control.ListCell;
import javafx.scene.input.MouseButton;
import javafx.scene.layout.VBox;
import javafx.scene.robot.Robot;
import javafx.stage.Stage;
import javafx.stage.Window;

public class ComboClickOrderLab extends Application {
    static void later(long ms, Runnable r) {
        new Thread(() -> { try { Thread.sleep(ms); } catch (InterruptedException e) { } Platform.runLater(r); }).start();
    }

    @Override
    public void start(Stage stage) {
        ComboBox<String> combo = new ComboBox<>();
        combo.getItems().addAll("Male", "Female");
        combo.valueProperty().addListener((o, a, b) -> System.out.println("value " + a + " -> " + b));
        combo.setOnAction(e -> System.out.println("action, value " + combo.getValue()));
        combo.setOnHiding(e -> System.out.println("hiding, value " + combo.getValue()));
        combo.setOnHidden(e -> System.out.println("hidden, value " + combo.getValue()));
        stage.setScene(new Scene(new VBox(combo), 300, 200));
        stage.show();
        Robot robot = new Robot();
        later(500, () -> {
            combo.show();
            later(500, () -> {
                for (Window w : Window.getWindows())
                    for (Node n : w.getScene().getRoot().lookupAll(".list-cell"))
                        if (n instanceof ListCell<?> c && "Female".equals(c.getText())) {
                            Bounds b = c.localToScreen(c.getBoundsInLocal());
                            robot.mouseMove(b.getCenterX(), b.getCenterY());
                            robot.mouseClick(MouseButton.PRIMARY);
                        }
                later(500, Platform::exit);
            });
        });
    }
}
