// SPDX-License-Identifier: MIT
// JavaFX 21: what select(-1) leaves of the selected item and index of a ListView, after a real item, after an item that is not in the
// list, in both selection modes; and clearSelection(index) of the selected index.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.collections.FXCollections;
import javafx.scene.control.ListView;
import javafx.scene.control.SelectionMode;
import javafx.stage.Stage;
import java.util.function.Consumer;

public class SelectMinusOneLab extends Application {
    static void run(String name, SelectionMode mode, Consumer<ListView<String>> steps) {
        ListView<String> list = new ListView<>(FXCollections.observableArrayList("a", "b", "c", "d"));
        list.getSelectionModel().setSelectionMode(mode);
        steps.accept(list);
        var m = list.getSelectionModel();
        System.out.println(name + " (" + mode + ") -> index " + m.getSelectedIndex() + " item " + m.getSelectedItem() + " indices " + m.getSelectedIndices());
    }

    @Override
    public void start(Stage stage) {
        for (SelectionMode mode : SelectionMode.values()) {
            run("select(2), select(-1)", mode, l -> { l.getSelectionModel().select(2); l.getSelectionModel().select(-1); });
            run("select(\"zz\"), select(-1)", mode, l -> { l.getSelectionModel().select("zz"); l.getSelectionModel().select(-1); });
            run("select(1), select(\"zz\"), select(-1)", mode, l -> { l.getSelectionModel().select(1); l.getSelectionModel().select("zz"); l.getSelectionModel().select(-1); });
            run("select(2), clearSelection(2)", mode, l -> { l.getSelectionModel().select(2); l.getSelectionModel().clearSelection(2); });
            run("select(\"zz\"), clearSelection()", mode, l -> { l.getSelectionModel().select("zz"); l.getSelectionModel().clearSelection(); });
            run("select(\"zz\"), select(20)", mode, l -> { l.getSelectionModel().select("zz"); l.getSelectionModel().select(20); });
        }
        Platform.exit();
    }
}
