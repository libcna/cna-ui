// SPDX-License-Identifier: MIT
// JavaFX 21: when a TextField selects its text on gaining focus: as the first focus of a scene, through requestFocus(), and through
// focus traversal with Tab.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.Button;
import javafx.scene.control.TextField;
import javafx.scene.input.KeyCode;
import javafx.scene.layout.VBox;
import javafx.scene.robot.Robot;
import javafx.stage.Stage;

public class FocusSelectLab extends Application {
    static void p(String what, TextField f) {
        System.out.println(what + " -> focused " + f.isFocused() + ", caret " + f.getCaretPosition() + ", selection " + f.getSelection());
    }

    @Override
    public void start(Stage stage) {
        TextField f = new TextField("hello world");
        Button b = new Button("b");
        TextField g = new TextField("second field");
        stage.setScene(new Scene(new VBox(f, b, g), 300, 200));
        stage.show();
        Platform.runLater(() -> {
            p("first focus of the scene", f);
            b.requestFocus();
            p("button focused", f);
            f.requestFocus();
            p("requestFocus() back", f);
            g.positionCaret(3);
            g.requestFocus();
            p("other field requestFocus()", g);
            b.requestFocus();
            Robot robot = new Robot();
            robot.keyPress(KeyCode.TAB);
            robot.keyRelease(KeyCode.TAB);
            Platform.runLater(() -> {
                p("Tab from the button", g);
                Platform.runLater(() -> {
                    g.positionCaret(2);
                    f.requestFocus();
                    g.requestFocus();
                    p("caret 2, away and back", g);
                    Platform.exit();
                });
            });
        });
    }
}
