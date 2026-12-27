// SPDX-License-Identifier: MIT
// JavaFX 21: the value and editor text of a Spinner through editing, commits of good and bad text, cancels, steps, wrapping and a
// new value factory.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.Spinner;
import javafx.scene.control.SpinnerValueFactory;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class SpinnerEditLab extends Application {
    static Spinner<Integer> s;

    static void st(String what, Runnable r) {
        try {
            r.run();
            s.getScene().getRoot().applyCss();
            s.getScene().getRoot().layout();
        } catch (Exception e) {
            System.out.println(what + " -> " + e.getClass().getSimpleName() + ": " + e.getMessage() + "; value " + s.getValue() + " editor [" + s.getEditor().getText() + "]");
            return;
        }
        System.out.println(what + " -> value " + s.getValue() + " editor [" + s.getEditor().getText() + "]");
    }

    @Override
    public void start(Stage stage) {
        s = new Spinner<>(0, 10, 5);
        stage.setScene(new Scene(new VBox(s), 300, 100));
        stage.show();
        Platform.runLater(() -> {
            st("made", () -> {});
            st("increment(3)", () -> s.increment(3));
            st("increment(5), past max", () -> s.increment(5));
            st("decrement(20)", () -> s.decrement(20));
            st("wrapAround, decrement()", () -> { s.getValueFactory().setWrapAround(true); s.decrement(); });
            st("increment()", () -> s.increment());
            st("increment(13)", () -> s.increment(13));
            st("decrement(25)", () -> s.decrement(25));
            st("editor text 7, not editable, commitValue()", () -> { s.getEditor().setText("7"); s.commitValue(); });
            st("setEditable(true), editor 8, commitValue()", () -> { s.setEditable(true); s.getEditor().setText("8"); s.commitValue(); });
            st("editor 42, commitValue()", () -> { s.getEditor().setText("42"); s.commitValue(); });
            st("editor -3, commitValue()", () -> { s.getEditor().setText("-3"); s.commitValue(); });
            st("editor abc, commitValue()", () -> { s.getEditor().setText("abc"); s.commitValue(); });
            st("editor 6, cancelEdit()", () -> { s.getEditor().setText("6"); s.cancelEdit(); });
            st("editor empty, commitValue()", () -> { s.getEditor().setText(""); s.commitValue(); });
            st("getValueFactory().setValue(4)", () -> s.getValueFactory().setValue(4));
            st("setValueFactory(1..3, 2)", () -> s.setValueFactory(new SpinnerValueFactory.IntegerSpinnerValueFactory(1, 3, 2)));
            st("setMax(1) on the factory", () -> ((SpinnerValueFactory.IntegerSpinnerValueFactory) s.getValueFactory()).setMax(1));
            st("setMin(5) on the factory", () -> ((SpinnerValueFactory.IntegerSpinnerValueFactory) s.getValueFactory()).setMin(5));
            st("setValueFactory(null)", () -> s.setValueFactory(null));
            st("increment() without a factory", () -> s.increment());
            Platform.exit();
        });
    }
}
