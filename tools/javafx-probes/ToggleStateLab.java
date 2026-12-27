// SPDX-License-Identifier: MIT
// JavaFX 21: what a CheckBox, a ToggleButton, a RadioButton and a CheckMenuItem's node answer to AccessibleAttribute.TOGGLE_STATE,
// SELECTED and INDETERMINATE in each state.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.AccessibleAttribute;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class ToggleStateLab extends Application {
    static void ask(String what, Node n) {
        System.out.println(what + " -> TOGGLE_STATE " + n.queryAccessibleAttribute(AccessibleAttribute.TOGGLE_STATE) + ", SELECTED "
                + n.queryAccessibleAttribute(AccessibleAttribute.SELECTED) + ", INDETERMINATE " + n.queryAccessibleAttribute(AccessibleAttribute.INDETERMINATE));
    }

    @Override
    public void start(Stage stage) {
        CheckBox c = new CheckBox("c");
        ToggleButton t = new ToggleButton("t");
        RadioButton r = new RadioButton("r");
        stage.setScene(new Scene(new VBox(c, t, r), 200, 200));
        stage.show();
        Platform.runLater(() -> {
            ask("check box unchecked", c);
            c.setSelected(true);
            ask("check box checked", c);
            c.setIndeterminate(true);
            ask("check box indeterminate", c);
            ask("toggle button unselected", t);
            t.setSelected(true);
            ask("toggle button selected", t);
            ask("radio button unselected", r);
            r.setSelected(true);
            ask("radio button selected", r);
            Platform.exit();
        });
    }
}
