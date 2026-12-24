// SPDX-License-Identifier: MIT
// What a SubScene does with its root and with input: whether a resizable root gets the size of the sub-scene, what a
// click on an empty part picks, the coordinates of a mouse event inside, the event dispatch chain, and styles.
import javafx.application.Application;
import javafx.application.Platform;
import javafx.event.Event;
import javafx.scene.*;
import javafx.scene.control.Button;
import javafx.scene.input.MouseButton;
import javafx.scene.input.MouseEvent;
import javafx.scene.layout.HBox;
import javafx.scene.layout.Pane;
import javafx.scene.layout.StackPane;
import javafx.scene.paint.Color;
import javafx.scene.robot.Robot;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;

public class SubSceneLab extends Application {
    static void later(long ms, Runnable r) {
        new Thread(() -> { try { Thread.sleep(ms); } catch (InterruptedException e) { } Platform.runLater(r); }).start();
    }

    @Override
    public void start(Stage stage) {
        StackPane resizableRoot = new StackPane(new Button("Inside"));
        SubScene sub = new SubScene(resizableRoot, 200, 150);
        Rectangle box = new Rectangle(20, 20, 50, 40);
        Pane fixedRoot = new Pane(box);
        SubScene second = new SubScene(fixedRoot, 120, 100);
        second.setFill(Color.LIGHTBLUE);
        HBox root = new HBox(30, new Rectangle(40, 40, Color.GRAY), sub, second);
        Scene scene = new Scene(root);
        scene.getStylesheets().add("data:text/css,.button{-fx-font-size:20px;}");
        stage.setScene(scene);
        stage.show();
        System.out.println("resizable root: " + resizableRoot.getWidth() + "x" + resizableRoot.getHeight() + " button font " + ((Button) resizableRoot.getChildren().get(0)).getFont().getSize());
        System.out.println("fixed root: " + fixedRoot.getWidth() + "x" + fixedRoot.getHeight() + " layout " + fixedRoot.getLayoutBounds());
        System.out.println("second bounds in parent " + second.getBoundsInParent() + " box localToScene(0,0) " + box.localToScene(20, 20) + " localToScene rootScene "
            + box.localToScene(new javafx.geometry.Point2D(20, 20), true));
        for (Node n : new Node[] {box, fixedRoot, second, root})
            n.addEventHandler(MouseEvent.MOUSE_PRESSED, e -> System.out.println("  pressed at " + n.getClass().getSimpleName() + " target " + ((Node) e.getTarget()).getClass().getSimpleName()
                + " x " + e.getX() + " y " + e.getY() + " sceneX " + e.getSceneX() + " sceneY " + e.getSceneY() + " picked " + e.getPickResult().getIntersectedNode()));
        Robot robot = new Robot();
        later(500, () -> {
            javafx.geometry.Point2D onBox = box.localToScreen(30, 30);
            System.out.println("click on the box at screen " + onBox);
            robot.mouseMove(onBox);
            robot.mousePress(MouseButton.PRIMARY);
            robot.mouseRelease(MouseButton.PRIMARY);
            later(400, () -> {
                javafx.geometry.Point2D empty = second.localToScreen(100, 90);
                System.out.println("click on an empty part of the second sub-scene at " + empty);
                robot.mouseMove(empty);
                robot.mousePress(MouseButton.PRIMARY);
                robot.mouseRelease(MouseButton.PRIMARY);
                later(400, () -> {
                    second.setFill(null);
                    robot.mousePress(MouseButton.PRIMARY);
                    robot.mouseRelease(MouseButton.PRIMARY);
                    System.out.println("(the same without fill)");
                    later(400, Platform::exit);
                });
            });
        });
    }
}
