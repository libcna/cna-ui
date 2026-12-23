import java.util.ArrayList;
import java.util.List;
import javafx.animation.PauseTransition;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.event.Event;
import javafx.event.EventType;
import javafx.geometry.Bounds;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.input.*;
import javafx.scene.layout.Pane;
import javafx.scene.robot.Robot;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;
import javafx.util.Duration;

public class EventLab extends Application {
    static StringBuilder log = new StringBuilder();
    static void say(String text) { log.append(text).append(' '); }
    final List<Runnable> steps = new ArrayList<>();
    Robot robot;
    void step(String name, Runnable action) { steps.add(() -> { action.run(); }); names.add(name); }
    final List<String> names = new ArrayList<>();
    void run(int index) {
        if (index > 0) { System.out.println(names.get(index - 1) + ": " + log.toString().trim()); log.setLength(0); }
        if (index >= steps.size()) { Platform.exit(); return; }
        steps.get(index).run();
        PauseTransition pause = new PauseTransition(Duration.millis(300));
        pause.setOnFinished(e -> run(index + 1));
        pause.play();
    }
    void moveTo(Node node, double fx, double fy) {
        Bounds b = node.localToScreen(node.getBoundsInLocal());
        robot.mouseMove(b.getMinX() + b.getWidth() * fx, b.getMinY() + b.getHeight() * fy);
    }
    static String shortName(EventType<?> type) { return type.getName().replace("MOUSE_", "").toLowerCase(); }
    void watch(Node node, String name, boolean moves) {
        for (EventType<MouseEvent> type : List.of(MouseEvent.MOUSE_PRESSED, MouseEvent.MOUSE_RELEASED, MouseEvent.MOUSE_CLICKED, MouseEvent.MOUSE_ENTERED, MouseEvent.MOUSE_EXITED, MouseEvent.MOUSE_ENTERED_TARGET, MouseEvent.MOUSE_EXITED_TARGET, MouseEvent.DRAG_DETECTED)) {
            node.addEventFilter(type, e -> say(name + ".filter:" + shortName(type) + (type == MouseEvent.MOUSE_CLICKED ? "(" + e.getClickCount() + ")" : "")));
            node.addEventHandler(type, e -> say(name + ":" + shortName(type) + "[" + ((Node) e.getTarget()).getId() + "<" + ((Node) e.getSource()).getId() + "]"));
        }
        if (moves) node.addEventHandler(MouseEvent.MOUSE_MOVED, e -> say(name + ":moved"));
    }
    @Override
    public void start(Stage stage) {
        robot = new Robot();
        Rectangle inner = new Rectangle(40, 40, 60, 60); inner.setId("inner");
        Rectangle other = new Rectangle(160, 40, 60, 60); other.setId("other");
        Pane middle = new Pane(inner); middle.setId("middle"); middle.setPrefSize(140, 140); middle.relocate(10, 10);
        middle.setStyle("-fx-background-color: lightgray;");
        Pane root = new Pane(middle, other); root.setId("root");
        watch(inner, "inner", false); watch(middle, "middle", false); watch(root, "root", false); watch(other, "other", false);
        Scene scene = new Scene(root, 300, 200);
        stage.setScene(scene);
        stage.setX(0); stage.setY(0);
        stage.show();
        step("move onto root only", () -> moveTo(root, 0.95, 0.95));
        step("move onto middle", () -> moveTo(middle, 0.05, 0.05));
        step("move onto inner", () -> moveTo(inner, 0.5, 0.5));
        step("click inner", () -> robot.mouseClick(MouseButton.PRIMARY));
        step("double click inner", () -> { robot.mouseClick(MouseButton.PRIMARY); robot.mouseClick(MouseButton.PRIMARY); });
        step("move from inner to other", () -> moveTo(other, 0.5, 0.5));
        step("press on other, drag to inner, release", () -> { robot.mousePress(MouseButton.PRIMARY); moveTo(other, 0.6, 0.6); moveTo(middle, 0.9, 0.9); moveTo(inner, 0.5, 0.5); robot.mouseRelease(MouseButton.PRIMARY); });
        step("move away", () -> moveTo(root, 0.95, 0.95));
        step("consume press in the filter of middle, click inner", () -> { middle.addEventFilter(MouseEvent.MOUSE_PRESSED, Event::consume); moveTo(inner, 0.5, 0.5); robot.mouseClick(MouseButton.PRIMARY); });
        step("mouse transparent inner, click there", () -> { inner.setMouseTransparent(true); robot.mouseClick(MouseButton.PRIMARY); });
        step("secondary click on other", () -> { other.setOnContextMenuRequested(e -> say("other:context")); moveTo(other, 0.5, 0.5); robot.mouseClick(MouseButton.SECONDARY); });
        step("end", () -> {});
        PauseTransition start = new PauseTransition(Duration.millis(700));
        start.setOnFinished(e -> run(0));
        start.play();
    }
    public static void main(String[] args) { launch(args); }
}
