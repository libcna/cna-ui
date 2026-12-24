// SPDX-License-Identifier: MIT
// Keys in an editable ComboBox, typed for real (Robot): DOWN and UP with the popup closed, choosing in the open
// popup with ENTER, and ENTER on a typed text; how often the converter reads the editor and what the value does.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.ComboBox;
import javafx.scene.input.KeyCode;
import javafx.scene.layout.HBox;
import javafx.scene.robot.Robot;
import javafx.stage.Stage;
import javafx.util.StringConverter;
import java.util.ArrayList;
import java.util.List;

public class EditableComboKeysLab extends Application {
    final List<Runnable> steps = new ArrayList<>();
    ComboBox<String> combo;
    int reads;
    Robot robot;

    void key(KeyCode code) { robot.keyPress(code); robot.keyRelease(code); }
    void report(String what) {
        System.out.println(what + ": value " + combo.getValue() + " index " + combo.getSelectionModel().getSelectedIndex() + " editor '" + combo.getEditor().getText()
            + "' showing " + combo.isShowing() + " fromString " + reads);
    }
    void next() {
        if (steps.isEmpty()) { Platform.exit(); return; }
        steps.remove(0).run();
        new Thread(() -> { try { Thread.sleep(400); } catch (InterruptedException e) { } Platform.runLater(this::next); }).start();
    }

    @Override
    public void start(Stage stage) {
        combo = new ComboBox<>();
        combo.getItems().addAll("one", "two", "three");
        combo.setEditable(true);
        combo.setConverter(new StringConverter<>() {
            public String toString(String s) { return s == null ? "" : s; }
            public String fromString(String s) { reads++; return s; }
        });
        combo.valueProperty().addListener((o, a, b) -> System.out.println("  value " + a + " -> " + b));
        combo.getSelectionModel().selectedIndexProperty().addListener((o, a, b) -> System.out.println("  index " + a + " -> " + b));
        combo.setOnAction(e -> System.out.println("  action"));
        stage.setScene(new Scene(new HBox(combo)));
        stage.show();
        robot = new Robot();
        steps.add(() -> { combo.getEditor().requestFocus(); report("start"); });
        steps.add(() -> key(KeyCode.DOWN));
        steps.add(() -> report("after DOWN, closed"));
        steps.add(() -> key(KeyCode.DOWN));
        steps.add(() -> report("after another DOWN"));
        steps.add(() -> key(KeyCode.UP));
        steps.add(() -> report("after UP"));
        steps.add(() -> { combo.hide(); combo.getSelectionModel().clearSelection(); combo.setValue(null); reads = 0; combo.show(); });
        steps.add(() -> report("popup open"));
        steps.add(() -> key(KeyCode.DOWN));
        steps.add(() -> key(KeyCode.DOWN));
        steps.add(() -> report("after DOWN DOWN, open"));
        steps.add(() -> key(KeyCode.ENTER));
        steps.add(() -> report("after ENTER"));
        steps.add(() -> { reads = 0; combo.getEditor().selectAll(); });
        steps.add(() -> { robot.keyType(KeyCode.X); });
        steps.add(() -> report("typed x"));
        steps.add(() -> key(KeyCode.ENTER));
        steps.add(() -> report("after ENTER on typed text"));
        steps.add(() -> key(KeyCode.ENTER));
        steps.add(() -> report("after ENTER again"));
        steps.add(() -> { combo.setEditable(false); combo.getSelectionModel().clearSelection(); combo.setValue(null); combo.requestFocus(); reads = 0; });
        steps.add(() -> report("not editable, focused"));
        steps.add(() -> key(KeyCode.DOWN));
        steps.add(() -> report("not editable, after DOWN, closed"));
        steps.add(() -> key(KeyCode.DOWN));
        steps.add(() -> report("not editable, after another DOWN"));
        steps.add(() -> key(KeyCode.UP));
        steps.add(() -> report("not editable, after UP"));
        next();
    }
}
