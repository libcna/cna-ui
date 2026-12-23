import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Scene;
import javafx.scene.control.Button;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class FocusOrderLab extends Application {
    @Override public void start(Stage stage) {
        Button one = new Button("1"), two = new Button("2"), three = new Button("3");
        one.setId("one"); two.setId("two"); three.setId("three");
        VBox root = new VBox(one, two, three);
        Scene scene = new Scene(root, 200, 200);
        for (Button b : new Button[] {one, two, three})
            b.focusedProperty().addListener((o, x, y) -> System.out.println(b.getId() + ".focused=" + y + " while owner " + (scene.getFocusOwner() == null ? "null" : scene.getFocusOwner().getId()) + " one " + one.isFocused() + " two " + two.isFocused() + " within root " + root.isFocusWithin()));
        scene.focusOwnerProperty().addListener((o, x, y) -> System.out.println("owner " + (x == null ? "null" : x.getId()) + "->" + (y == null ? "null" : y.getId()) + " while one " + one.isFocused() + " two " + two.isFocused()));
        root.focusWithinProperty().addListener((o, x, y) -> System.out.println("root.focusWithin=" + y));
        stage.setScene(scene); stage.show();
        Platform.runLater(() -> Platform.runLater(() -> {
            System.out.println("# request two"); two.requestFocus();
            System.out.println("# a listener that moves the focus on");
            two.focusedProperty().addListener((o, x, y) -> { if (!y) { System.out.println("(listener asks for three)"); three.requestFocus(); } });
            one.requestFocus();
            System.out.println("owner now " + scene.getFocusOwner().getId() + " one " + one.isFocused() + " two " + two.isFocused() + " three " + three.isFocused() + " within root " + root.isFocusWithin());
            Platform.exit();
        }));
    }
    public static void main(String[] a) { launch(a); }
}
