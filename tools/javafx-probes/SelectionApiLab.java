// SPDX-License-Identifier: MIT
// JavaFX 21: a sequence of calls on the MultipleSelectionModel and FocusModel of a ListView of ten items, in MULTIPLE mode, with the
// selected index, item, indices and focused index after each.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.collections.FXCollections;
import javafx.scene.control.ListView;
import javafx.scene.control.MultipleSelectionModel;
import javafx.scene.control.SelectionMode;
import javafx.stage.Stage;

public class SelectionApiLab extends Application {
    static ListView<String> list;

    static void step(String what, Runnable r) {
        try {
            r.run();
        } catch (Exception e) {
            System.out.println(what + " -> " + e.getClass().getSimpleName());
            return;
        }
        MultipleSelectionModel<String> m = list.getSelectionModel();
        System.out.println(what + " -> index " + m.getSelectedIndex() + " item " + m.getSelectedItem() + " indices " + m.getSelectedIndices() + " focus "
                + list.getFocusModel().getFocusedIndex() + " empty " + m.isEmpty());
    }

    @Override
    public void start(Stage stage) {
        list = new ListView<>(FXCollections.observableArrayList("a", "b", "c", "d", "e", "f", "g", "h", "i", "j"));
        var m = list.getSelectionModel();
        var f = list.getFocusModel();
        m.setSelectionMode(SelectionMode.MULTIPLE);
        step("start", () -> {});
        step("select(3)", () -> m.select(3));
        step("select(5)", () -> m.select(5));
        step("selectRange(7, 9)", () -> m.selectRange(7, 9));
        step("selectRange(2, 0)", () -> m.selectRange(2, 0));
        step("clearSelection(5)", () -> m.clearSelection(5));
        step("clearSelection(8)", () -> m.clearSelection(8));
        step("selectIndices(4, 12, -1, 6)", () -> m.selectIndices(4, 12, -1, 6));
        step("selectNext()", () -> m.selectNext());
        step("selectPrevious()", () -> m.selectPrevious());
        step("clearAndSelect(9)", () -> m.clearAndSelect(9));
        step("selectNext() at the end", () -> m.selectNext());
        step("selectFirst()", () -> m.selectFirst());
        step("selectLast()", () -> m.selectLast());
        step("select(\"e\")", () -> m.select("e"));
        step("select(\"zz\")", () -> m.select("zz"));
        step("select(-1)", () -> m.select(-1));
        step("select(20)", () -> m.select(20));
        step("focus(2)", () -> f.focus(2));
        step("focusNext()", () -> f.focusNext());
        step("focusPrevious()", () -> f.focusPrevious());
        step("focus(50)", () -> f.focus(50));
        step("selectAll()", () -> m.selectAll());
        step("isSelected(4) " + m.isSelected(4), () -> {});
        step("clearSelection()", () -> m.clearSelection());
        step("setSelectionMode(SINGLE) after selectIndices(1, 2)", () -> { m.setSelectionMode(SelectionMode.MULTIPLE); m.selectIndices(1, 2); m.setSelectionMode(SelectionMode.SINGLE); });
        step("SINGLE selectRange(4, 7)", () -> m.selectRange(4, 7));
        step("SINGLE selectAll()", () -> m.selectAll());
        Platform.exit();
    }
}
