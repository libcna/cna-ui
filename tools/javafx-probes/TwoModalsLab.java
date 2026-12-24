import javafx.application.*;
import javafx.geometry.Point2D;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.input.*;
import javafx.scene.layout.*;
import javafx.scene.robot.Robot;
import javafx.stage.*;
import java.util.*;

/** Two modal windows of the same owner, the second shown while the first is open: which one takes clicks and keys, and
 *  the same when the second is owned by the first. */
public class TwoModalsLab extends Application {
    final List<String> log = new ArrayList<>();
    Stage modal(Window owner, String name, int x) {
        Stage s = new Stage();
        s.initOwner(owner);
        s.initModality(Modality.APPLICATION_MODAL);
        Button b = new Button(name + " button");
        b.setOnAction(e -> log.add(name + " clicked"));
        TextField t = new TextField();
        t.setOnKeyTyped(e -> log.add(name + " typed " + e.getCharacter()));
        s.setScene(new Scene(new VBox(b, t), 200, 100));
        s.setX(x); s.setY(200);
        s.setTitle(name);
        return s;
    }
    void click(Robot robot, Stage s) {
        Node b = ((VBox) s.getScene().getRoot()).getChildren().get(0);
        Point2D p = b.localToScreen(10, 10);
        robot.mouseMove(p.getX(), p.getY());
        robot.mouseClick(MouseButton.PRIMARY);
    }
    public void start(Stage main) {
        main.setScene(new Scene(new Pane(), 300, 200));
        main.setX(0); main.setY(0);
        main.show();
        Stage first = modal(main, "first", 50), second = modal(main, "second", 400);
        first.show();
        second.show();
        Robot robot = new Robot();
        PauseTransitionLike.after(600, () -> {
            click(robot, first);
            PauseTransitionLike.after(300, () -> {
                click(robot, second);
                PauseTransitionLike.after(300, () -> {
                    robot.keyType(KeyCode.A);
                    PauseTransitionLike.after(300, () -> {
                        System.out.println("same owner: " + log + "; focused first " + first.isFocused() + ", second " + second.isFocused());
                        log.clear();
                        second.hide();
                        first.hide();
                        Stage outer = modal(main, "outer", 50);
                        outer.show();
                        Stage inner = modal(outer, "inner", 400);
                        inner.show();
                        PauseTransitionLike.after(600, () -> {
                            click(robot, outer);
                            PauseTransitionLike.after(300, () -> {
                                click(robot, inner);
                                PauseTransitionLike.after(300, () -> {
                                    System.out.println("owned by the first: " + log);
                                    log.clear();
                                    inner.hide();
                                    // A modal window, then a plain window without owner shown after it.
                                    Stage plain = new Stage();
                                    Button pb = new Button("plain button");
                                    pb.setOnAction(e -> log.add("plain clicked"));
                                    plain.setScene(new Scene(new VBox(pb), 200, 100));
                                    plain.setX(400); plain.setY(400);
                                    plain.show();
                                    PauseTransitionLike.after(600, () -> {
                                        click(robot, plain);
                                        PauseTransitionLike.after(300, () -> {
                                            click(robot, outer);
                                            PauseTransitionLike.after(300, () -> {
                                                System.out.println("plain stage after a modal one: " + log);
                                                Platform.exit();
                                            });
                                        });
                                    });
                                });
                            });
                        });
                    });
                });
            });
        });
    }
    static class PauseTransitionLike {
        static void after(int ms, Runnable r) {
            javafx.animation.PauseTransition p = new javafx.animation.PauseTransition(javafx.util.Duration.millis(ms));
            p.setOnFinished(e -> r.run());
            p.play();
        }
    }
    public static void main(String[] args) { launch(args); }
}
