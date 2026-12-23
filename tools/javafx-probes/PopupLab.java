import java.util.ArrayList;
import java.util.List;
import javafx.animation.PauseTransition;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.collections.FXCollections;
import javafx.geometry.Bounds;
import javafx.geometry.Side;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.input.MouseButton;
import javafx.scene.layout.Pane;
import javafx.scene.robot.Robot;
import javafx.stage.Stage;
import javafx.stage.Window;
import javafx.util.Duration;

public class PopupLab extends Application {
    final List<Runnable> steps = new ArrayList<>();
    Robot robot;
    Stage stage;
    static String f(double v) { return String.valueOf(Math.round(v * 10) / 10.0).replaceAll("\\.0$", ""); }
    void step(Runnable action) { steps.add(action); }
    void run(int index) {
        if (index >= steps.size()) { Platform.exit(); return; }
        steps.get(index).run();
        PauseTransition pause = new PauseTransition(Duration.millis(350));
        pause.setOnFinished(e -> run(index + 1));
        pause.play();
    }
    /** The popup windows that are showing, as places relative to a node. */
    String popups(Node anchor) {
        Bounds b = anchor.localToScreen(anchor.getBoundsInLocal());
        StringBuilder text = new StringBuilder();
        for (Window w : Window.getWindows())
            if (w != stage && w.isShowing())
                text.append("[" + f(w.getX() - b.getMinX()) + "," + f(w.getY() - b.getMinY()) + " " + f(w.getWidth()) + "x" + f(w.getHeight()) + "] ");
        return text.length() == 0 ? "none" : text.toString().trim();
    }
    void moveTo(Node node, double fx, double fy) {
        Bounds b = node.localToScreen(node.getBoundsInLocal());
        robot.mouseMove(b.getMinX() + b.getWidth() * fx, b.getMinY() + b.getHeight() * fy);
    }
    @Override
    public void start(Stage stage) {
        this.stage = stage;
        robot = new Robot();
        Button anchor = new Button("anchor"); anchor.setPrefSize(100, 30); anchor.relocate(150, 100);
        ContextMenu menu = new ContextMenu(new MenuItem("one"), new MenuItem("two"));
        Button tipped = new Button("tipped"); tipped.setPrefSize(100, 30); tipped.relocate(150, 160);
        Tooltip tip = new Tooltip("the tip");
        tipped.setTooltip(tip);
        ComboBox<String> combo = new ComboBox<>(FXCollections.observableArrayList("a", "b", "c")); combo.setPrefWidth(120); combo.relocate(150, 220);
        MenuButton menuButton = new MenuButton("menu", null, new MenuItem("first"), new MenuItem("second")); menuButton.relocate(150, 280);
        Menu file = new Menu("File", null, new MenuItem("New"), new Menu("Recent", null, new MenuItem("r1")));
        MenuBar bar = new MenuBar(file); bar.relocate(0, 0); bar.setPrefWidth(400);
        ChoiceBox<String> choice = new ChoiceBox<>(FXCollections.observableArrayList("a", "b", "c")); choice.setValue("b"); choice.relocate(150, 340);
        Pane root = new Pane(bar, anchor, tipped, combo, menuButton, choice);
        stage.setScene(new Scene(root, 400, 420));
        stage.setX(100); stage.setY(100);
        stage.show();
        System.out.println("tooltip delays: show " + tip.getShowDelay() + " duration " + tip.getShowDuration() + " hide " + tip.getHideDelay() + " font " + tip.getFont().getSize());
        for (Side side : Side.values()) {
            step(() -> menu.show(anchor, side, 0, 0));
            step(() -> { System.out.println("context menu at " + side + " of the anchor (100x30): " + popups(anchor)); menu.hide(); });
        }
        step(() -> menu.show(anchor, side(Side.BOTTOM), 5, 7));
        step(() -> { System.out.println("context menu at BOTTOM with 5,7: " + popups(anchor)); menu.hide(); });
        step(() -> { Bounds b = anchor.localToScreen(anchor.getBoundsInLocal()); menu.show(anchor, b.getMinX() + 20, b.getMinY() + 10); });
        step(() -> { System.out.println("context menu at a place 20,10 inside the anchor: " + popups(anchor)); menu.hide(); });
        step(() -> { moveTo(anchor, 0.3, 0.4); robot.mouseClick(MouseButton.SECONDARY); anchor.setContextMenu(menu); });
        step(() -> { moveTo(anchor, 0.3, 0.4); robot.mouseClick(MouseButton.SECONDARY); });
        step(() -> { System.out.println("context menu by the other button at 30,12: " + popups(anchor)); menu.hide(); });
        step(() -> moveTo(tipped, 0.5, 0.5));
        step(() -> System.out.println("tooltip after 0.35 s: " + popups(tipped)));
        step(() -> {}); step(() -> {});
        step(() -> System.out.println("tooltip after 1.4 s, mouse at 50,15 of the button: " + popups(tipped)));
        step(() -> moveTo(anchor, 0.5, 0.5));
        step(() -> System.out.println("tooltip 0.35 s after the mouse left: " + popups(tipped)));
        step(() -> combo.show());
        step(() -> { System.out.println("combo box (120 wide, " + f(combo.getHeight()) + " high) list: " + popups(combo)); combo.hide(); });
        step(() -> menuButton.show());
        step(() -> { System.out.println("menu button (" + f(menuButton.getWidth()) + "x" + f(menuButton.getHeight()) + ") menu: " + popups(menuButton)); menuButton.hide(); });
        step(() -> choice.show());
        step(() -> { System.out.println("choice box (" + f(choice.getWidth()) + "x" + f(choice.getHeight()) + ", second item chosen) menu: " + popups(choice)); choice.hide(); });
        step(() -> { Node title = bar.lookup(".menu"); moveTo(title, 0.5, 0.5); robot.mouseClick(MouseButton.PRIMARY); });
        step(() -> { Node title = bar.lookup(".menu"); System.out.println("menu of the bar, title " + f(title.getBoundsInLocal().getWidth()) + "x" + f(title.getBoundsInLocal().getHeight()) + ": " + popups(title)); });
        step(() -> { robot.keyPress(javafx.scene.input.KeyCode.DOWN); robot.keyRelease(javafx.scene.input.KeyCode.DOWN); robot.keyPress(javafx.scene.input.KeyCode.DOWN); robot.keyRelease(javafx.scene.input.KeyCode.DOWN); robot.keyPress(javafx.scene.input.KeyCode.RIGHT); robot.keyRelease(javafx.scene.input.KeyCode.RIGHT); });
        step(() -> { Node title = bar.lookup(".menu"); System.out.println("with the submenu: " + popups(title)); });
        PauseTransition start = new PauseTransition(Duration.millis(700));
        start.setOnFinished(e -> run(0));
        start.play();
    }
    static Side side(Side s) { return s; }
    public static void main(String[] args) { launch(args); }
}
