import javafx.application.Application;
import javafx.application.Platform;
import javafx.event.Event;
import javafx.geometry.Point2D;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.ButtonBase;
import javafx.scene.control.CheckBox;
import javafx.scene.control.RadioButton;
import javafx.scene.input.MouseButton;
import javafx.scene.input.MouseEvent;
import javafx.scene.layout.VBox;
import javafx.scene.robot.Robot;
import javafx.stage.Stage;

/** Which nodes of a check box and a radio button the mouse finds: the targets of what it does over the box and the mark. */
public class MarkTargetLab extends Application {
    static String name(Object o) {
        return o instanceof Node n ? n.getClass().getSimpleName() + n.getStyleClass() : o.getClass().getSimpleName();
    }
    @Override public void start(Stage stage) {
        CheckBox check = new CheckBox("Check");
        RadioButton radio = new RadioButton("Radio");
        VBox root = new VBox(10, check, radio);
        stage.setScene(new Scene(root, 200, 100));
        stage.show();
        for (ButtonBase b : new ButtonBase[] {check, radio}) {
            b.addEventFilter(MouseEvent.ANY, e -> {
                if (e.getEventType() != MouseEvent.MOUSE_MOVED)
                    System.out.println("  " + e.getEventType() + " target " + name(e.getTarget()));
            });
            System.out.println(b.getClass().getSimpleName() + " children " + b.getChildrenUnmodifiable().stream().map(MarkTargetLab::name).toList());
            for (Node child : b.getChildrenUnmodifiable())
                if (child instanceof javafx.scene.Parent p && !p.getChildrenUnmodifiable().isEmpty())
                    System.out.println("  inside " + name(child) + ": " + p.getChildrenUnmodifiable().stream().map(n -> name(n) + " mouseTransparent=" + n.isMouseTransparent()).toList() + " own mouseTransparent=" + child.isMouseTransparent());
        }
        Platform.runLater(() -> {
            Robot robot = new Robot();
            for (ButtonBase b : new ButtonBase[] {check, radio}) {
                Node box = b.lookup(b instanceof CheckBox ? ".box" : ".radio");
                Point2D centre = box.localToScreen(box.getLayoutBounds().getCenterX(), box.getLayoutBounds().getCenterY());
                System.out.println(b.getClass().getSimpleName() + ": the mouse goes to the middle of the box and clicks");
                robot.mouseMove(centre);
                robot.mouseClick(MouseButton.PRIMARY);
                Point2D text = b.localToScreen(b.getWidth() - 4, b.getHeight() / 2);
                System.out.println(b.getClass().getSimpleName() + ": the mouse goes to the text and clicks");
                robot.mouseMove(text);
                robot.mouseClick(MouseButton.PRIMARY);
                robot.mouseMove(centre.add(0, 300));
            }
            Platform.runLater(Platform::exit);
        });
    }
}
