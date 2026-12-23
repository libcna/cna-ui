import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

/** What the editing methods of text inputs do: text, anchor, caret and what is reported, step by step. */
public class TextLab extends Application {
    static StringBuilder log = new StringBuilder();
    static TextInputControl t;
    static String show(String s) { return s == null ? "null" : s.replace("\n", "\\n"); }
    static void step(String name, Runnable action) {
        log.setLength(0);
        try { action.run(); } catch (Exception e) { log.append("!").append(e.getClass().getSimpleName()).append(' '); }
        System.out.println(name + ": '" + show(t.getText()) + "' anchor " + t.getAnchor() + " caret " + t.getCaretPosition() + " selected '" + show(t.getSelectedText()) + "' " + t.getSelection().getStart() + "-" + t.getSelection().getEnd() + " length " + t.getLength() + (log.length() == 0 ? "" : " | " + log.toString().trim()));
    }
    static void watch(TextInputControl c) {
        c.textProperty().addListener((o, a, b) -> log.append("text '").append(show(a)).append("'->'").append(show(b)).append("' "));
        c.caretPositionProperty().addListener((o, a, b) -> log.append("caret ").append(a).append("->").append(b).append(' '));
        c.anchorProperty().addListener((o, a, b) -> log.append("anchor ").append(a).append("->").append(b).append(' '));
        c.selectedTextProperty().addListener((o, a, b) -> log.append("selected '").append(show(a)).append("'->'").append(show(b)).append("' "));
    }
    static void script(String section) {
        System.out.println("# " + section);
        step("setText", () -> t.setText("one two  three.four"));
        step("positionCaret(5)", () -> t.positionCaret(5));
        step("selectRange(2, 6)", () -> t.selectRange(2, 6));
        step("selectRange(6, 2)", () -> t.selectRange(6, 2));
        step("selectRange(-3, 99)", () -> t.selectRange(-3, 99));
        step("deselect", () -> t.deselect());
        step("selectAll", () -> t.selectAll());
        step("positionCaret(99)", () -> t.positionCaret(99));
        step("positionCaret(-1)", () -> t.positionCaret(-1));
        step("selectPositionCaret(4)", () -> t.selectPositionCaret(4));
        step("extendSelection(7)", () -> t.extendSelection(7));
        step("extendSelection(1)", () -> t.extendSelection(1));
        step("forward", () -> t.forward());
        step("backward", () -> t.backward());
        step("home", () -> t.home());
        step("end", () -> t.end());
        step("selectHome", () -> t.selectHome());
        step("selectEnd", () -> t.selectEnd());
        step("positionCaret(3) selectForward", () -> { t.positionCaret(3); t.selectForward(); });
        step("selectForward", () -> t.selectForward());
        step("selectBackward", () -> t.selectBackward());
        step("selectBackward", () -> t.selectBackward());
        step("selectBackward", () -> t.selectBackward());
        step("forward after a selection", () -> { t.selectRange(2, 6); t.forward(); });
        step("backward after a selection", () -> { t.selectRange(2, 6); t.backward(); });
        step("home nextWord", () -> { t.home(); t.nextWord(); });
        step("nextWord", () -> t.nextWord());
        step("nextWord", () -> t.nextWord());
        step("nextWord", () -> t.nextWord());
        step("nextWord", () -> t.nextWord());
        step("nextWord at the end", () -> t.nextWord());
        step("previousWord", () -> t.previousWord());
        step("previousWord", () -> t.previousWord());
        step("previousWord", () -> t.previousWord());
        step("previousWord", () -> t.previousWord());
        step("previousWord", () -> t.previousWord());
        step("previousWord at the start", () -> t.previousWord());
        step("endOfNextWord", () -> t.endOfNextWord());
        step("endOfNextWord", () -> t.endOfNextWord());
        step("endOfNextWord", () -> t.endOfNextWord());
        step("endOfNextWord", () -> t.endOfNextWord());
        step("endOfNextWord", () -> t.endOfNextWord());
        step("home selectNextWord", () -> { t.home(); t.selectNextWord(); });
        step("selectNextWord", () -> t.selectNextWord());
        step("selectPreviousWord", () -> t.selectPreviousWord());
        step("selectEndOfNextWord", () -> t.selectEndOfNextWord());
        step("positionCaret(5) insertText", () -> { t.positionCaret(5); t.insertText(5, "X"); });
        step("insertText(0)", () -> t.insertText(0, "<<"));
        step("insertText at the end", () -> t.insertText(t.getLength(), ">>"));
        step("insertText(99)", () -> t.insertText(99, "!"));
        step("appendText", () -> t.appendText("+app"));
        step("deleteText(0, 2)", () -> t.deleteText(0, 2));
        step("deleteText(3, 1)", () -> t.deleteText(3, 1));
        step("deleteText(5, 99)", () -> t.deleteText(5, 99));
        step("setText again", () -> t.setText("one two  three.four"));
        step("replaceText(4, 7, TWO)", () -> t.replaceText(4, 7, "TWO"));
        step("replaceText(0, 0, a)", () -> t.replaceText(0, 0, "a"));
        step("replaceText(7, 3, x)", () -> t.replaceText(7, 3, "x"));
        step("selectRange(1, 4) replaceSelection", () -> { t.selectRange(1, 4); t.replaceSelection("[]"); });
        step("replaceSelection without one", () -> t.replaceSelection("**"));
        step("selectRange(2, 5) replaceSelection(empty)", () -> { t.selectRange(2, 5); t.replaceSelection(""); });
        step("setText keeps", () -> { t.selectRange(2, 5); t.setText("short"); });
        step("setText(null)", () -> t.setText(null));
        step("setText(abc def)", () -> t.setText("abc def"));
        step("end deletePreviousChar", () -> { t.end(); log.append(t.deletePreviousChar()).append(' '); });
        step("home deletePreviousChar", () -> { t.home(); log.append(t.deletePreviousChar()).append(' '); });
        step("deleteNextChar", () -> log.append(t.deleteNextChar()).append(' '));
        step("end deleteNextChar", () -> { t.end(); log.append(t.deleteNextChar()).append(' '); });
        step("selection deletePreviousChar", () -> { t.selectRange(1, 3); log.append(t.deletePreviousChar()).append(' '); });
        step("selection deleteNextChar", () -> { t.setText("abc def"); t.selectRange(1, 3); log.append(t.deleteNextChar()).append(' '); });
        step("clear", () -> t.clear());
        step("on empty", () -> { t.forward(); t.backward(); t.nextWord(); t.previousWord(); t.selectAll(); log.append(t.deletePreviousChar()).append(' ').append(t.deleteNextChar()).append(' '); });
        step("setText(hello world)", () -> t.setText("hello world"));
        step("selectAll copy clear paste", () -> { t.selectAll(); t.copy(); t.clear(); t.paste(); });
        step("selectRange(0, 5) cut", () -> { t.selectRange(0, 5); t.cut(); });
        step("paste at the end", () -> { t.end(); t.paste(); });
        step("paste over a selection", () -> { t.selectRange(0, 6); t.paste(); });
        step("undo", () -> t.undo());
        step("undo", () -> t.undo());
        step("redo", () -> t.redo());
        step("can", () -> log.append(t.isUndoable()).append(' ').append(t.isRedoable()).append(' '));
        step("getText(1, 4)", () -> log.append("'").append(t.getText(1, 4)).append("' "));
        step("getText(4, 1)", () -> log.append("'").append(t.getText(4, 1)).append("' "));
        step("getText(0, 99)", () -> log.append("'").append(t.getText(0, 99)).append("' "));
        step("not editable", () -> { t.setEditable(false); t.appendText("X"); t.replaceSelection("Y"); t.setText("set anyway"); t.setEditable(true); });
    }
    @Override public void start(Stage stage) {
        TextField field = new TextField();
        TextArea area = new TextArea();
        stage.setScene(new Scene(new VBox(field, area), 300, 300));
        stage.show();
        t = field; watch(t); script("text field");
        t = area; watch(t); script("text area");
        System.out.println("# text area, lines");
        step("setText", () -> t.setText("first line\nsecond\n\nfourth line"));
        step("positionCaret(13)", () -> t.positionCaret(13));
        step("home", () -> t.home());
        step("end", () -> t.end());
        step("nextWord over the line end", () -> { t.positionCaret(8); t.nextWord(); });
        step("nextWord", () -> t.nextWord());
        step("nextWord", () -> t.nextWord());
        step("previousWord", () -> t.previousWord());
        step("selectAll", () -> t.selectAll());
        step("paragraphs", () -> log.append(area.getParagraphs().size()).append(' ').append(area.getParagraphs()));
        step("appendText with a line", () -> t.appendText("\nfifth"));
        step("paragraphs", () -> log.append(area.getParagraphs().size()));
        step("field takes no line", () -> { t = field; t.setText("a\nb\tc"); });
        step("field insertText with a line", () -> t.insertText(1, "x\ny"));
        step("field paste with a line", () -> { t = area; t.setText("p\nq"); t.selectAll(); t.copy(); t = field; t.clear(); t.paste(); });
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
