// SPDX-License-Identifier: MIT
// JavaFX 21: a click on a button inside a SubScene: the filters and handlers it passes, outside and inside, with the source,
// the target and the coordinates each one sees; and Tab from a button outside into the sub scene and on. Robot.

import javafx.animation.KeyFrame;
import javafx.animation.Timeline;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.event.EventTarget;
import javafx.geometry.Bounds;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.SubScene;
import javafx.scene.control.Button;
import javafx.scene.input.KeyCode;
import javafx.scene.input.MouseButton;
import javafx.scene.input.MouseEvent;
import javafx.scene.layout.VBox;
import javafx.scene.robot.Robot;
import javafx.stage.Stage;
import javafx.util.Duration;

public class SubSceneEventLab extends Application {
    static String name(Object o) {
        if (o instanceof Node n && n.getId() != null) return n.getId();
        if (o instanceof Scene) return "scene";
        return o == null ? "null" : o.getClass().getSimpleName();
    }

    @Override
    public void start(Stage stage) {
        Button before = new Button("before"), inside = new Button("inside"), after = new Button("after");
        before.setId("before");
        inside.setId("inside");
        after.setId("after");
        Button second = new Button("second");
        second.setId("second");
        VBox content = new VBox(inside, second);
        content.setId("content");
        content.setStyle("-fx-padding: 10;");
        SubScene sub = new SubScene(content, 150, 90);
        sub.setId("sub");
        VBox outer = new VBox(before, sub, after);
        outer.setId("outer");
        outer.setStyle("-fx-padding: 5;");
        Scene scene = new Scene(outer, 300, 200);
        for (Node n : new Node[]{outer, sub, content, inside}) {
            n.addEventFilter(MouseEvent.MOUSE_PRESSED, e -> System.out.println(String.format("filter  %-8s source %-8s target %-8s x %.0f y %.0f", name(n), name(e.getSource()), name(e.getTarget()), e.getX(), e.getY())));
            n.addEventHandler(MouseEvent.MOUSE_PRESSED, e -> System.out.println(String.format("handler %-8s source %-8s target %-8s x %.0f y %.0f", name(n), name(e.getSource()), name(e.getTarget()), e.getX(), e.getY())));
        }
        scene.addEventFilter(MouseEvent.MOUSE_PRESSED, e -> System.out.println(String.format("filter  scene    target %-8s x %.0f y %.0f", name(e.getTarget()), e.getX(), e.getY())));
        stage.setScene(scene);
        stage.show();
        Robot robot = new Robot();
        new Timeline(
            new KeyFrame(Duration.millis(400), e -> {
                Bounds b = inside.localToScreen(inside.getLayoutBounds());
                robot.mouseMove(b.getMinX() + 7, b.getMinY() + 5);
            }),
            new KeyFrame(Duration.millis(550), e -> robot.mouseClick(MouseButton.PRIMARY)),
            new KeyFrame(Duration.millis(700), e -> before.requestFocus()),
            new KeyFrame(Duration.millis(800), e -> robot.keyType(KeyCode.TAB)),
            new KeyFrame(Duration.millis(900), e -> System.out.println("Tab -> " + name(scene.getFocusOwner()))),
            new KeyFrame(Duration.millis(1000), e -> robot.keyType(KeyCode.TAB)),
            new KeyFrame(Duration.millis(1100), e -> System.out.println("Tab -> " + name(scene.getFocusOwner()))),
            new KeyFrame(Duration.millis(1200), e -> { robot.keyPress(KeyCode.SHIFT); robot.keyType(KeyCode.TAB); robot.keyRelease(KeyCode.SHIFT); }),
            new KeyFrame(Duration.millis(1300), e -> System.out.println("Shift+Tab -> " + name(scene.getFocusOwner()))),
            new KeyFrame(Duration.millis(1400), e -> inside.requestFocus()),
            new KeyFrame(Duration.millis(1500), e -> System.out.println("inside asks -> " + name(scene.getFocusOwner()))),
            new KeyFrame(Duration.millis(1600), e -> robot.keyType(KeyCode.TAB)),
            new KeyFrame(Duration.millis(1700), e -> System.out.println("Tab -> " + name(scene.getFocusOwner()))),
            new KeyFrame(Duration.millis(1800), e -> inside.requestFocus()),
            new KeyFrame(Duration.millis(1900), e -> { robot.keyPress(KeyCode.SHIFT); robot.keyType(KeyCode.TAB); robot.keyRelease(KeyCode.SHIFT); }),
            new KeyFrame(Duration.millis(2000), e -> System.out.println("Shift+Tab -> " + name(scene.getFocusOwner()))),
            new KeyFrame(Duration.millis(2100), e -> Platform.exit())).play();
    }
}
