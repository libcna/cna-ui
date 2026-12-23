import java.util.ArrayList;
import java.util.List;
import javafx.animation.PauseTransition;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Bounds;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.input.KeyCode;
import javafx.scene.input.MouseButton;
import javafx.scene.layout.Pane;
import javafx.scene.layout.Region;
import javafx.scene.robot.Robot;
import javafx.stage.Stage;
import javafx.util.Duration;

public class ScrollLab extends Application {
    final List<Runnable> steps = new ArrayList<>();
    final List<String> names = new ArrayList<>();
    Robot robot;
    ScrollPane pane;
    ScrollBar bar;
    static String f(double v) { return String.valueOf(Math.round(v * 1000) / 1000.0).replaceAll("\\.0$", ""); }
    void step(String name, Runnable action) { steps.add(action); names.add(name); }
    void run(int index) {
        if (index > 0) System.out.println(names.get(index - 1) + ": h " + f(pane.getHvalue()) + " v " + f(pane.getVvalue()) + " bar " + f(bar.getValue()));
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
    void key(KeyCode code) { robot.keyPress(code); robot.keyRelease(code); }
    @Override
    public void start(Stage stage) {
        robot = new Robot();
        Region content = new Region();
        content.setPrefSize(400, 300);
        content.setStyle("-fx-background-color: linear-gradient(to bottom right, white, gray);");
        pane = new ScrollPane(content);
        pane.setPrefSize(200, 100);
        pane.setMinSize(200, 100);
        pane.setMaxSize(200, 100);
        pane.relocate(10, 10);
        bar = new ScrollBar();
        bar.setMax(100);
        bar.setPrefWidth(200);
        bar.relocate(10, 130);
        Button button = new Button("b");
        button.relocate(10, 160);
        Pane root = new Pane(pane, bar, button);
        stage.setScene(new Scene(root, 300, 200));
        stage.setX(0); stage.setY(0);
        stage.show();
        step("sizes: viewport " + "", () -> {});
        step("wheel down 1", () -> { moveTo(pane, 0.5, 0.5); robot.mouseWheel(1); });
        step("wheel down 3 more", () -> { robot.mouseWheel(3); });
        step("wheel up 1", () -> { robot.mouseWheel(-1); });
        step("wheel up 10", () -> { robot.mouseWheel(-10); });
        step("focus and Down", () -> { pane.requestFocus(); key(KeyCode.DOWN); });
        step("Down", () -> key(KeyCode.DOWN));
        step("Right", () -> key(KeyCode.RIGHT));
        step("Page Down", () -> key(KeyCode.PAGE_DOWN));
        step("Space", () -> key(KeyCode.SPACE));
        step("End", () -> key(KeyCode.END));
        step("Up", () -> key(KeyCode.UP));
        step("Left", () -> key(KeyCode.LEFT));
        step("Page Up", () -> key(KeyCode.PAGE_UP));
        step("Home", () -> key(KeyCode.HOME));
        step("click the track of the vertical bar below the thumb", () -> { for (Node n : pane.lookupAll(".scroll-bar")) if (((ScrollBar) n).getOrientation() == javafx.geometry.Orientation.VERTICAL) { moveTo(n, 0.5, 0.8); robot.mouseClick(MouseButton.PRIMARY); } });
        step("click the arrow at the end of the vertical bar", () -> { for (Node n : pane.lookupAll(".scroll-bar")) if (((ScrollBar) n).getOrientation() == javafx.geometry.Orientation.VERTICAL) { moveTo(n.lookup(".increment-button"), 0.5, 0.5); robot.mouseClick(MouseButton.PRIMARY); } });
        step("bar: click the track at three quarters", () -> { moveTo(bar, 0.75, 0.5); robot.mouseClick(MouseButton.PRIMARY); });
        step("bar: click the arrow at the end", () -> { moveTo(bar.lookup(".increment-button"), 0.5, 0.5); robot.mouseClick(MouseButton.PRIMARY); });
        step("bar: click the arrow at the start", () -> { moveTo(bar.lookup(".decrement-button"), 0.5, 0.5); robot.mouseClick(MouseButton.PRIMARY); });
        step("bar: wheel down over it", () -> { moveTo(bar, 0.5, 0.5); robot.mouseWheel(1); });
        step("viewport " + "", () -> System.out.println("viewport " + pane.getViewportBounds() + " bar unit " + bar.getUnitIncrement() + " block " + bar.getBlockIncrement() + " visible " + bar.getVisibleAmount()));
        PauseTransition start = new PauseTransition(Duration.millis(700));
        start.setOnFinished(e -> run(0));
        start.play();
    }
    public static void main(String[] args) { launch(args); }
}
