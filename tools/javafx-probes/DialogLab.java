import java.util.*;
import javafx.application.Application;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.control.ButtonBar.ButtonData;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class DialogLab extends Application {
    static void log(String text) { System.out.println(text); }
    static String name(ButtonType type) { return type == null ? "null" : type.getText() + "(" + type.getButtonData() + ")"; }
    Dialog<?> current;
    @Override
    public void start(Stage stage) {
        List<java.util.function.Supplier<Dialog<?>>> makers = new ArrayList<>();
        List<String> names = new ArrayList<>();
        for (Alert.AlertType type : Alert.AlertType.values()) { makers.add(() -> new Alert(type, "text")); names.add("Alert " + type); }
        makers.add(() -> new Alert(Alert.AlertType.CONFIRMATION, "text", ButtonType.YES, ButtonType.NO)); names.add("YES NO");
        makers.add(() -> new Alert(Alert.AlertType.CONFIRMATION, "text", ButtonType.YES, ButtonType.NO, ButtonType.CANCEL)); names.add("YES NO CANCEL");
        makers.add(() -> new Alert(Alert.AlertType.NONE, "text", ButtonType.CLOSE, ButtonType.APPLY, ButtonType.FINISH, ButtonType.NEXT, ButtonType.PREVIOUS, ButtonType.OK, ButtonType.CANCEL, ButtonType.YES, ButtonType.NO)); names.add("all");
        makers.add(() -> new Alert(Alert.AlertType.NONE, "text", new ButtonType("Mine"), new ButtonType("Left", ButtonData.LEFT), new ButtonType("Help", ButtonData.HELP), new ButtonType("Other", ButtonData.OTHER))); names.add("own");
        makers.add(() -> new TextInputDialog("initial")); names.add("TextInputDialog");
        makers.add(() -> new ChoiceDialog<>("b", "a", "b", "c")); names.add("ChoiceDialog");
        makers.add(() -> { Dialog<String> d = new Dialog<>(); d.setContentText("plain"); return d; }); names.add("Dialog without buttons");
        makers.add(() -> { Dialog<String> d = new Dialog<>(); d.getDialogPane().getButtonTypes().add(ButtonType.OK); d.setResultConverter(b -> "converted " + name(b)); return d; }); names.add("Dialog with a converter");
        int[] next = {0};
        Button button = new Button("b");
        stage.setTitle("DialogLab");
        stage.setScene(new Scene(new VBox(button), 200, 100));
        stage.show();
        Runnable open = () -> {
            if (next[0] >= makers.size()) { log("no more"); return; }
            String label = names.get(next[0]);
            Dialog<?> dialog = makers.get(next[0]).get();
            current = dialog;
            dialog.initOwner(stage);
            StringBuilder buttons = new StringBuilder();
            dialog.setOnShown(e -> {
                javafx.scene.Scene own = dialog.getDialogPane().getScene();
                own.addEventFilter(javafx.scene.input.KeyEvent.KEY_PRESSED, k -> {
                    if (k.getCode() == javafx.scene.input.KeyCode.F9) { log("   still showing, window hidden"); own.getWindow().hide(); k.consume(); } });
                Node bar = dialog.getDialogPane().lookup(".button-bar");
                List<Button> found = new ArrayList<>();
                if (bar != null) for (Node n : bar.lookupAll(".button")) found.add((Button) n);
                found.sort(Comparator.comparingDouble(b -> b.localToScene(0, 0).getX()));
                for (Button b : found) buttons.append(b.getText() + (b.isDefaultButton() ? "*" : "") + (b.isCancelButton() ? "^" : "") + " ");
                log("== " + label + ": buttons [" + buttons.toString().trim() + "] title '" + dialog.getTitle() + "' header '" + dialog.getHeaderText() + "' focus " + (dialog.getDialogPane().getScene().getFocusOwner() instanceof Labeled l ? l.getText() : String.valueOf(dialog.getDialogPane().getScene().getFocusOwner() == null ? null : dialog.getDialogPane().getScene().getFocusOwner().getClass().getSimpleName())));
            });
            dialog.setOnHidden(e -> log("   result " + (dialog.getResult() instanceof ButtonType t ? name(t) : String.valueOf(dialog.getResult()))));
            dialog.show();
        };
        stage.getScene().addEventFilter(javafx.scene.input.KeyEvent.KEY_PRESSED, e -> {
            if (e.getCode() == javafx.scene.input.KeyCode.F11) { open.run(); e.consume(); }
            if (e.getCode() == javafx.scene.input.KeyCode.F10) { next[0]++; e.consume(); }
            if (e.getCode() == javafx.scene.input.KeyCode.F9) { if (current != null && current.isShowing()) { log("   still showing, closed by close()"); current.close(); } e.consume(); }
        });
    }
    public static void main(String[] args) { launch(args); }
}
