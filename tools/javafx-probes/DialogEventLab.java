// SPDX-License-Identifier: MIT
// JavaFX 21: the order of the DialogEvent of a dialog closed by one of its buttons, and of one whose close request is consumed.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.control.Button;
import javafx.scene.control.ButtonType;
import javafx.scene.control.Dialog;
import javafx.scene.control.DialogEvent;
import javafx.stage.Stage;

public class DialogEventLab extends Application {
    static Dialog<String> make(String name, boolean consume, Runnable then) {
        Dialog<String> d = new Dialog<>();
        d.getDialogPane().getButtonTypes().addAll(ButtonType.OK, ButtonType.CANCEL);
        d.setResultConverter(b -> b == ButtonType.OK ? "ok" : null);
        StringBuilder log = new StringBuilder(name + ":");
        for (var type : java.util.List.of(DialogEvent.DIALOG_SHOWING, DialogEvent.DIALOG_SHOWN, DialogEvent.DIALOG_HIDING, DialogEvent.DIALOG_HIDDEN, DialogEvent.DIALOG_CLOSE_REQUEST))
            d.addEventHandler(type, e -> {
                log.append(" ").append(e.getEventType()).append("(result ").append(d.getResult()).append(", showing ").append(d.isShowing()).append(")");
                if (consume && e.getEventType() == DialogEvent.DIALOG_CLOSE_REQUEST) e.consume();
            });
        d.setOnShown(e -> Platform.runLater(() -> {
            ((Button) d.getDialogPane().lookupButton(ButtonType.OK)).fire();
            Platform.runLater(() -> {
                System.out.println(log + "  -> showing after " + d.isShowing() + ", result " + d.getResult());
                if (d.isShowing()) d.getDialogPane().getScene().getWindow().hide();
                then.run();
            });
        }));
        return d;
    }

    @Override
    public void start(Stage stage) {
        stage.show();
        make("closed by OK", false, () -> make("close request consumed", true, Platform::exit).show()).show();
    }
}
