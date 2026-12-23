import javafx.application.Application;
import javafx.application.Platform;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;

public class ProbeAccessible3 extends Application {
    @Override
    public void start(Stage stage) {
        Rectangle rectangle = new Rectangle(10, 10);
        Button plain = new Button("a"), untraversable = new Button("b"), first = new Button("first");
        untraversable.setFocusTraversable(false);
        Rectangle traversable = new Rectangle(10, 10);
        traversable.setFocusTraversable(true);
        Button disabled = new Button("d");
        disabled.setDisable(true);
        VBox box = new VBox(first, rectangle, plain, untraversable, traversable, disabled);
        stage.setScene(new Scene(box, 300, 200));
        stage.show();
        Platform.runLater(() -> {
            for (Node node : new Node[] {rectangle, plain, untraversable, traversable, disabled}) {
                first.requestFocus();
                node.executeAccessibleAction(AccessibleAction.REQUEST_FOCUS);
                System.out.println(node.getClass().getSimpleName() + " traversable " + node.isFocusTraversable() + " disabled " + node.isDisabled() + ": focused " + node.isFocused());
            }
            int[] fired = {0};
            disabled.setOnAction(e -> fired[0]++);
            disabled.executeAccessibleAction(AccessibleAction.FIRE);
            System.out.println("FIRE on a disabled button: " + fired[0]);
            System.out.println("VBox CHILDREN type: " + box.queryAccessibleAttribute(AccessibleAttribute.CHILDREN).getClass().getSimpleName());
            System.out.println("Group role " + new Group().getAccessibleRole() + ", Text role " + new javafx.scene.text.Text("t").getAccessibleRole() + " TEXT " + new javafx.scene.text.Text("t").queryAccessibleAttribute(AccessibleAttribute.TEXT)
                + ", ImageView " + new javafx.scene.image.ImageView().getAccessibleRole());
            Label label = new Label("x");
            label.setAccessibleRole(AccessibleRole.BUTTON);
            System.out.println("role set: " + label.queryAccessibleAttribute(AccessibleAttribute.ROLE));
            Platform.exit();
        });
    }
    public static void main(String[] args) { launch(args); }
}
