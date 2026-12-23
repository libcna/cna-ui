import javafx.application.Application;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class ProbeRadioTab extends Application {
    @Override
    public void start(Stage stage) {
        ToggleGroup a = new ToggleGroup(), b = new ToggleGroup(), c = new ToggleGroup();
        RadioButton a1 = new RadioButton("a1 none selected"), a2 = new RadioButton("a2"), b1 = new RadioButton("b1"), b2 = new RadioButton("b2 selected"), b3 = new RadioButton("b3"), free = new RadioButton("free");
        ToggleButton c1 = new ToggleButton("c1 selected"), c2 = new ToggleButton("c2");
        a1.setToggleGroup(a); a2.setToggleGroup(a);
        b1.setToggleGroup(b); b2.setToggleGroup(b); b3.setToggleGroup(b);
        c1.setToggleGroup(c); c2.setToggleGroup(c);
        b2.setSelected(true);
        c1.setSelected(true);
        RadioMenuItem unused = new RadioMenuItem("x");
        VBox box = new VBox(new Button("first"), a1, a2, b1, b2, b3, c1, c2, free, new Button("last"));
        stage.setTitle("RadioTab");
        stage.setScene(new Scene(box, 240, 320));
        stage.show();
        stage.getScene().focusOwnerProperty().addListener((o, was, is) -> System.out.println("focus: " + ((Labeled) is).getText()));
    }
    public static void main(String[] args) { launch(args); }
}
