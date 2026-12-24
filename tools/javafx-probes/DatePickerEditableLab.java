// SPDX-License-Identifier: MIT
// What a DatePicker that is not editable shows: its sizes, its editor (shown, editable, focusable), what a click and
// typing do, and the same of a ComboBox for comparison.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.input.KeyCode;
import javafx.scene.input.KeyEvent;
import javafx.scene.input.MouseButton;
import javafx.scene.input.MouseEvent;
import javafx.scene.layout.HBox;
import javafx.stage.Stage;
import java.time.LocalDate;
import java.util.Locale;

public class DatePickerEditableLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }

    static void report(String name, DatePicker d) {
        TextField editor = d.getEditor();
        System.out.println(name + ": pref " + n(d.prefWidth(-1)) + " x " + n(d.prefHeight(-1)) + " min " + n(d.minWidth(-1)) + " width " + n(d.getWidth())
            + " | editor in scene " + (editor.getScene() != null) + " visible " + editor.isVisible() + " editable " + editor.isEditable()
            + " focusTraversable " + editor.isFocusTraversable() + " width " + n(editor.getWidth()) + " text '" + editor.getText() + "' prompt '" + editor.getPromptText() + "'"
            + " | focused " + d.isFocused() + " showing " + d.isShowing() + " value " + d.getValue() + " styleClass " + d.getStyleClass() + " pseudo " + d.getPseudoClassStates());
    }

    @Override
    public void start(Stage stage) {
        Locale.setDefault(Locale.US);
        DatePicker editable = new DatePicker(), fixed = new DatePicker(), dated = new DatePicker(LocalDate.of(2026, 12, 23));
        fixed.setEditable(false);
        dated.setEditable(false);
        fixed.setPromptText("mm/dd/yyyy");
        HBox root = new HBox(10, editable, fixed, dated);
        stage.setScene(new Scene(root));
        stage.show();
        report("editable", editable);
        report("not editable", fixed);
        report("not editable, dated", dated);
        // a click on the field of the one that is not editable
        Node field = fixed.getEditor();
        for (var type : new javafx.event.EventType[] {MouseEvent.MOUSE_PRESSED, MouseEvent.MOUSE_RELEASED, MouseEvent.MOUSE_CLICKED})
            field.fireEvent(new MouseEvent(type, 5, 5, 0, 0, MouseButton.PRIMARY, 1, false, false, false, false, true, false, false, false, false, false, null));
        report("not editable, after a click on its field", fixed);
        fixed.hide();
        fixed.requestFocus();
        fixed.fireEvent(new KeyEvent(KeyEvent.KEY_TYPED, "5", "", KeyCode.UNDEFINED, false, false, false, false));
        report("not editable, after typing", fixed);
        fixed.setEditable(true);
        report("made editable", fixed);
        for (DatePicker d : new DatePicker[] {editable, fixed}) {
            TextField e = d.getEditor();
            System.out.println("editor columns " + e.getPrefColumnCount() + " font " + e.getFont() + " pref " + n(e.prefWidth(-1)) + " padding " + e.getPadding()
                + " | picker font style '" + d.getStyle() + "'");
        }
        TextField plain = new TextField();
        root.getChildren().add(plain);
        root.applyCss();
        System.out.println("plain text field columns " + plain.getPrefColumnCount() + " font " + plain.getFont() + " pref " + n(plain.prefWidth(-1)) + " padding " + plain.getPadding());
        DatePicker styled = new DatePicker();
        styled.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        root.getChildren().add(styled);
        root.applyCss();
        root.layout();
        System.out.println("styled picker pref " + n(styled.prefWidth(-1)) + " editor font " + styled.getEditor().getFont() + " pref " + n(styled.getEditor().prefWidth(-1)));
        Platform.exit();
    }
}
