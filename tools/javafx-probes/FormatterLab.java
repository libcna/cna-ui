import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;
import javafx.util.converter.IntegerStringConverter;
import java.util.function.UnaryOperator;

/** Text formatters: what a filter sees and what its answers do; when a value is taken from the text. */
public class FormatterLab extends Application {
    static StringBuilder log = new StringBuilder();
    static TextField t;
    static String show(Object s) { return s == null ? "null" : s.toString(); }
    static void step(String name, Runnable action) {
        log.setLength(0);
        try { action.run(); } catch (Exception e) { log.append("!").append(e.getClass().getSimpleName()).append(' '); }
        Object value = t.getTextFormatter() == null ? "-" : t.getTextFormatter().getValue();
        System.out.println(name + ": '" + show(t.getText()) + "' anchor " + t.getAnchor() + " caret " + t.getCaretPosition() + " value " + show(value) + (log.length() == 0 ? "" : " | " + log.toString().trim()));
    }
    static String describe(TextFormatter.Change c) {
        return "change[" + (c.isAdded() ? "added " : "") + (c.isDeleted() ? "deleted " : "") + (c.isReplaced() ? "replaced " : "") + (c.isContentChange() ? "content " : "selection ") + "text '" + c.getText() + "' range " + c.getRangeStart() + "-" + c.getRangeEnd()
            + " old '" + c.getControlText() + "' new '" + c.getControlNewText() + "' anchor " + c.getControlAnchor() + "->" + c.getAnchor() + " caret " + c.getControlCaretPosition() + "->" + c.getCaretPosition() + " sel " + c.getSelection().getStart() + "-" + c.getSelection().getEnd() + "] ";
    }
    @Override public void start(Stage stage) {
        TextField watched = new TextField(), digits = new TextField(), upper = new TextField(), number = new TextField(), limited = new TextField(), other = new TextField();
        stage.setScene(new Scene(new VBox(watched, digits, upper, number, limited, other), 300, 300));
        stage.show();

        System.out.println("# what a filter sees");
        t = watched;
        watched.setTextFormatter(new TextFormatter<>(c -> { log.append(describe(c)); return c; }));
        step("setText", () -> t.setText("hello"));
        step("positionCaret(2)", () -> t.positionCaret(2));
        step("selectRange(1, 4)", () -> t.selectRange(1, 4));
        step("replaceSelection", () -> t.replaceSelection("EL"));
        step("insertText(0)", () -> t.insertText(0, ">"));
        step("deleteText(0, 2)", () -> t.deleteText(0, 2));
        step("appendText", () -> t.appendText("!"));
        step("selectAll", () -> t.selectAll());
        step("deselect", () -> t.deselect());
        step("deletePreviousChar", () -> t.deletePreviousChar());
        step("clear", () -> t.clear());
        step("same text", () -> { t.setText("x"); log.append("| "); t.setText("x"); });
        step("positionCaret same", () -> t.positionCaret(t.getCaretPosition()));
        step("undo", () -> t.undo());

        System.out.println("# a filter that takes digits only");
        t = digits;
        digits.setTextFormatter(new TextFormatter<>(c -> c.getControlNewText().matches("\\d*") ? c : null));
        step("setText(123)", () -> t.setText("123"));
        step("setText(12a)", () -> t.setText("12a"));
        step("appendText(4)", () -> t.appendText("4"));
        step("appendText(x)", () -> t.appendText("x"));
        step("insertText(1, 9z)", () -> t.insertText(1, "9z"));
        step("replaceText(0, 2, 77)", () -> t.replaceText(0, 2, "77"));
        step("selectRange then replaceSelection(b)", () -> { t.selectRange(0, 2); t.replaceSelection("b"); });
        step("paste letters", () -> { other.setText("ab1"); other.selectAll(); other.copy(); t.end(); t.paste(); });
        step("paste digits", () -> { other.setText("56"); other.selectAll(); other.copy(); t.paste(); });
        step("deleteText", () -> t.deleteText(0, 1));

        System.out.println("# a filter that changes the change");
        t = upper;
        upper.setTextFormatter(new TextFormatter<>(c -> { c.setText(c.getText().toUpperCase()); return c; }));
        step("setText(abc)", () -> t.setText("abc"));
        step("appendText(def)", () -> t.appendText("def"));
        step("insertText(0, xy)", () -> t.insertText(0, "xy"));
        t = limited;
        limited.setTextFormatter(new TextFormatter<>(c -> {
            if (c.isContentChange() && c.getControlNewText().length() > 5) {
                int room = 5 - (c.getControlText().length() - (c.getRangeEnd() - c.getRangeStart()));
                c.setText(c.getText().substring(0, Math.max(0, room)));
                log.append("cut ");
            }
            return c;
        }));
        step("setText(abcdefgh)", () -> t.setText("abcdefgh"));
        step("appendText(xyz)", () -> t.appendText("xyz"));
        step("deleteText(0, 2) appendText(12345)", () -> { t.deleteText(0, 2); t.appendText("12345"); });
        step("setRange in the filter", () -> {
            TextField f = new TextField("0123456789");
            f.setTextFormatter(new TextFormatter<>(c -> { if (c.isAdded()) { c.setRange(0, c.getControlText().length()); c.setCaretPosition(1); c.setAnchor(0); } return c; }));
            f.insertText(3, "Q");
            log.append("'").append(f.getText()).append("' ").append(f.getAnchor()).append(' ').append(f.getCaretPosition());
        });
        step("bad answers", () -> {
            TextField f = new TextField("abc");
            f.setTextFormatter(new TextFormatter<>(c -> { if (c.isAdded()) c.setRange(2, 1); return c; }));
            try { f.appendText("x"); log.append("no exception "); } catch (Exception e) { log.append(e.getClass().getSimpleName()).append(' '); }
            f.setTextFormatter(new TextFormatter<>(c -> { if (c.isAdded()) c.setRange(0, 99); return c; }));
            try { f.appendText("x"); log.append("no exception "); } catch (Exception e) { log.append(e.getClass().getSimpleName()).append(' '); }
            f.setTextFormatter(new TextFormatter<>(c -> { if (c.isAdded()) c.setCaretPosition(99); return c; }));
            try { f.appendText("x"); log.append("no exception "); } catch (Exception e) { log.append(e.getClass().getSimpleName()).append(' '); }
            log.append("'").append(f.getText()).append("'");
        });

        System.out.println("# a formatter with a value");
        t = number;
        TextFormatter<Integer> nf = new TextFormatter<>(new IntegerStringConverter(), 5);
        nf.valueProperty().addListener((o, a, b) -> log.append("value ").append(a).append("->").append(b).append(' '));
        number.textProperty().addListener((o, a, b) -> log.append("text '").append(a).append("'->'").append(b).append("' "));
        number.setOnAction(e -> log.append("action "));
        step("set the formatter", () -> number.setTextFormatter(nf));
        step("setText(42)", () -> t.setText("42"));
        step("commitValue", () -> t.commitValue());
        step("setValue(7)", () -> nf.setValue(7));
        step("typed 9, focus lost", () -> { t.requestFocus(); t.setText("9"); other.requestFocus(); });
        step("typed abc, commitValue", () -> { t.setText("abc"); t.commitValue(); });
        step("cancelEdit", () -> t.cancelEdit());
        step("typed 12, cancelEdit", () -> { t.setText("12"); t.cancelEdit(); });
        step("typed 13, action", () -> { t.setText("13"); t.fireEvent(new javafx.event.ActionEvent()); });
        step("setValue(null)", () -> nf.setValue(null));
        step("typed empty, commitValue", () -> { t.setText(""); t.commitValue(); });
        step("formatter to another field", () -> { try { other.setTextFormatter(nf); log.append("taken "); } catch (Exception e) { log.append(e.getClass().getSimpleName()).append(' '); } });
        step("remove the formatter", () -> t.setTextFormatter(null));
        step("now to another field", () -> { t = other; other.setTextFormatter(nf); });
        TextFormatter<String> identity = new TextFormatter<>(TextFormatter.IDENTITY_STRING_CONVERTER, "start");
        step("identity", () -> { TextField f = new TextField("before"); f.setTextFormatter(identity); log.append("'").append(f.getText()).append("' ").append(identity.getValue()).append(' '); f.setText("typed"); log.append(identity.getValue()).append(' '); f.commitValue(); log.append(identity.getValue()).append(' ').append(identity.getValueConverter() == TextFormatter.IDENTITY_STRING_CONVERTER).append(' ').append(identity.getFilter()); });
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
