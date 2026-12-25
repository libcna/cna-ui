// SPDX-License-Identifier: MIT
// What JavaFX 21 refuses to do on a thread other than the JavaFX application thread: changing children of parents in
// a scene or not, the text of a label in a scene, a property of a shape in a scene, making a stage or a scene.
import java.util.concurrent.CountDownLatch;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.Group;
import javafx.scene.Scene;
import javafx.scene.control.Label;
import javafx.scene.layout.VBox;
import javafx.scene.paint.Color;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;

public class FxThreadLab extends Application {
    static void attempt(String name, Runnable r) {
        try {
            r.run();
            System.out.println(name + ": ok");
        } catch (Throwable t) {
            System.out.println(name + ": " + t.getClass().getName() + ": " + t.getMessage());
        }
    }

    @Override
    public void start(Stage stage) {
        Label label = new Label("before");
        Rectangle rect = new Rectangle(10, 10);
        Group inScene = new Group(rect);
        Group detached = new Group();
        VBox root = new VBox(label, inScene);
        stage.setScene(new Scene(root, 200, 100));
        stage.show();
        Label hidden = new Label("x");
        Scene notShown = new Scene(new Group(hidden));
        Thread t = new Thread(() -> {
            attempt("children of a parent in a shown scene", () -> inScene.getChildren().add(new Rectangle(5, 5)));
            attempt("children of a parent in no scene", () -> detached.getChildren().add(new Rectangle(5, 5)));
            attempt("children of a parent in a scene not shown", () -> ((Group) notShown.getRoot()).getChildren().add(new Rectangle(5, 5)));
            attempt("text of a label in a shown scene", () -> label.setText("after"));
            attempt("text of a label in a scene not shown", () -> hidden.setText("y"));
            attempt("fill of a shape in a shown scene", () -> rect.setFill(Color.RED));
            attempt("new Stage()", () -> new Stage());
            attempt("new Scene()", () -> new Scene(new Group()));
            attempt("stage.setTitle", () -> stage.setTitle("t"));
            attempt("stage.show (shown)", () -> stage.show());
            Platform.runLater(Platform::exit);
        }, "Worker-7");
        t.setDaemon(true);
        t.start();
    }
}
