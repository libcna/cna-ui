import javafx.application.Application;
import javafx.application.Platform;
import javafx.event.Event;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.input.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class ProbeContextAccel extends Application {
    @Override
    public void start(Stage stage) {
        Button a = new Button("a"), b = new Button("b");
        MenuItem item = new MenuItem("Copy");
        item.setAccelerator(new KeyCodeCombination(KeyCode.C, KeyCombination.SHORTCUT_DOWN));
        item.setOnAction(e -> System.out.println("  fired"));
        ContextMenu menu = new ContextMenu(item);
        System.out.println("before scene");
        a.setContextMenu(menu);
        VBox box = new VBox(a, b);
        Scene scene = new Scene(box, 200, 100);
        System.out.println("in scene, not shown: " + scene.getAccelerators().size());
        stage.setScene(scene);
        stage.show();
        Platform.runLater(() -> {
            System.out.println("shown: " + scene.getAccelerators().keySet());
            b.requestFocus();
            System.out.println("key with focus on the other button:");
            Event.fireEvent(b, new KeyEvent(KeyEvent.KEY_PRESSED, "", "", KeyCode.C, false, true, false, false));
            item.setDisable(true);
            System.out.println("disabled item:");
            Event.fireEvent(b, new KeyEvent(KeyEvent.KEY_PRESSED, "", "", KeyCode.C, false, true, false, false));
            item.setDisable(false);
            MenuItem second = new MenuItem("Second");
            second.setOnAction(e -> System.out.println("  second fired"));
            second.setAccelerator(new KeyCodeCombination(KeyCode.D, KeyCombination.SHORTCUT_DOWN));
            menu.getItems().add(second);
            System.out.println("item added later: " + scene.getAccelerators().size());
            item.setAccelerator(new KeyCodeCombination(KeyCode.E, KeyCombination.SHORTCUT_DOWN));
            System.out.println("accelerator changed: " + scene.getAccelerators().keySet());
            Menu sub = new Menu("Sub");
            MenuItem inner = new MenuItem("Inner");
            inner.setAccelerator(new KeyCodeCombination(KeyCode.F, KeyCombination.SHORTCUT_DOWN));
            sub.getItems().add(inner);
            menu.getItems().add(sub);
            System.out.println("submenu item: " + scene.getAccelerators().size());
            a.setContextMenu(null);
            System.out.println("menu taken away: " + scene.getAccelerators().size());
            a.setContextMenu(menu);
            System.out.println("menu back: " + scene.getAccelerators().size());
            box.getChildren().remove(a);
            System.out.println("control out of the scene: " + scene.getAccelerators().size());
            box.getChildren().add(a);
            System.out.println("control back: " + scene.getAccelerators().size());
            a.setDisable(true);
            System.out.println("disabled control:");
            Event.fireEvent(b, new KeyEvent(KeyEvent.KEY_PRESSED, "", "", KeyCode.D, false, true, false, false));
            a.setDisable(false); a.setVisible(false);
            System.out.println("invisible control:");
            Event.fireEvent(b, new KeyEvent(KeyEvent.KEY_PRESSED, "", "", KeyCode.D, false, true, false, false));
            Platform.exit();
        });
    }
    public static void main(String[] args) { launch(args); }
}
