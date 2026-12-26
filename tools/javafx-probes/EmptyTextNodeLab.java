// SPDX-License-Identifier: MIT
// Whether a labelled control of JavaFX 21 holds its text node when its text is empty or null: a label, a button with and
// without a graphic, a check box, and a label whose text is emptied after it was shown.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.Button;
import javafx.scene.control.CheckBox;
import javafx.scene.control.Label;
import javafx.scene.control.Labeled;
import javafx.scene.layout.VBox;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;

public class EmptyTextNodeLab extends Application {
    static void show(String name, Labeled l) {
        StringBuilder s = new StringBuilder(name + ":");
        for (Node child : l.getChildrenUnmodifiable())
            s.append(" ").append(child.getClass().getSimpleName()).append(child.getStyleClass());
        System.out.println(s);
    }

    @Override
    public void start(Stage stage) {
        Label empty = new Label("");
        Label nul = new Label(null);
        Button graphic = new Button("", new Rectangle(8, 8));
        Button plain = new Button("");
        CheckBox check = new CheckBox("");
        Label later = new Label("text");
        stage.setScene(new Scene(new VBox(empty, nul, graphic, plain, check, later)));
        stage.show();
        Platform.runLater(() -> {
            show("empty label", empty);
            show("null label", nul);
            show("button with graphic", graphic);
            show("plain button", plain);
            show("check box", check);
            show("label before", later);
            later.setText("");
            later.applyCss();
            later.layout();
            show("label emptied", later);
            Platform.exit();
        });
    }
}
