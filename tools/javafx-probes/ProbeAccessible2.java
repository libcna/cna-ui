import javafx.application.Application;
import javafx.application.Platform;
import javafx.collections.FXCollections;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class ProbeAccessible2 extends Application {
    static final java.util.Set<AccessibleAttribute> COMMON = java.util.EnumSet.of(AccessibleAttribute.BOUNDS, AccessibleAttribute.CHILDREN, AccessibleAttribute.DISABLED, AccessibleAttribute.FOCUSED,
        AccessibleAttribute.PARENT, AccessibleAttribute.ROLE, AccessibleAttribute.SCENE, AccessibleAttribute.VISIBLE);
    static void all(String name, Node node) {
        StringBuilder text = new StringBuilder(name + " (" + node.getAccessibleRole() + "):");
        for (AccessibleAttribute attribute : AccessibleAttribute.values()) {
            if (COMMON.contains(attribute))
                continue;
            Object value;
            try {
                value = node.queryAccessibleAttribute(attribute);
            } catch (Throwable t) {
                continue;
            }
            if (value != null) {
                String shown = value instanceof Node other ? other.getClass().getSimpleName() : "'" + value + "'";
                if (shown.length() > 50)
                    shown = shown.substring(0, 50) + "...";
                text.append(" " + attribute + "=" + shown);
            }
        }
        System.out.println(text);
    }
    @Override
    public void start(Stage stage) {
        Button tipped = new Button("Tip");
        tipped.setTooltip(new Tooltip("the tip"));
        Button both = new Button("Both");
        both.setTooltip(new Tooltip("the tip"));
        both.setAccessibleHelp("the help");
        both.setAccessibleText("spoken");
        Label plain = new Label("_Under");
        Label parsed = new Label("_Under");
        parsed.setMnemonicParsing(true);
        ScrollBar scroll = new ScrollBar();
        scroll.setMax(50);
        scroll.setValue(10);
        ProgressIndicator indicator = new ProgressIndicator();
        TitledPane titled = new TitledPane("Title", new Label("in"));
        PasswordField password = new PasswordField();
        password.setText("secret");
        Hyperlink link = new Hyperlink("link");
        link.setVisited(true);
        TextArea area = new TextArea("one\ntwo");
        area.selectRange(1, 3);
        ComboBox<String> combo = new ComboBox<>(FXCollections.observableArrayList("a", "b"));
        combo.setValue("b");
        ChoiceBox<String> choice = new ChoiceBox<>(FXCollections.observableArrayList("a", "b"));
        choice.setValue("a");
        Spinner<Integer> spinner = new Spinner<>(0, 10, 5);
        TabPane tabs = new TabPane(new Tab("one"), new Tab("two"));
        RadioButton radio = new RadioButton("r");
        MenuButton menu = new MenuButton("m");
        TextField field = new TextField("abc");
        field.setPromptText("prompt");
        TextField empty = new TextField();
        empty.setPromptText("prompt");
        VBox hidden = new VBox(new Button("inside"));
        hidden.setVisible(false);
        VBox off = new VBox(new Button("inside"));
        off.setDisable(true);
        VBox box = new VBox(tipped, both, plain, parsed, scroll, indicator, titled, password, link, area, combo, choice, spinner, tabs, radio, menu, field, empty, hidden, off);
        stage.setScene(new Scene(box, 300, 900));
        stage.show();
        Platform.runLater(() -> {
            all("Button with a tooltip", tipped);
            all("Button with tooltip, help and text", both);
            all("Label _Under", plain);
            all("Label _Under, parsed", parsed);
            all("ScrollBar", scroll);
            all("ProgressIndicator", indicator);
            all("TitledPane", titled);
            all("PasswordField", password);
            all("Hyperlink", link);
            all("TextArea", area);
            all("ComboBox", combo);
            all("ChoiceBox", choice);
            all("Spinner", spinner);
            all("TabPane", tabs);
            all("RadioButton", radio);
            all("MenuButton", menu);
            all("TextField", field);
            all("TextField empty with prompt", empty);
            Node inHidden = hidden.getChildren().get(0), inOff = off.getChildren().get(0);
            System.out.println("in an invisible parent: VISIBLE " + inHidden.queryAccessibleAttribute(AccessibleAttribute.VISIBLE) + "; in a disabled parent: DISABLED " + inOff.queryAccessibleAttribute(AccessibleAttribute.DISABLED));
            scroll.executeAccessibleAction(AccessibleAction.INCREMENT);
            System.out.print("scroll bar: INCREMENT " + scroll.getValue());
            scroll.executeAccessibleAction(AccessibleAction.BLOCK_INCREMENT);
            System.out.print(", BLOCK_INCREMENT " + scroll.getValue());
            scroll.executeAccessibleAction(AccessibleAction.DECREMENT);
            scroll.executeAccessibleAction(AccessibleAction.BLOCK_DECREMENT);
            System.out.print(", back " + scroll.getValue());
            scroll.executeAccessibleAction(AccessibleAction.SET_VALUE, 33.0);
            System.out.println(", SET_VALUE " + scroll.getValue());
            titled.executeAccessibleAction(AccessibleAction.COLLAPSE);
            System.out.print("titled pane: COLLAPSE " + titled.isExpanded());
            titled.executeAccessibleAction(AccessibleAction.EXPAND);
            System.out.println(", EXPAND " + titled.isExpanded());
            Slider slider = new Slider(0, 100, 50);
            slider.executeAccessibleAction(AccessibleAction.DECREMENT);
            System.out.print("slider: DECREMENT " + slider.getValue());
            slider.executeAccessibleAction(AccessibleAction.SET_VALUE, 70.0);
            System.out.println(", SET_VALUE " + slider.getValue());
            area.executeAccessibleAction(AccessibleAction.SET_TEXT_SELECTION, 0, 2);
            System.out.println("text area: SET_TEXT_SELECTION " + area.getSelection());
            CheckBox check = new CheckBox();
            check.executeAccessibleAction(AccessibleAction.FIRE);
            radio.executeAccessibleAction(AccessibleAction.FIRE);
            System.out.println("FIRE: check box " + check.isSelected() + ", radio " + radio.isSelected());
            menu.executeAccessibleAction(AccessibleAction.FIRE);
            System.out.println("menu button FIRE: showing " + menu.isShowing());
            spinner.executeAccessibleAction(AccessibleAction.INCREMENT);
            System.out.println("spinner INCREMENT: " + spinner.getValue());
            Platform.exit();
        });
    }
    public static void main(String[] args) { launch(args); }
}
