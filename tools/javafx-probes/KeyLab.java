import java.time.LocalDate;
import javafx.application.Application;
import javafx.collections.FXCollections;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class KeyLab extends Application {
    static void log(String text) { System.out.println(text); }
    @Override
    public void start(Stage stage) {
        ComboBox<String> combo = new ComboBox<>(FXCollections.observableArrayList("one", "two", "three"));
        ChoiceBox<String> choice = new ChoiceBox<>(FXCollections.observableArrayList("one", "two", "three"));
        choice.setValue("one");
        Spinner<Integer> spinner = new Spinner<>(0, 5, 3);
        DatePicker date = new DatePicker(LocalDate.of(2024, 2, 29));
        CheckBox check = new CheckBox("check");
        check.setAllowIndeterminate(true);
        ToggleGroup group = new ToggleGroup();
        RadioButton r1 = new RadioButton("r1"), r2 = new RadioButton("r2"), r3 = new RadioButton("r3");
        r1.setToggleGroup(group); r2.setToggleGroup(group); r3.setToggleGroup(group);
        r1.setSelected(true);
        Slider slider = new Slider(0, 100, 50);
        ToggleButton toggle = new ToggleButton("toggle");
        Hyperlink link = new Hyperlink("link");
        TitledPane titled = new TitledPane("titled", new Label("in"));
        Button button = new Button("button");
        combo.valueProperty().addListener((o, a, b) -> log("combo value " + b));
        combo.showingProperty().addListener((o, a, b) -> log("combo showing " + b));
        choice.valueProperty().addListener((o, a, b) -> log("choice value " + b));
        choice.showingProperty().addListener((o, a, b) -> log("choice showing " + b));
        spinner.valueProperty().addListener((o, a, b) -> log("spinner value " + b));
        date.valueProperty().addListener((o, a, b) -> log("date value " + b));
        date.showingProperty().addListener((o, a, b) -> log("date showing " + b));
        check.selectedProperty().addListener((o, a, b) -> log("check selected " + b));
        check.indeterminateProperty().addListener((o, a, b) -> log("check indeterminate " + b));
        group.selectedToggleProperty().addListener((o, a, b) -> log("radio " + (b == null ? "none" : ((RadioButton) b).getText())));
        slider.valueProperty().addListener((o, a, b) -> log("slider value " + b));
        toggle.selectedProperty().addListener((o, a, b) -> log("toggle selected " + b));
        link.visitedProperty().addListener((o, a, b) -> log("link visited " + b));
        link.setOnAction(e -> log("link fired"));
        titled.expandedProperty().addListener((o, a, b) -> log("titled expanded " + b));
        button.setOnAction(e -> log("button fired"));
        VBox box = new VBox(4, combo, choice, spinner, date, check, r1, r2, r3, slider, toggle, link, titled, button);
        stage.setTitle("KeyLab");
        stage.setScene(new Scene(box, 300, 520));
        stage.show();
        stage.getScene().focusOwnerProperty().addListener((o, was, is) -> log("focus " + (is == null ? "null" : is instanceof Labeled l ? l.getText() : is.getClass().getSimpleName())));
        spinner.getEditor().textProperty().addListener((o, a, b) -> log("spinner text " + b));
        date.getEditor().textProperty().addListener((o, a, b) -> log("date text " + b));
        javafx.scene.Node[] targets = {combo, choice, spinner, date, check, r1, slider, toggle, link, titled, button};
        String[] names = {"combo", "choice", "spinner", "date", "check", "radio", "slider", "toggle", "link", "titled", "button"};
        int[] next = {0};
        stage.getScene().addEventFilter(javafx.scene.input.KeyEvent.KEY_PRESSED, e -> {
            if (e.getCode() == javafx.scene.input.KeyCode.F12)
                log("--");
            if (e.getCode() == javafx.scene.input.KeyCode.F11) {
                log("== " + names[next[0]]);
                targets[next[0]++].requestFocus();
                e.consume();
            }
        });
    }
    public static void main(String[] args) { launch(args); }
}
