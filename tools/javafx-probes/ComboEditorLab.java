// SPDX-License-Identifier: MIT
// JavaFX 21: the editor text of a ComboBox as it becomes editable and stops being so, and new item lists of a ComboBox and a
// ChoiceBox whose value is or is not selected.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.collections.FXCollections;
import javafx.scene.Scene;
import javafx.scene.control.ChoiceBox;
import javafx.scene.control.ComboBox;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class ComboEditorLab extends Application {
    static VBox root = new VBox();

    static void lay() {
        root.applyCss();
        root.layout();
    }

    @Override
    public void start(Stage stage) {
        stage.setScene(new Scene(root, 300, 200));
        stage.show();
        Platform.runLater(() -> {
            ComboBox<String> c = new ComboBox<>(FXCollections.observableArrayList("a", "b", "c"));
            root.getChildren().setAll(c);
            c.setValue("b");
            lay();
            System.out.println("value b, not editable -> editor [" + c.getEditor().getText() + "]");
            c.setEditable(true);
            lay();
            System.out.println("setEditable(true) -> editor [" + c.getEditor().getText() + "]");
            c.setValue("c");
            lay();
            System.out.println("setValue(c) -> editor [" + c.getEditor().getText() + "]");
            c.setEditable(false);
            c.setValue("a");
            lay();
            System.out.println("setEditable(false), setValue(a) -> editor [" + c.getEditor().getText() + "]");
            c.setEditable(true);
            lay();
            System.out.println("setEditable(true) again -> editor [" + c.getEditor().getText() + "]");
            ComboBox<String> d = new ComboBox<>(FXCollections.observableArrayList("a", "b", "c"));
            d.setEditable(true);
            d.setValue("b");
            System.out.println("not shown, editable, setValue(b) -> editor [" + d.getEditor().getText() + "]");
            ComboBox<String> e = new ComboBox<>(FXCollections.observableArrayList("a", "b", "c"));
            ChoiceBox<String> h = new ChoiceBox<>(FXCollections.observableArrayList("a", "b", "c"));
            root.getChildren().setAll(e, h);
            e.setValue("zz");
            h.setValue("zz");
            e.setItems(FXCollections.observableArrayList("q", "r"));
            h.setItems(FXCollections.observableArrayList("q", "r"));
            lay();
            System.out.println("value zz not an item, setItems(q, r) -> combo " + e.getValue() + " " + e.getSelectionModel().getSelectedIndex() + "; choice " + h.getValue() + " "
                    + h.getSelectionModel().getSelectedIndex());
            e.setValue("zz");
            h.setValue("zz");
            e.setItems(FXCollections.observableArrayList("zz", "r"));
            h.setItems(FXCollections.observableArrayList("zz", "r"));
            lay();
            System.out.println("value zz not an item, setItems(zz, r) -> combo " + e.getValue() + " " + e.getSelectionModel().getSelectedIndex() + "; choice " + h.getValue() + " "
                    + h.getSelectionModel().getSelectedIndex());
            Platform.exit();
        });
    }
}
