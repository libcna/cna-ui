import javafx.application.*;
import javafx.scene.*;
import javafx.scene.control.*;
import javafx.scene.layout.*;
import javafx.scene.text.*;
import javafx.stage.*;
import java.util.*;

/** The size a TextFlow gives a resizable node: a button and a region of fractional preferred size, alone and in a pane. */
public class TextFlowSizeLab extends Application {
    static String n(double v) { return String.format(Locale.US, "%.2f", v); }
    public void start(Stage stage) {
        Button inFlow = new Button("click me"), alone = new Button("click me");
        Region region = new Region();
        region.setPrefSize(20.3, 10.4);
        Text t = new Text("x"); t.setFont(Font.font("DejaVu Sans", 13));
        TextFlow flow = new TextFlow(t, inFlow, region);
        TextFlow plain = new TextFlow(new Text("Lets have a look"));
        ((Text) plain.getChildren().get(0)).setFont(Font.font("DejaVu Sans", 13));
        VBox box = new VBox(flow, new Pane(alone), plain);
        box.setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
        box.setFillWidth(false);
        stage.setScene(new Scene(box, 400, 300));
        stage.show();
        box.applyCss();
        box.layout();
        System.out.println("button pref " + n(inFlow.prefWidth(-1)) + "x" + n(inFlow.prefHeight(-1)) + " in flow " + n(inFlow.getWidth()) + "x" + n(inFlow.getHeight())
            + " in pane " + n(alone.getWidth()) + "\nregion in flow " + n(region.getWidth()) + "x" + n(region.getHeight()) + " at " + n(region.getLayoutX()) + "," + n(region.getLayoutY())
            + "\nflow pref " + n(flow.prefWidth(-1)) + "x" + n(flow.prefHeight(-1)) + " plain pref " + n(plain.prefWidth(-1)) + "x" + n(plain.prefHeight(-1)) + " size " + n(plain.getWidth()) + "x" + n(plain.getHeight()));
        Platform.exit();
    }
    public static void main(String[] args) { launch(args); }
}
