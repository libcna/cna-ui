import javafx.application.Application;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

public class ProbeReadOnly extends Application {
    @Override
    public void start(Stage stage) {
        TextField editable = new TextField("editable"), fixed = new TextField("not editable"), off = new TextField("disabled");
        fixed.setEditable(false);
        off.setDisable(true);
        Button first = new Button("first");
        VBox box = new VBox(10, first, editable, fixed, off);
        box.setPadding(new javafx.geometry.Insets(10));
        stage.setTitle("ReadOnly");
        stage.setScene(new Scene(box, 240, 160));
        stage.show();
        javafx.application.Platform.runLater(() -> System.out.println("states " + fixed.getPseudoClassStates() + " focus traversable " + fixed.isFocusTraversable()));
    }
    public static void main(String[] args) { launch(args); }
}
