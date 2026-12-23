import java.util.ArrayList;
import java.util.List;
import javafx.animation.PauseTransition;
import javafx.application.Application;
import javafx.application.Platform;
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

public class DragLab extends Application {
    static StringBuilder log = new StringBuilder();
    static String last = "";
    static void say(String text) { if (text.equals(last) && text.contains("over")) return; last = text; log.append(text).append(' '); }
    final List<Runnable> steps = new ArrayList<>();
    final List<String> names = new ArrayList<>();
    Robot robot;
    void step(String name, Runnable action) { steps.add(action); names.add(name); }
    void run(int index) {
        if (index > 0) { System.out.println(names.get(index - 1) + ": " + log.toString().trim()); log.setLength(0); last = ""; }
        if (index >= steps.size()) { Platform.exit(); return; }
        steps.get(index).run();
        PauseTransition pause = new PauseTransition(Duration.millis(400));
        pause.setOnFinished(e -> run(index + 1));
        pause.play();
    }
    void moveTo(Node node, double fx, double fy) {
        Bounds b = node.localToScreen(node.getBoundsInLocal());
        robot.mouseMove(b.getMinX() + b.getWidth() * fx, b.getMinY() + b.getHeight() * fy);
    }
    void watch(Node node, String name) {
        for (EventType<DragEvent> type : List.of(DragEvent.DRAG_ENTERED, DragEvent.DRAG_EXITED, DragEvent.DRAG_OVER, DragEvent.DRAG_DROPPED, DragEvent.DRAG_DONE, DragEvent.DRAG_ENTERED_TARGET, DragEvent.DRAG_EXITED_TARGET))
            node.addEventHandler(type, e -> say(name + ":" + type.getName().replace("DRAG_", "").toLowerCase() + (type == DragEvent.DRAG_DONE ? "(" + e.getTransferMode() + ")" : type == DragEvent.DRAG_DROPPED ? "(" + e.getAcceptedTransferMode() + "," + e.getDragboard().getString() + ")" : "")));
        for (EventType<MouseEvent> type : List.of(MouseEvent.MOUSE_PRESSED, MouseEvent.MOUSE_RELEASED, MouseEvent.MOUSE_CLICKED, MouseEvent.DRAG_DETECTED, MouseEvent.MOUSE_ENTERED, MouseEvent.MOUSE_EXITED))
            node.addEventHandler(type, e -> { if (e.getTarget() == node) say(name + ":" + type.getName().replace("MOUSE_", "").toLowerCase()); });
    }
    @Override
    public void start(Stage stage) {
        robot = new Robot();
        Rectangle source = new Rectangle(20, 20, 60, 60); source.setId("source");
        Rectangle accepts = new Rectangle(120, 20, 60, 60); accepts.setId("accepts");
        Rectangle refuses = new Rectangle(220, 20, 60, 60); refuses.setId("refuses");
        Pane root = new Pane(source, accepts, refuses); root.setId("root");
        watch(source, "source"); watch(accepts, "accepts"); watch(refuses, "refuses"); watch(root, "root");
        TransferMode[][] offered = {TransferMode.COPY_OR_MOVE};
        source.setOnDragDetected(e -> {
            Dragboard board = source.startDragAndDrop(offered[0]);
            ClipboardContent content = new ClipboardContent();
            content.putString("hello");
            board.setContent(content);
            say("started");
            e.consume();
        });
        TransferMode[] wanted = {TransferMode.MOVE};
        accepts.setOnDragOver(e -> { if (e.getDragboard().hasString()) e.acceptTransferModes(wanted[0]); e.consume(); });
        boolean[] completes = {true};
        accepts.setOnDragDropped(e -> { e.setDropCompleted(completes[0]); e.consume(); });
        stage.setScene(new Scene(root, 300, 120));
        stage.setX(0); stage.setY(0);
        stage.show();
        stage.getScene().addEventFilter(KeyEvent.KEY_PRESSED, e -> {
            if (e.getCode() == KeyCode.F12) { System.out.println("--: " + log.toString().trim()); log.setLength(0); last = ""; }
            if (e.getCode() == KeyCode.F9) completes[0] = false;
            if (e.getCode() == KeyCode.F8) { completes[0] = true; offered[0] = new TransferMode[] {TransferMode.COPY}; }
            if (e.getCode() == KeyCode.F7) wanted[0] = TransferMode.COPY;
        });
        stage.setTitle("DragLab");
    }
    public static void main(String[] args) { launch(args); }
}
