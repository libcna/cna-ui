import javafx.application.Application;
import javafx.application.Platform;
import javafx.collections.FXCollections;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.scene.shape.Rectangle;
import javafx.stage.Stage;

public class ProbeAccessible extends Application {
    static void all(String name, Node node) {
        StringBuilder text = new StringBuilder(name + " (" + node.getAccessibleRole() + "):");
        for (AccessibleAttribute attribute : AccessibleAttribute.values()) {
            Object value;
            try {
                value = node.queryAccessibleAttribute(attribute);
            } catch (Throwable t) {
                value = "throws " + t.getClass().getSimpleName();
            }
            if (value != null) {
                String shown = String.valueOf(value);
                if (value instanceof Node other)
                    shown = other.getClass().getSimpleName();
                if (shown.length() > 60)
                    shown = shown.substring(0, 60) + "...";
                text.append("\n    " + attribute + " = " + shown);
            }
        }
        System.out.println(text);
    }
    @Override
    public void start(Stage stage) {
        Button button = new Button("_Go");
        button.setAccessibleHelp("help");
        button.setAccessibleRoleDescription("described");
        Label label = new Label("Name");
        TextField field = new TextField("abc");
        label.setLabelFor(field);
        CheckBox check = new CheckBox("Check");
        check.setIndeterminate(true);
        check.setAllowIndeterminate(true);
        Slider slider = new Slider(1, 9, 4);
        ListView<String> list = new ListView<>(FXCollections.observableArrayList("a", "b"));
        list.getSelectionModel().select(1);
        Rectangle rectangle = new Rectangle(10, 10);
        rectangle.setAccessibleText("rect");
        ProgressBar bar = new ProgressBar(0.25);
        ToggleButton toggle = new ToggleButton("T");
        toggle.setSelected(true);
        VBox box = new VBox(button, label, field, check, slider, list, rectangle, bar, toggle);
        stage.setScene(new Scene(box, 300, 500));
        stage.show();
        Platform.runLater(() -> {
            all("Button", button);
            all("Label", label);
            all("TextField", field);
            all("CheckBox", check);
            all("Slider", slider);
            all("ListView", list);
            all("Rectangle", rectangle);
            all("ProgressBar", bar);
            all("ToggleButton", toggle);
            all("VBox", box);
            int[] fired = {0};
            button.setOnAction(e -> fired[0]++);
            button.executeAccessibleAction(AccessibleAction.FIRE);
            slider.executeAccessibleAction(AccessibleAction.INCREMENT);
            field.executeAccessibleAction(AccessibleAction.SET_TEXT, "xyz");
            rectangle.executeAccessibleAction(AccessibleAction.REQUEST_FOCUS);
            list.executeAccessibleAction(AccessibleAction.REQUEST_FOCUS);
            System.out.println("actions: fired " + fired[0] + ", slider " + slider.getValue() + ", field " + field.getText() + ", list focused " + list.isFocused());
            System.out.println("item at 1: " + list.queryAccessibleAttribute(AccessibleAttribute.ITEM_AT_INDEX, 1));
            Platform.exit();
        });
    }
    public static void main(String[] args) { launch(args); }
}
