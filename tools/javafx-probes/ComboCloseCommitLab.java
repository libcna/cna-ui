// SPDX-License-Identifier: MIT
// Whether an editable ComboBox reads the text in its editor when its window closes or the application exits:
// typed text without ENTER, then (1) the window is hidden, (2) Platform.exit() with another window.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.ComboBox;
import javafx.scene.input.KeyCode;
import javafx.scene.layout.HBox;
import javafx.scene.robot.Robot;
import javafx.stage.Stage;
import javafx.util.StringConverter;

public class ComboCloseCommitLab extends Application {
    static int reads;

    static ComboBox<String> combo(String name) {
        ComboBox<String> combo = new ComboBox<>();
        combo.setEditable(true);
        combo.setConverter(new StringConverter<>() {
            public String toString(String s) { return s == null ? "" : s; }
            public String fromString(String s) { reads++; System.out.println("  " + name + " fromString '" + s + "'"); return s; }
        });
        combo.valueProperty().addListener((o, a, b) -> System.out.println("  " + name + " value " + a + " -> " + b));
        return combo;
    }

    static void later(long ms, Runnable r) {
        new Thread(() -> { try { Thread.sleep(ms); } catch (InterruptedException e) { } Platform.runLater(r); }).start();
    }

    @Override
    public void start(Stage stage) {
        ComboBox<String> first = combo("first");
        stage.setScene(new Scene(new HBox(first)));
        stage.show();
        Robot robot = new Robot();
        later(400, () -> {
            first.getEditor().requestFocus();
            robot.keyType(KeyCode.A);
            later(400, () -> {
                System.out.println("typed '" + first.getEditor().getText() + "', hiding the window");
                stage.hide();
                System.out.println("hidden: reads " + reads + " value " + first.getValue());
                Stage other = new Stage();
                ComboBox<String> second = combo("second");
                other.setScene(new Scene(new HBox(second)));
                other.show();
                later(400, () -> {
                    second.getEditor().requestFocus();
                    robot.keyType(KeyCode.B);
                    later(400, () -> {
                        System.out.println("typed '" + second.getEditor().getText() + "', Platform.exit()");
                        Platform.exit();
                    });
                });
            });
        });
    }

    @Override
    public void stop() {
        System.out.println("stop: reads " + reads);
    }
}
