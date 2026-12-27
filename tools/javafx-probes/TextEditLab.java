// SPDX-License-Identifier: MIT
// JavaFX 21: text, caret, anchor and selection of a TextField through the editing methods of TextInputControl, step by step.

import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.TextField;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class TextEditLab extends Application {
    static TextField f;

    static void s(String what, Runnable r) {
        try {
            r.run();
        } catch (Exception e) {
            System.out.println(what + " -> " + e.getClass().getSimpleName() + ": " + e.getMessage());
            return;
        }
        System.out.println(what + " -> [" + f.getText() + "] caret " + f.getCaretPosition() + " anchor " + f.getAnchor() + " selection " + f.getSelection()
                + " [" + f.getSelectedText() + "] undo " + f.isUndoable() + " redo " + f.isRedoable());
    }

    @Override
    public void start(Stage stage) {
        f = new TextField("hello brave new world");
        stage.setScene(new Scene(new VBox(f), 400, 100));
        stage.show();
        Platform.runLater(() -> {
            s("made", () -> {});
            s("selectRange(6, 11)", () -> f.selectRange(6, 11));
            s("selectRange(11, 6)", () -> f.selectRange(11, 6));
            s("replaceSelection(\"bold\")", () -> f.replaceSelection("bold"));
            s("undo()", () -> f.undo());
            s("redo()", () -> f.redo());
            s("positionCaret(3)", () -> f.positionCaret(3));
            s("selectPositionCaret(8)", () -> f.selectPositionCaret(8));
            s("extendSelection(1)", () -> f.extendSelection(1));
            s("deleteText(0, 2)", () -> f.deleteText(0, 2));
            s("deletePreviousChar()", () -> f.deletePreviousChar());
            s("deleteNextChar()", () -> f.deleteNextChar());
            s("end(), backward()", () -> { f.end(); f.backward(); });
            s("previousWord()", () -> f.previousWord());
            s("previousWord()", () -> f.previousWord());
            s("nextWord()", () -> f.nextWord());
            s("endOfNextWord()", () -> f.endOfNextWord());
            s("selectPreviousWord()", () -> f.selectPreviousWord());
            s("selectHome()", () -> f.selectHome());
            s("selectEnd()", () -> f.selectEnd());
            s("deselect()", () -> f.deselect());
            s("insertText(0, \">> \")", () -> f.insertText(0, ">> "));
            s("appendText(\"!\")", () -> f.appendText("!"));
            s("replaceText(0, 3, \"\")", () -> f.replaceText(0, 3, ""));
            s("selectRange(-5, 100)", () -> f.selectRange(-5, 100));
            s("positionCaret(100)", () -> f.positionCaret(100));
            s("deleteText(5, 2)", () -> f.deleteText(5, 2));
            s("selectAll(), clear()", () -> { f.selectAll(); f.clear(); });
            s("undo()", () -> f.undo());
            s("undo(), undo()", () -> { f.undo(); f.undo(); });
            s("setText(\"a b\")", () -> f.setText("a b"));
            s("undo()", () -> f.undo());
            s("selectNextWord()", () -> { f.home(); f.selectNextWord(); });
            s("selectEndOfNextWord()", () -> f.selectEndOfNextWord());
            s("selectBackward()", () -> f.selectBackward());
            s("selectForward(), selectForward()", () -> { f.selectForward(); f.selectForward(); });
            Platform.exit();
        });
    }
}
