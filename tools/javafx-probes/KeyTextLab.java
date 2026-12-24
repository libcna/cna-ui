import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.TextField;
import javafx.scene.input.KeyCode;
import javafx.scene.input.KeyEvent;
import javafx.scene.robot.Robot;
import javafx.stage.Stage;

/** What getText() and getCharacter() of key events tell for keys alone and with modifiers. */
public class KeyTextLab extends Application {
    static String show(String s) {
        StringBuilder b = new StringBuilder("\"");
        for (char c : s.toCharArray())
            b.append(c < 32 || c == 127 ? String.format("\\u%04x", (int) c) : String.valueOf(c));
        return b.append('"').toString();
    }
    @Override public void start(Stage stage) {
        TextField field = new TextField();
        stage.setScene(new Scene(field, 200, 40));
        stage.show();
        field.requestFocus();
        field.addEventFilter(KeyEvent.ANY, e -> {
            System.out.println("  " + e.getEventType() + " code " + e.getCode() + " text " + show(e.getText()) + " character " + show(e.getCharacter()));
            if (e.getCode() != KeyCode.SHIFT && e.getCode() != KeyCode.CONTROL && e.getCode() != KeyCode.ALT)
                e.consume();
        });
        Platform.runLater(() -> {
            Robot robot = new Robot();
            KeyCode[][] keys = {{KeyCode.A}, {KeyCode.SHIFT, KeyCode.A}, {KeyCode.DIGIT1}, {KeyCode.SHIFT, KeyCode.DIGIT1}, {KeyCode.SPACE}, {KeyCode.ENTER},
                {KeyCode.TAB}, {KeyCode.BACK_SPACE}, {KeyCode.ESCAPE}, {KeyCode.DELETE}, {KeyCode.F1}, {KeyCode.HOME}, {KeyCode.LEFT}, {KeyCode.CONTROL, KeyCode.A},
                {KeyCode.ALT, KeyCode.A}, {KeyCode.NUMPAD5}, {KeyCode.MINUS}, {KeyCode.SHIFT, KeyCode.MINUS}, {KeyCode.SLASH}, {KeyCode.SEMICOLON}};
            for (KeyCode[] combination : keys) {
                StringBuilder name = new StringBuilder();
                for (KeyCode k : combination) name.append(name.length() > 0 ? "+" : "").append(k.getName());
                System.out.println(name);
                for (KeyCode k : combination) robot.keyPress(k);
                for (int i = combination.length - 1; i >= 0; --i) robot.keyRelease(combination[i]);
            }
            Platform.runLater(Platform::exit);
        });
    }
}
