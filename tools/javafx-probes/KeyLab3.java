import javafx.application.Application;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class KeyLab3 extends Application {
    static void log(String text) { System.out.println(text); }
    static MenuItem item(String text) { MenuItem item = new MenuItem(text); item.setOnAction(e -> log(text.replace("_", "") + " fired")); return item; }
    @Override
    public void start(Stage stage) {
        Menu recent = new Menu("_Recent", null, item("r1"), item("r2"));
        Menu file = new Menu("_File", null, item("_New"), item("_Open"), recent);
        Menu edit = new Menu("_Edit", null, item("_Copy"), item("_Paste"));
        MenuBar bar = new MenuBar(file, edit);
        for (Menu menu : new Menu[] {file, edit, recent})
            menu.showingProperty().addListener((o, x, y) -> log(menu.getText().replace("_", "") + " showing " + y));
        TextField field = new TextField("text");
        field.setOnAction(e -> log("field action"));
        TextField plain = new TextField("plain");
        Button ok = new Button("OK"), cancel = new Button("Cancel"), other = new Button("_Other");
        ok.setDefaultButton(true);
        cancel.setCancelButton(true);
        ok.setOnAction(e -> log("ok fired"));
        cancel.setOnAction(e -> log("cancel fired"));
        other.setOnAction(e -> log("other fired"));
        TextArea area = new TextArea("area");
        area.setPrefRowCount(2);
        VBox box = new VBox(4, bar, field, plain, area, ok, cancel, other);
        stage.setTitle("KeyLab3");
        stage.setScene(new Scene(box, 300, 320));
        stage.show();
        stage.getScene().focusOwnerProperty().addListener((o, was, is) -> log("focus " + (is == null ? "null" : is instanceof Labeled l ? l.getText() : is instanceof TextInputControl t ? t.getText() : is.getClass().getSimpleName())));
        javafx.scene.Node[] targets = {field, plain, area, other, field};
        String[] names = {"field", "plain", "area", "other", "menus"};
        int[] next = {0};
        stage.getScene().addEventFilter(javafx.scene.input.KeyEvent.KEY_PRESSED, e -> {
            if (e.getCode() == javafx.scene.input.KeyCode.F12)
                log("--");
            if (e.getCode() == javafx.scene.input.KeyCode.F11) {
                log("== " + names[next[0]]);
                targets[next[0]++].requestFocus();
                e.consume();
            }
        });
    }
    public static void main(String[] args) { launch(args); }
}
