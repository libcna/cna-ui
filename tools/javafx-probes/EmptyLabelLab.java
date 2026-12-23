import javafx.application.*;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.stage.*;
import java.util.*;

/** The sizes of labelled controls without text: is a line counted in the least height? */
public class EmptyLabelLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    static String m(Region r) { return "min " + n(r.minWidth(-1)) + " x " + n(r.minHeight(-1)) + " pref " + n(r.prefWidth(-1)) + " x " + n(r.prefHeight(-1)); }
    public void start(Stage stage) {
        VBox root = new VBox(); root.setFillWidth(false);
        root.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        Label empty = new Label(), text = new Label("Text"), padded = new Label(); padded.setStyle("-fx-padding: 3 5 3 5;");
        Button button = new Button(), buttonText = new Button("OK");
        CheckBox check = new CheckBox(), checkText = new CheckBox("Check");
        ToggleButton toggle = new ToggleButton();
        Hyperlink link = new Hyperlink();
        root.getChildren().addAll(empty, text, padded, button, buttonText, check, checkText, toggle, link);
        stage.setScene(new Scene(root, 300, 400)); stage.show();
        root.applyCss(); root.layout();
        System.out.println("Label empty " + m(empty));
        System.out.println("Label Text " + m(text));
        System.out.println("Label empty padded " + m(padded));
        System.out.println("Button empty " + m(button));
        System.out.println("Button OK " + m(buttonText));
        System.out.println("CheckBox empty " + m(check));
        System.out.println("CheckBox Check " + m(checkText));
        System.out.println("ToggleButton empty " + m(toggle));
        System.out.println("Hyperlink empty " + m(link));
        Platform.exit();
    }
    public static void main(String[] a) { launch(a); }
}
